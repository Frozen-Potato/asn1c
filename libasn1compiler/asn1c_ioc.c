#include "asn1c_internal.h"
#include "asn1c_ioc.h"
#include "asn1c_out.h"
#include "asn1c_misc.h"
#include <asn1fix_export.h>
#include <asn1print.h>

#define MKID(expr) asn1c_make_identifier(AMI_USE_PREFIX, (expr), 0)

/*
 * Given the table constraint or component relation constraint
 * ({ObjectSetName}{...}) returns "ObjectSetName" as a reference.
 */
const asn1p_ref_t *
asn1c_get_information_object_set_reference_from_constraint(arg_t *arg,
    const asn1p_constraint_t *ct) {

    if(!ct) return NULL;
    assert(ct->type == ACT_CA_CRC);
    assert(ct->el_count >= 1);

    DEBUG("Component Relation Constraint: %s", asn1p_constraint_string(ct));

    assert(ct->elements[0]->type == ACT_EL_VALUE);

    asn1p_value_t *val = ct->elements[0]->value;
    if(val->type == ATV_VALUESET && val->value.constraint->type == ACT_EL_TYPE) {
        asn1p_value_t *csub = val->value.constraint->containedSubtype;
        if(!csub) {
            /* Ignore */
        } else if(csub->type == ATV_REFERENCED) {
            return csub->value.reference;
        } else if(csub->type == ATV_TYPE) {
            if(csub->value.v_type->expr_type == A1TC_REFERENCE) {
                assert(csub->value.v_type->reference);
                return csub->value.v_type->reference;
            }
        }
    }
    if(val->type != ATV_REFERENCED) {
        FATAL("Set reference: %s", asn1f_printable_value(val));
        assert(val->type == ATV_REFERENCED);
    }

    return val->value.reference;
}

static asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table_from_objset(arg_t *arg, const asn1p_ref_t *objset_ref, asn1p_expr_t *objset) {
    asn1c_ioc_table_and_objset_t ioc_tao = { 0, 0, 1 };

    (void)objset_ref;

    if(objset->ioc_table) {
        ioc_tao.ioct = objset->ioc_table;
        ioc_tao.objset = objset;
        ioc_tao.fatal_error = 0;
    } else {
        FATAL("Information Object Set %s contains no objects at line %d",
              objset->Identifier, objset->_lineno);
    }

    return ioc_tao;
}

asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table(arg_t *arg) {
    asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *memb;
    asn1p_expr_t *objset = 0;
    const asn1p_ref_t *objset_ref = NULL;
    int objset_open = 0;
    asn1c_ioc_table_and_objset_t safe_ioc_tao = {0, 0, 0};
    asn1c_ioc_table_and_objset_t failed_ioc_tao = { 0, 0, 1 };

    TQ_FOR(memb, &(expr->members), next) {
        /* The element of an inline SET OF / SEQUENCE OF member carries the
         * constraint of an open type that this SEQUENCE's component selects
         * (X.682 10.10 a): SET OF and SEQUENCE OF are no level of its own) */
        const asn1p_expr_t *cmemb = memb;
        const asn1p_constraint_t *cr_ct;
        if((memb->expr_type == ASN_CONSTR_SET_OF
            || memb->expr_type == ASN_CONSTR_SEQUENCE_OF)
           && TQ_FIRST(&memb->members)
           && TQ_FIRST(&memb->members)->meta_type == AMT_TYPEREF
           && TQ_FIRST(&memb->members)->expr_type == A1TC_REFERENCE
           && TQ_FIRST(&memb->members)->reference
           && TQ_FIRST(&memb->members)->reference->comp_count == 2
           && TQ_FIRST(&memb->members)->reference->components[1].lex_type
                  == RLT_AmpUppercase)
            cmemb = TQ_FIRST(&memb->members);
        cr_ct = asn1p_get_component_relation_constraint(cmemb->constraints);
        const asn1p_ref_t *tmpref =
            asn1c_get_information_object_set_reference_from_constraint(arg,
                                                                       cr_ct);
        if(tmpref) {
            /*
             * The table of the SEQUENCE or SET is the one that its open
             * types use. An id with a simple table constraint ({S}) is
             * checked against its own set (X.682 10.6 b; every component
             * has one), so two ids of different sets need no common table;
             * only the open types, which are selected through the table,
             * must agree.
             */
            const asn1p_constraint_t *rel =
                asn1p_get_component_relation_constraint(
                    cmemb->combined_constraints);
            int is_open = rel && rel->el_count > 1;
            if(objset_ref && asn1p_ref_compare(objset_ref, tmpref) != 0) {
                if(is_open && objset_open) {
                    FATAL(
                        "Object set reference on line %d differs from object set "
                        "reference on line %d",
                        objset_ref->_lineno, tmpref->_lineno);
                    return failed_ioc_tao;
                }
                if(!is_open) continue;
            }
            if(is_open || !objset_open) objset_ref = tmpref;
            if(is_open) objset_open = 1;
        }

    }

    if(!objset_ref) {
        return safe_ioc_tao;
    }

    objset = WITH_MODULE_NAMESPACE(
        arg->expr->module, expr_ns,
        asn1f_lookup_symbol_ex(arg->asn, expr_ns, arg->expr, objset_ref));
    if(!objset) {
        FATAL("Cannot found %s", asn1p_ref_string(objset_ref));
        return failed_ioc_tao;
    }

    return asn1c_get_ioc_table_from_objset(arg, objset_ref, objset);
}

/*
 * The types of a value field whose values emit_ioc_value() can write as a
 * static C value that the type's compare_struct() compares with a decoded one
 * (the table constraint check and the open type selector use it): INTEGER,
 * ENUMERATED, BOOLEAN, OBJECT IDENTIFIER, RELATIVE-OID, BIT STRING, OCTET
 * STRING and the restricted character string types. A value of SEQUENCE, SET,
 * CHOICE, SEQUENCE OF, SET OF, REAL, NULL, ANY, GeneralizedTime and UTCTime
 * has no such form here.
 */
static int
ioc_value_type_supported(asn1p_expr_type_e t) {
    switch(t) {
    case ASN_BASIC_INTEGER:
    case ASN_BASIC_ENUMERATED:
    case ASN_BASIC_BOOLEAN:
    case ASN_BASIC_OBJECT_IDENTIFIER:
    case ASN_BASIC_RELATIVE_OID:
    case ASN_BASIC_BIT_STRING:
    case ASN_BASIC_OCTET_STRING:
        return 1;
    default:
        return (t & ASN_STRING_MASK) != 0;
    }
}

/*
 * Does emit_ioc_value() know every value of the set's table? A set with a
 * value field of another type (an OCTET STRING, a SEQUENCE) cannot be
 * emitted: a component that is only constrained by it gets no table check.
 */
static int
ioc_table_values_supported(arg_t *arg, const asn1p_ioc_table_t *ioct) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        const asn1p_ioc_row_t *row = ioct->row[rn];
        for(size_t cn = 0; cn < row->columns; cn++) {
            const asn1p_expr_t *v = row->column[cn].value;
            asn1p_expr_t *t;
            if(!v || v->meta_type != AMT_VALUE) continue;
            t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, (asn1p_expr_t *)(uintptr_t)v);
            if(!t) return 0;
            if(!ioc_value_type_supported(t->expr_type)) return 0;
        }
    }
    return 1;
}

/*
 * The object set of the simple table constraint ({S}) of one component
 * `memb` of arg->expr, whatever the other components say (an alternative of
 * a CHOICE has no sibling that names the set, X.682 10.3-10.6). Nothing is
 * reported for a component without such a constraint or a set that cannot
 * be found here: the component is then only range-checked.
 */
asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table_for_member(arg_t *arg, asn1p_expr_t *memb) {
    asn1c_ioc_table_and_objset_t safe_ioc_tao = {0, 0, 0};
    const asn1p_constraint_t *cr_ct;
    const asn1p_ref_t *ref;
    asn1p_expr_t *objset;

    cr_ct = asn1p_get_component_relation_constraint(memb->constraints);
    ref = asn1c_get_information_object_set_reference_from_constraint(arg, cr_ct);
    if(!ref) return safe_ioc_tao;
    objset = WITH_MODULE_NAMESPACE(
        arg->expr->module, expr_ns,
        asn1f_lookup_symbol_ex(arg->asn, expr_ns, arg->expr, ref));
    if(!objset || !objset->ioc_table) return safe_ioc_tao;
    if(!ioc_table_values_supported(arg, objset->ioc_table))
        return safe_ioc_tao;
    safe_ioc_tao.ioct = objset->ioc_table;
    safe_ioc_tao.objset = objset;
    return safe_ioc_tao;
}

/*
 * The BIT_STRING_t initializer { buf, size, bits_unused } of a BIT STRING
 * value: a bstring or hstring (X.680 22.16, 22.17; an hstring is a whole
 * number of hex digits, 22.18) or a named bit list "{ a, b }" or "{ }" (22.14:
 * no bits; 22.15: ones at the numbers of the named bits, all other bits
 * zero). When the type has a NamedBitList the trailing 0 bits are not part of
 * the value (22.7, the NOTE of 22.18; X.690 11.2.2, X.691 16.2), so they are
 * dropped; BIT_STRING_compare() also ignores them, so the table matches a
 * decoded key however its trailing 0 bits were sent.
 */
static int
emit_ioc_bit_string(arg_t *arg, asn1p_expr_t *term, asn1p_expr_t *cvalue,
                    asn1p_value_t *v) {
    int named = 0;
    uint8_t *buf = NULL;
    int nbits = 0, nbytes;
    asn1p_expr_t *m;

    TQ_FOR(m, &(term->members), next) {
        if(m->expr_type != A1TC_EXTENSIBLE) named = 1;
    }

    if(v->type == ATV_BITVECTOR) {
        nbits = v->value.binary_vector.size_in_bits;
        nbytes = (nbits + 7) / 8;
        if(nbits < 0 || (nbytes && !v->value.binary_vector.bits)) {
            FATAL("Malformed BIT STRING value %s for %s",
                  asn1f_printable_value(v), MKID(cvalue));
            return -1;
        }
        buf = calloc(1, nbytes + 1);
        if(!buf) return -1;
        if(nbytes) memcpy(buf, v->value.binary_vector.bits, nbytes);
    } else {
        int maxpos;
        char names[400];
        const char *why = "";
        if(!named) {
            FATAL("A named bit list %s is the value of %s, "
                  "but its BIT STRING type has no named bits",
                  asn1f_printable_value(v), MKID(cvalue));
            return -1;
        }
        if(!default_named_bits(term, v, NULL, &maxpos, names, sizeof(names),
                               &why)) {
            FATAL("Unsupported value %s for type %s: %s",
                  asn1f_printable_value(v), MKID(cvalue), why);
            return -1;
        }
        nbits = maxpos + 1;
        buf = calloc(1, (nbits + 7) / 8 + 1);
        if(!buf) return -1;
        (void)default_named_bits(term, v, buf, &maxpos, names, sizeof(names),
                                 &why);
    }

    /* Unused bits of the last octet are 0 */
    if(nbits % 8) buf[(nbits + 7) / 8 - 1] &= (0xff << (8 - nbits % 8)) & 0xff;
    if(named) {
        while(nbits > 0
              && !(buf[(nbits - 1) >> 3] & (0x80 >> ((nbits - 1) & 7))))
            nbits--;
    }
    nbytes = (nbits + 7) / 8;
    OUT("(uint8_t *)\"");
    for(int i = 0; i < nbytes; i++) OUT("\\x%02x", (int)buf[i]);
    OUT("\", %d, %d", nbytes, nbits % 8 ? 8 - nbits % 8 : 0);
    free(buf);
    return 0;
}

/*
 * The type whose C representation the value of a cell must have: the type
 * of the class field. A value written inline in the object has a plain
 * INTEGER type without the constraint of the field, so the size of its C
 * type must come from the field (the id member of a SEQUENCE is declared
 * from the field type, and the open type lookup compares the two).
 */
static asn1p_expr_t *
ioc_cell_repr_type(struct asn1p_ioc_cell_s *cell) {
    asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
    return ft ? ft : cell->value;
}

static int
emit_ioc_value(arg_t *arg, struct asn1p_ioc_cell_s *cell) {

    if(cell->value && cell->value->meta_type == AMT_VALUE) {
        const char *prim_type = NULL;
        int primitive_representation = 0;

        asn1p_expr_t *cv_type =
            asn1f_find_terminal_type_ex(arg->asn, arg->ns, cell->value);

        switch(cv_type->expr_type) {
        case ASN_BASIC_INTEGER:
        case ASN_BASIC_ENUMERATED:
            switch(asn1c_type_fits_long(arg, ioc_cell_repr_type(cell))) {
            case FL_NOTFIT:
                GEN_INCLUDE_STD("INTEGER");
                prim_type = "INTEGER_t";
                break;
            case FL_PRESUMED:
            case FL_FITS_SIGNED:
                primitive_representation = 1;
                prim_type = "asn_int_t";
                break;
            case FL_FITS_UNSIGN:
                prim_type = "asn_uint_t";
                primitive_representation = 1;
                break;
            }
            break;
        case ASN_BASIC_OBJECT_IDENTIFIER:
            prim_type = "OBJECT_IDENTIFIER_t";
            break;
        case ASN_BASIC_RELATIVE_OID:
            prim_type = "RELATIVE_OID_t";
            break;
        case ASN_BASIC_BIT_STRING:
            prim_type = "BIT_STRING_t";
            break;
        case ASN_BASIC_BOOLEAN:
            prim_type = "BOOLEAN_t";
            primitive_representation = 1;
            break;
        case ASN_BASIC_OCTET_STRING:
            prim_type = "OCTET_STRING_t";
            break;
        default:
            if(ioc_value_type_supported(cv_type->expr_type)) {
                /* a restricted character string: OCTET_STRING_t content */
                prim_type = "OCTET_STRING_t";
                break;
            }
            {
            char *p = strdup(MKID(cell->value));
            FATAL("Unsupported type %s for value %s",
                  asn1c_type_name(arg, cell->value, TNF_UNMODIFIED), p);
            free(p);
            return -1;
        }
        }
        OUT("static const %s asn_VAL_%d_%s = ", prim_type,
            cell->value->_type_unique_index, MKID(cell->value));

        asn1p_expr_t *expr_value = cell->value;
        while(expr_value->value->type == ATV_REFERENCED) {
            expr_value = WITH_MODULE_NAMESPACE(
                expr_value->module, expr_ns,
                asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr_value,
                                       expr_value->value->value.reference));
            if(!expr_value) {
                FATAL("Unrecognized value type for %s", MKID(cell->value));
                return -1;
            }
        }

        if(!primitive_representation) OUT("{ ");

        switch(expr_value->value->type) {
        case ATV_INTEGER:
            if(primitive_representation) {
                OUT("%s", asn1p_c_literal(expr_value->value->value.v_integer));
                break;
            } else {
                /*
                 * The content octets of a DER INTEGER: minimal two's
                 * complement, big-endian. INTEGER_compare() compares the
                 * octets, so this is the form the run time matches against.
                 */
                asn1c_integer_t v = expr_value->value->value.v_integer;
                unsigned char oct[24];
                size_t n = 0;
                for(;;) {
                    int low = (int)(v & 0xff);
                    oct[n++] = (unsigned char)low;
                    v >>= 8;    /* arithmetic shift */
                    if((v == 0 && low < 0x80) || (v == -1 && low >= 0x80))
                        break;
                    if(n >= sizeof(oct)) {
                        FATAL("Unsupported value %s range for type %s",
                              asn1f_printable_value(expr_value->value),
                              MKID(cell->value));
                        return -1;
                    }
                }
                OUT("(uint8_t *)\"");
                for(size_t i = n; i > 0; i--) OUT("\\x%02x", (int)oct[i - 1]);
                OUT("\", %zu", n);
                break;
            }
        case ATV_TRUE:
        case ATV_FALSE:
            if(strcmp(prim_type, "BOOLEAN_t") != 0) {
                FATAL("Inappropriate value %s for type %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value));
                return -1;
            }
            OUT("%d", expr_value->value->type == ATV_TRUE);
            break;
        case ATV_STRING:
            if(strcmp(prim_type, "OCTET_STRING_t") != 0
               || cv_type->expr_type == ASN_BASIC_OCTET_STRING) {
                FATAL("Inappropriate value %s for type %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value));
                return -1;
            }
            {
                /* the bytes the C structure of the string type holds */
                const uint8_t *b = expr_value->value->value.string.buf;
                size_t n = (size_t)expr_value->value->value.string.size;
                uint8_t *u = NULL;
                const char *why = "";
                if(default_string_width(cv_type->expr_type) > 1) {
                    u = default_ucs_convert(cv_type->expr_type,
                                            expr_value->value, &n, &why);
                    if(!u) {
                        FATAL("Unsupported value %s for type %s: %s",
                              asn1f_printable_value(expr_value->value),
                              MKID(cell->value), why);
                        return -1;
                    }
                    b = u;
                }
                OUT("(uint8_t *)\"");
                for(size_t i = 0; i < n; i++) OUT("\\x%02x", (int)b[i]);
                OUT("\", %zu", n);
                free(u);
            }
            break;
        case ATV_BITVECTOR:
            if(!strcmp(prim_type, "OCTET_STRING_t")) {
                /*
                 * An hstring or bstring (X.680 23.6, 23.7: a bstring that
                 * is not a multiple of eight bits has zero bits added).
                 */
                int nbits = expr_value->value->value.binary_vector.size_in_bits;
                int nbytes = (nbits + 7) / 8;
                if(cv_type->expr_type != ASN_BASIC_OCTET_STRING || nbits < 0
                   || (nbytes
                       && !expr_value->value->value.binary_vector.bits)) {
                    FATAL("Inappropriate value %s for type %s",
                          asn1f_printable_value(expr_value->value),
                          MKID(cell->value));
                    return -1;
                }
                OUT("(uint8_t *)\"");
                for(int i = 0; i < nbytes; i++) {
                    int b = expr_value->value->value.binary_vector.bits[i];
                    if(i == nbytes - 1 && nbits % 8)
                        b &= (0xff << (8 - nbits % 8)) & 0xff;
                    OUT("\\x%02x", b);
                }
                OUT("\", %d", nbytes);
                break;
            }
            /* fall through */
        case ATV_UNPARSED:
            if(!strcmp(prim_type, "BIT_STRING_t")) {
                /*
                 * A field written with its bit names inline (&fl BIT STRING
                 * { a(0) }) has them in the field's type; the value was
                 * parsed with only the type's keyword.
                 */
                asn1p_expr_t *bits_type = cv_type;
                asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
                if(!TQ_FIRST(&(cv_type->members)) && ft
                   && ft->expr_type == ASN_BASIC_BIT_STRING)
                    bits_type = ft;
                if(emit_ioc_bit_string(arg, bits_type, cell->value,
                                       expr_value->value) < 0)
                    return -1;
                break;
            }
            if(expr_value->value->type == ATV_BITVECTOR) {
                FATAL("Inappropriate value %s for type %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value));
                return -1;
            }
            if(!strcmp(prim_type, "OBJECT_IDENTIFIER_t")
               || !strcmp(prim_type, "RELATIVE_OID_t")) {
                /*
                 * The content octets of the OBJECT IDENTIFIER (X.690 8.19) or
                 * RELATIVE-OID (X.690 8.20); OBJECT_IDENTIFIER_compare()
                 * compares the octets, as INTEGER_compare() does.
                 */
                int rel = !strcmp(prim_type, "RELATIVE_OID_t");
                uint32_t *arcs = NULL;
                size_t na = 0;
                const char *why = "";
                uint8_t *oct;
                size_t n = 0;
                if(!asn1c_oid_value_arcs(arg, expr_value, rel, &arcs, &na,
                                         &why)) {
                    FATAL("Unsupported value %s for type %s: %s",
                          asn1f_printable_value(expr_value->value),
                          MKID(cell->value), why);
                    return -1;
                }
                oct = calloc(na * 5 + 1, 1);
                if(!oct) {
                    free(arcs);
                    return -1;
                }
                for(size_t i = 0; i < na; i++) {
                    uint64_t a = arcs[i];
                    uint8_t tmp[10];
                    size_t t = 0;
                    if(!rel && i == 0) {
                        /* The first two arcs make one subidentifier */
                        a = (uint64_t)arcs[0] * 40 + arcs[1];
                        i++;
                    }
                    do {
                        tmp[t++] = (uint8_t)(a & 0x7f);
                        a >>= 7;
                    } while(a);
                    while(t) {
                        uint8_t b = tmp[--t];
                        oct[n++] = (uint8_t)(t ? (b | 0x80) : b);
                    }
                }
                OUT("(uint8_t *)\"");
                for(size_t i = 0; i < n; i++) OUT("\\x%02x", (int)oct[i]);
                OUT("\", %zu", n);
                free(oct);
                free(arcs);
                break;
            }
            OUT("\"not supported\", 0 };\n");
            FATAL("Inappropriate value %s for type %s",
                  asn1f_printable_value(expr_value->value), MKID(cell->value));
            return -1;
        default:
            FATAL("Inappropriate value %s for type %s",
                  asn1f_printable_value(expr_value->value), MKID(cell->value));
            return -1;
        }

        if(primitive_representation) {
            OUT(";\n");
        } else {
            const char *pv = asn1f_printable_value(expr_value->value);
            OUT(" };");
            /* a quoted string value may hold "*" "/" or a line break */
            if(pv && !strstr(pv, "*/") && !strpbrk(pv, "\r\n"))
                OUT(" /* %s */", pv);
            OUT("\n");
        }
    }

    return 0;
}

/*
 * A type written in an object that asn1c gives a descriptor of its own (as an
 * inline member of the open type's union): constructed types, and ENUMERATED
 * (its enumerator map lives in that descriptor; the bare NativeEnumerated
 * cannot decode it).
 */
static int
ioc_type_has_own_descriptor(const asn1p_expr_t *t) {
    return (t->expr_type & ASN_CONSTR_MASK)
           || t->expr_type == ASN_BASIC_ENUMERATED;
}

/*
 * The cell whose descriptor a constructed type written in an object uses.
 * The open type's union has one member per distinct alternative name (the
 * first object wins, asn1c_lang_C_OpenType), so an identical type written in
 * a later object (same name) shares that member's descriptor; its own index
 * is never defined.
 */
static const struct asn1p_ioc_cell_s *
ioc_inline_type_owner(const asn1p_ioc_table_t *ioct, size_t cn,
                      const struct asn1p_ioc_cell_s *cell) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        const struct asn1p_ioc_cell_s *c = &ioct->row[rn]->column[cn];
        if(c == cell) break;
        if(c->value && c->value->meta_type == AMT_TYPE
           && c->value->Identifier && cell->value->Identifier
           && strcmp(c->value->Identifier, cell->value->Identifier) == 0)
            return c;
    }
    return cell;
}

static int
emit_ioc_cell(arg_t *arg, struct asn1p_ioc_cell_s *cell,
              const struct asn1p_ioc_cell_s *type_owner) {
    OUT("{ \"%s\", ", cell->field->Identifier);

    /*
     * Every cell is initialized in full, down to the open_type member:
     * gcc -Wextra warns about the fields left out.
     */
    if(!cell->value) {
        OUT("aioc__undefined, 0, 0");
    } else if(cell->value->meta_type == AMT_VALUE) {
        GEN_INCLUDE(asn1c_type_name(arg, cell->value, TNF_INCLUDE));
        OUT("aioc__value, ");
        {
            /*
             * A BIT STRING field with named bits written inline has the
             * plain BIT_STRING type name; its descriptor must say the type
             * has a NamedBitList, or BIT_STRING_compare() takes the trailing
             * 0 bits as part of the value (X.680 22.7).
             */
            const char *tn = asn1c_type_name(arg, cell->value, TNF_SAFE);
            asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
            asn1p_expr_t *cvt =
                asn1f_find_terminal_type_ex(arg->asn, arg->ns, cell->value);
            if(strcmp(tn, "BIT_STRING") == 0 && cvt
               && cvt->expr_type == ASN_BASIC_BIT_STRING
               && (asn1c_bit_string_has_named_bits(cvt)
                   || asn1c_bit_string_has_named_bits(ft)))
                tn = "BIT_STRING_named";
            /*
             * The value is held as asn_int_t when the type of the field fits
             * it, whatever the INTEGER type written in the object is (with
             * -fwide-types a plain INTEGER is INTEGER_t, but the field says
             * how the id member of the structure is declared)
             */
            if(strcmp(tn, "INTEGER") == 0 && cvt
               && cvt->expr_type == ASN_BASIC_INTEGER
               && asn1c_type_fits_long(arg, ioc_cell_repr_type(cell))
                      != FL_NOTFIT)
                tn = "NativeInteger";
            /* An INTEGER too wide for asn_int_t is held as INTEGER_t */
            if(strcmp(tn, "NativeInteger") == 0
               && asn1c_type_fits_long(arg, ioc_cell_repr_type(cell))
                      == FL_NOTFIT) {
                GEN_INCLUDE_STD("INTEGER");
                tn = "INTEGER";
            }
            OUT("&asn_DEF_%s, ", tn);
        }
        OUT("&asn_VAL_%d_%s", cell->value->_type_unique_index,
            MKID(cell->value));

    } else if(cell->value->meta_type == AMT_TYPEREF) {
        GEN_INCLUDE(asn1c_type_name(arg, cell->value, TNF_INCLUDE));
        OUT("aioc__type, &asn_DEF_%s, 0",
            asn1c_type_name(arg, cell->value, TNF_SAFE));
    } else if(cell->value->meta_type == AMT_TYPE) {
        GEN_INCLUDE(asn1c_type_name(arg, cell->value, TNF_INCLUDE));
        if(ioc_type_has_own_descriptor(cell->value)) {
            OUT("aioc__type, &asn_DEF_%s_%d, 0",
                MKID(cell->value), type_owner->value->_type_unique_index);
        } else {
            OUT("aioc__type, &asn_DEF_%s, 0",
                asn1c_type_name_def(arg, cell->value));
        }
    } else {
        return -1;
    }

    OUT(", { 0, 0 } }");

    return 0;
}

/*
 * Refer to skeletons/asn_ioc.h
 */
/*
 * Whether the table of the object set is already in the file being written:
 * a [[ ]] group of a SEQUENCE or SET, or another group of it, is compiled
 * into the same file and may use the same object set.
 */
static int
ioc_table_emitted(arg_t *arg, asn1c_ioc_table_and_objset_t ioc_tao) {
    char mark[300];
    out_chunk_t *chunk;

    snprintf(mark, sizeof(mark), "asn_IOS_%s_%d[] = {",
             MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index);
    TQ_FOR(chunk, &(arg->target->destination[OT_IOC_TABLES].chunks), next) {
        if(chunk->buf && strstr(chunk->buf, mark)) return 1;
    }
    return 0;
}

int
emit_ioc_table(arg_t *arg, asn1p_expr_t *context, asn1c_ioc_table_and_objset_t ioc_tao) {
    size_t columns = 0;

    (void)context;
    GEN_INCLUDE_STD("asn_ioc");

    REDIR(OT_IOC_TABLES);

    if(ioc_table_emitted(arg, ioc_tao)) return 0;

    /* Emit values that are used in the Information Object Set table first */
    for(size_t rn = 0; rn < ioc_tao.ioct->rows; rn++) {
        asn1p_ioc_row_t *row = ioc_tao.ioct->row[rn];
        for(size_t cn = 0; cn < row->columns; cn++) {
            if(emit_ioc_value(arg, &row->column[cn])) {
                return -1;
            }
        }
    }

    if(ioc_tao.ioct->rows == 0)
        return 0;

    /*
     * A constructed type written directly in an object (TYPE SEQUENCE {...})
     * gets its descriptor emitted later in this file, as an inline member of
     * the open type's union: declare it before the table refers to it
     * (static like that descriptor, unless -fall-defs-global).
     */
    for(size_t rn = 0; rn < ioc_tao.ioct->rows; rn++) {
        asn1p_ioc_row_t *row = ioc_tao.ioct->row[rn];
        for(size_t cn = 0; cn < row->columns; cn++) {
            asn1p_expr_t *v = row->column[cn].value;
            if(v && v->meta_type == AMT_TYPE
               && ioc_type_has_own_descriptor(v)
               && ioc_inline_type_owner(ioc_tao.ioct, cn, &row->column[cn])
                      == &row->column[cn])
                OUT("%s asn_TYPE_descriptor_t asn_DEF_%s_%d;\n",
                    (arg->flags & A1C_ALL_DEFS_GLOBAL) ? "extern" : "static",
                    MKID(v), v->_type_unique_index);
        }
    }

    /* Emit the Information Object Set */
    OUT("static const asn_ioc_cell_t asn_IOS_%s_%d_rows[] = {\n",
        MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index);
    INDENT(+1);

    for(size_t rn = 0; rn < ioc_tao.ioct->rows; rn++) {
        asn1p_ioc_row_t *row = ioc_tao.ioct->row[rn];
        columns = columns ? columns : row->columns;
        if(columns != row->columns) {
            FATAL("Information Object Set %s row column mismatch on line %d",
                  ioc_tao.objset->Identifier, ioc_tao.objset->_lineno);
            return -1;
        }
        for(size_t cn = 0; cn < row->columns; cn++) {
            if(rn || cn) OUT(",\n");
            emit_ioc_cell(arg, &row->column[cn],
                          ioc_inline_type_owner(ioc_tao.ioct, cn,
                                                &row->column[cn]));
        }
    }
    OUT("\n");

    INDENT(-1);
    OUT("};\n");

    OUT("static const asn_ioc_set_t asn_IOS_%s_%d[] = {\n",
        MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index);
    INDENT(+1);
    OUT("{ %zu, %zu, asn_IOS_%s_%d_rows }\n", ioc_tao.ioct->rows, columns,
        MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index);
    INDENT(-1);
    OUT("};\n");

    return 0;
}

