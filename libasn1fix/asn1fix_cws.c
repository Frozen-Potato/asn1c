#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include "asn1fix_internal.h"
#include "asn1fix_cws.h"

static int _asn1f_parse_class_object_data(arg_t *, asn1p_expr_t *eclass,
		struct asn1p_ioc_row_s *row, asn1p_wsyntx_t *syntax,
		const uint8_t *buf, const uint8_t *bend,
		int optional_mode, const uint8_t **newpos, int counter);
static int _asn1f_assign_cell_value(arg_t *arg, struct asn1p_ioc_cell_s *cell, const uint8_t *buf, const uint8_t *bend, int counter);

/* A type whose keyword alone is no type: it takes a body (X.680 25, 26, 27, 28, 29). */
static int
_asn1f_cell_inline_composite(asn1p_expr_type_e t) {
	return t == ASN_CONSTR_SEQUENCE || t == ASN_CONSTR_SET
	    || t == ASN_CONSTR_CHOICE || t == ASN_CONSTR_SEQUENCE_OF
	    || t == ASN_CONSTR_SET_OF;
}
static int _asn1f_field_has_class_type(arg_t *arg, const asn1p_expr_t *field);
static int _asn1f_check_setting_only(arg_t *arg, struct asn1p_ioc_cell_s *cell, const uint8_t *buf, const uint8_t *bend);
static int _asn1f_parse_object_text(arg_t *, asn1p_expr_t *eclass,
		struct asn1p_ioc_row_s *row, const uint8_t *buf,
		const uint8_t *bend, int counter);
static asn1p_wsyntx_chunk_t *asn1f_next_literal_chunk(asn1p_wsyntx_t *syntax, asn1p_wsyntx_chunk_t *chunk, const uint8_t *buf);
static int _asn1f_cell_type_constraints(arg_t *arg, asn1p_expr_t *expr);
static asn1p_expr_t *_asn1f_find_pset(arg_t *arg, asn1p_module_t *from, const char *name, size_t len, asn1p_module_t **pmod);
static void _asn1f_pset_body(const asn1p_expr_t *pset, const char **btxt, size_t *blen);
static asn1p_ioc_table_t *_ot_copy(const asn1p_ioc_table_t *t);

int
asn1f_check_class_object(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *eclass;
	asn1p_ioc_row_t *row;
	int ret;

	if(expr->meta_type != AMT_VALUESET
	|| expr->expr_type != A1TC_REFERENCE
	|| !expr->value
	|| expr->value->type != ATV_UNPARSED) {
		return 0;
    }

	eclass = asn1f_find_terminal_type(arg, expr);
	if(!eclass
	|| eclass->meta_type != AMT_OBJECTCLASS
	|| eclass->expr_type != A1TC_CLASSDEF) {
		return 0;
	}

	row = asn1p_ioc_row_new(eclass);
	assert(row);

	ret = _asn1f_parse_object_text(arg, eclass, row,
		expr->value->value.string.buf + 1,
		expr->value->value.string.buf
			+ expr->value->value.string.size - 1,
		0);

	asn1p_ioc_row_delete(row);

	return ret;
}

/*
 * DefaultSyntax (X.681 11.5): "{" FieldSetting "," * "}", a FieldSetting being
 * a PrimitiveFieldName and its Setting. One setting for each field that is
 * not OPTIONAL and has no DEFAULT, at most one for the others, in any order.
 */
static int
_asn1f_parse_default_syntax(arg_t *arg, asn1p_expr_t *eclass,
                            struct asn1p_ioc_row_s *row, const uint8_t *buf,
                            const uint8_t *bend, int counter) {
    const uint8_t *p = buf;

    for(;;) {
        const uint8_t *start = p;
        const uint8_t *name;
        const uint8_t *val;
        char *fname;
        size_t nlen;
        int depth = 0, in_str = 0;
        struct asn1p_ioc_cell_s *cell;

        for(; p < bend; p++) {
            if(in_str) {
                if(*p == '"') in_str = 0;
                continue;
            }
            if(*p == '"') in_str = 1;
            else if(*p == '{' || *p == '(' || *p == '[') depth++;
            else if(*p == '}' || *p == ')' || *p == ']') depth--;
            else if(*p == ',' && depth == 0) break;
        }
        for(; start < p && isspace(*start); start++);
        if(start == p) {
            if(p == bend && p == buf) break; /* "{ }" */
            FATAL("Empty field setting in the object %s at line %d "
                  "(X.681 11.5)",
                  arg->expr->Identifier, arg->expr->_lineno);
            return -1;
        }
        if(*start != '&') {
            FATAL("Expected a field name (&name) at the start of a field "
                  "setting of the object %s of class %s at line %d, as the "
                  "class has no WITH SYNTAX (X.681 11.4, 11.5)",
                  arg->expr->Identifier, eclass->Identifier,
                  arg->expr->_lineno);
            return -1;
        }
        name = start++;
        while(start < p && (isalnum(*start) || *start == '-')) start++;
        nlen = start - name;
        fname = malloc(nlen + 1);
        assert(fname);
        memcpy(fname, name, nlen);
        fname[nlen] = '\0';
        val = start;
        cell = asn1p_ioc_row_cell_fetch(row, fname);
        if(!cell) {
            FATAL("Field %s in the object %s at line %d is not a field of "
                  "class %s (X.681 11.5)",
                  fname, arg->expr->Identifier, arg->expr->_lineno,
                  eclass->Identifier);
            free(fname);
            return -1;
        }
        if(cell->value || cell->given) {
            FATAL("Field %s is set twice in the object %s at line %d: at "
                  "most one setting for a field (X.681 11.5)",
                  fname, arg->expr->Identifier, arg->expr->_lineno);
            free(fname);
            return -1;
        }
        free(fname);
        for(; val < p && isspace(*val); val++);
        if(_asn1f_assign_cell_value(arg, cell, val, p, counter))
            return -1;
        if(p == bend) break;
        p++; /* the comma */
    }

    for(size_t i = 0; i < row->columns; i++) {
        const struct asn1p_ioc_cell_s *c = &row->column[i];
        if(c->value || c->given) continue;
        if((c->field->marker.flags & EM_DEFAULT) == EM_DEFAULT
           || (c->field->marker.flags & EM_OPTIONAL) == EM_OPTIONAL)
            continue;
        FATAL("The object %s of class %s at line %d has no setting for the "
              "field %s, which is neither OPTIONAL nor DEFAULT (X.681 11.5)",
              arg->expr->Identifier, eclass->Identifier, arg->expr->_lineno,
              c->field->Identifier);
        return -1;
    }
    return 0;
}

static int
_asn1f_parse_object_text(arg_t *arg, asn1p_expr_t *eclass,
                         struct asn1p_ioc_row_s *row, const uint8_t *buf,
                         const uint8_t *bend, int counter) {
    if(eclass->with_syntax)
        return _asn1f_parse_class_object_data(arg, eclass, row,
                                              eclass->with_syntax, buf, bend,
                                              0, 0, counter);
    return _asn1f_parse_default_syntax(arg, eclass, row, buf, bend, counter);
}

static int
_asn1f_is_ioc_row_duplicate(asn1p_ioc_table_t *it, asn1p_ioc_row_t *row) {
    if(!it) {
        return 0;
    }

    for(size_t i = 0; i < it->rows; i++) {
        switch(asn1p_ioc_row_match(it->row[i], row)) {
        default:
        case -1:
            return -1;
        case 1:
            continue;
        case 0:
            return 1; /* Duplicate! */
        }
    }
    return 0;
}

struct parse_object_key {
    arg_t *arg;
    asn1p_expr_t *expr;   /* InformationObjectSet */
    asn1p_expr_t *eclass; /* CLASS */
    int sequence;          /* Sequence counter */
};

/*
 * Add to the IoC table if the row is unique.
 */
static int
_asn1f_add_unique_row(arg_t *arg, asn1p_expr_t *expr, asn1p_ioc_row_t *row) {
    assert(expr->ioc_table);

    /* Look for duplicates */
    switch(_asn1f_is_ioc_row_duplicate(expr->ioc_table, row)) {
    case -1:
        DEBUG("Found Information Object Duplicate in %s", expr->Identifier,
              expr->_lineno);
        return -1;
    case 0:
        /* Not a duplicate */
        break;
    case 1:
        /* Proper duplicate detected; ignore */
        asn1p_ioc_row_delete(row);
        return 0;
        }

    asn1p_ioc_table_add(expr->ioc_table, row);

    return 0;
}

/*
 * Given a single blob of unparsed Information Object specification, parse it
 * into a given InformationObjectSet.
 */
static int
_asn1f_parse_object_cb(const uint8_t *buf, size_t size, void *keyp) {
    struct parse_object_key *key = keyp;
    arg_t *arg = key->arg;
    asn1p_expr_t *expr = key->expr;
    asn1p_expr_t *eclass = key->eclass;
	asn1p_ioc_row_t *row;
    int ret;

    key->sequence++;

	row = asn1p_ioc_row_new(eclass);
	assert(row);

    ret = _asn1f_parse_object_text(arg, eclass, row, buf, buf + size,
                                   key->sequence);
    if(ret) {
        LOG(ret, "Cannot parse %s of CLASS %s found at line %d",
            expr->Identifier, eclass->Identifier, expr->_lineno);
        asn1p_ioc_row_delete(row);
		return ret;
	}

    /* Add object to a CLASS. */
    if(_asn1f_add_unique_row(arg, eclass, row) != 0)
        return -1;

    /*
     * Add a copy of the object to the Information Object Set.
     */
    row = asn1p_ioc_row_new(eclass);
    assert(row);
    ret = _asn1f_parse_object_text(arg, eclass, row, buf, buf + size,
                                   key->sequence);
    assert(ret == 0);

    if(_asn1f_add_unique_row(arg, expr, row) != 0)
        return -1;

    return 0;
}

static int
_asn1f_foreach_unparsed_union(const asn1p_constraint_t *ct_union,
                              int (*process)(const uint8_t *buf, size_t size,
                                             void *key),
                              void *key) {
    assert(ct_union->type == ACT_CA_UNI);

    for(size_t j = 0; j < ct_union->el_count; j++) {
        const asn1p_constraint_t *ct2 = ct_union->elements[j];
        if(ct2->type == ACT_EL_VALUE && ct2->value->type == ATV_UNPARSED) {
            if(process
               && process(ct2->value->value.string.buf + 1,
                          ct2->value->value.string.size - 2, key)
                      != 0) {
                return -1;
            }
            continue;
        }
        return -1;
    }

    return 0;
}

static int
_asn1f_foreach_unparsed(arg_t *arg, const asn1p_constraint_t *ct,
                        int (*process)(const uint8_t *buf, size_t size,
                                       void *key),
                        void *keyp) {
    struct parse_object_key *key = keyp;
    if(!ct) return -1;

    switch(ct->type) {
    default:
        DEBUG("Constraint is of unknown type %d for CWS", ct->type);
        return -1;
    case ACT_EL_EXT:    /* ... */
        if(key) {
            asn1p_ioc_table_t *it = key->expr->ioc_table;
            if(!it->extensible) it->root_rows = it->rows;
            it->extensible = 1;
        }
        return 0;
    case ACT_CA_UNI:    /* | */
        return _asn1f_foreach_unparsed_union(ct, process, keyp);
    case ACT_CA_CSV:    /* , */
        break;
    case ACT_EL_VALUE:
        if(ct->value->type == ATV_UNPARSED) {
            if(process
               && process(ct->value->value.string.buf + 1,
                          ct->value->value.string.size - 2, key)
                      != 0) {
                return -1;
            }
        }
        return 0;
    }

    for(size_t i = 0; i < ct->el_count; i++) {
        const asn1p_constraint_t *ct1 = ct->elements[i];
        if(_asn1f_foreach_unparsed(arg, ct1, process, keyp) != 0) {
            return -1;
        }
    }

    return 0;
}

static int
_asn1f_constraint_looks_like_object_set(arg_t *arg,
                                        const asn1p_constraint_t *ct) {
    return 0 == _asn1f_foreach_unparsed(arg, ct, NULL, NULL);
}

/*
 * Object set arithmetic (X.681 12.3, X.680 50). An ObjectSetSpec that names
 * other sets or objects, or uses INTERSECTION, EXCEPT or parentheses, is
 * evaluated here on its constraint tree, before references are resolved in
 * it (asn1constraint_resolve() leaves such a set alone), into the table of
 * the set. The elements of a set are objects; two objects are the same when
 * all their fields have the same values (the rule by which a class table
 * already drops a duplicate), X.681 leaves object identity to the
 * definitions. Every operand is kept as its root rows followed by its
 * extension additions (X.680 50.5) so that the result is computed on the
 * roots and on the roots with additions as that clause says.
 */
static const asn1p_constraint_t *
_objset_find_complex(const asn1p_constraint_t *ct) {
    if(!ct) return NULL;
    switch(ct->type) {
    case ACT_CA_INT:
    case ACT_CA_EXC:
    case ACT_CA_AEX:
        return ct;
    case ACT_CA_SET:
        if(ct->el_count) return ct;
        break;
    case ACT_EL_TYPE:
        return ct;
    case ACT_EL_VALUE:
        if(ct->value && ct->value->type == ATV_REFERENCED) return ct;
        return NULL;
    default:
        break;
    }
    for(size_t i = 0; i < ct->el_count; i++) {
        const asn1p_constraint_t *c = _objset_find_complex(ct->elements[i]);
        if(c) return c;
    }
    return NULL;
}

int
asn1f_object_set_is_arithmetic(arg_t *arg, const asn1p_constraint_t *ct) {
    asn1p_expr_t *expr = arg->expr;
    asn1p_expr_t *eclass;

    if(!ct || ct != expr->constraints) return 0;
    /* Once evaluated, the references may be resolved for the printed form */
    if(expr->ioc_table && expr->ioc_table->state == 2) return 0;
    if(expr->meta_type != AMT_VALUESET || expr->expr_type != A1TC_REFERENCE
       || expr->value)
        return 0;
    eclass = asn1f_find_terminal_type(arg, expr);
    if(!eclass || eclass->meta_type != AMT_OBJECTCLASS
       || eclass->expr_type != A1TC_CLASSDEF)
        return 0;
    return _objset_find_complex(ct) != NULL;
}

static size_t
_ot_root_rows(const asn1p_ioc_table_t *t) {
    return t->extensible ? t->root_rows : t->rows;
}

static int
_ot_has(const asn1p_ioc_row_t *const *rows, size_t n,
        const asn1p_ioc_row_t *row) {
    for(size_t i = 0; i < n; i++) {
        if(asn1p_ioc_row_match(rows[i], row) == 0) return 1;
    }
    return 0;
}

enum objset_op { OSO_UNION, OSO_INTERSECTION, OSO_EXCEPT };

/* Rows of the operation on a[0..na) and b[0..nb), no duplicates. */
static size_t
_ot_apply(enum objset_op op, const asn1p_ioc_row_t *const *a, size_t na,
          const asn1p_ioc_row_t *const *b, size_t nb,
          const asn1p_ioc_row_t **out) {
    size_t n = 0;
    for(size_t i = 0; i < na; i++) {
        int in_b = _ot_has(b, nb, a[i]);
        if(op == OSO_INTERSECTION && !in_b) continue;
        if(op == OSO_EXCEPT && in_b) continue;
        if(!_ot_has((const asn1p_ioc_row_t *const *)out, n, a[i]))
            out[n++] = a[i];
    }
    if(op == OSO_UNION) {
        for(size_t i = 0; i < nb; i++) {
            if(!_ot_has((const asn1p_ioc_row_t *const *)out, n, b[i]))
                out[n++] = b[i];
        }
    }
    return n;
}

/* Result of an operation (X.680 50.2, 50.4, 50.5, 50.9). */
static asn1p_ioc_table_t *
_ot_combine(enum objset_op op, const asn1p_ioc_table_t *a,
            const asn1p_ioc_table_t *b) {
    asn1p_ioc_table_t *r = asn1p_ioc_table_new();
    const asn1p_ioc_row_t **root, **all;
    size_t nroot, nall;

    root = calloc(a->rows + b->rows + 1, sizeof(*root));
    all = calloc(a->rows + b->rows + 1, sizeof(*all));
    assert(root && all);
    nroot = _ot_apply(op, (const asn1p_ioc_row_t *const *)a->row,
                      _ot_root_rows(a),
                      (const asn1p_ioc_row_t *const *)b->row,
                      _ot_root_rows(b), root);
    nall = _ot_apply(op, (const asn1p_ioc_row_t *const *)a->row, a->rows,
                     (const asn1p_ioc_row_t *const *)b->row, b->rows, all);
    for(size_t i = 0; i < nroot; i++)
        asn1p_ioc_table_add(r, asn1p_ioc_row_clone((asn1p_ioc_row_t *)(uintptr_t)root[i]));
    r->root_rows = nroot;
    for(size_t i = 0; i < nall; i++) {
        if(_ot_has((const asn1p_ioc_row_t *const *)root, nroot, all[i]))
            continue;
        asn1p_ioc_table_add(r, asn1p_ioc_row_clone((asn1p_ioc_row_t *)(uintptr_t)all[i]));
    }
    r->extensible = a->extensible || b->extensible;
    free(root);
    free(all);
    return r;
}

static asn1p_expr_t *
_objset_lookup(arg_t *arg, asn1p_expr_t *set, const asn1p_constraint_t *ct) {
    asn1p_ref_t *ref = NULL;
    asn1p_expr_t *r;

    if(ct->type == ACT_EL_VALUE) {
        ref = ct->value->value.reference;
    } else if(ct->containedSubtype) {
        if(ct->containedSubtype->type == ATV_REFERENCED)
            ref = ct->containedSubtype->value.reference;
        else if(ct->containedSubtype->type == ATV_TYPE
                && ct->containedSubtype->value.v_type->expr_type
                       == A1TC_REFERENCE)
            ref = ct->containedSubtype->value.v_type->reference;
    }
    if(!ref) {
        FATAL("Unsupported element of information object set %s at line %d",
              set->Identifier, ct->_lineno);
        return NULL;
    }
    r = asn1f_lookup_symbol(arg, set->rhs_pspecs, ref);
    if(!r) {
        FATAL("Cannot find \"%s\" in information object set %s at line %d",
              asn1f_printable_reference(ref), set->Identifier, ct->_lineno);
    }
    return r;
}

static asn1p_ioc_table_t *_objset_eval(arg_t *arg, asn1p_expr_t *set,
                                       asn1p_expr_t *eclass,
                                       const asn1p_constraint_t *ct);

/* The table of the object or object set r, an element of the set. */
static const asn1p_ioc_table_t *
_objset_table_of(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                 asn1p_expr_t *r, int lineno) {
    asn1p_expr_t *saved_expr = arg->expr;
    asn1p_module_t *saved_mod = arg->mod;
    asn1p_expr_t *rclass;

    if(!r) return NULL;
    if(r->ioc_table && r->ioc_table->state == 1) {
        FATAL("Information object set %s is defined in terms of itself "
              "at line %d (X.681 12.2)",
              r->Identifier, r->_lineno);
        return NULL;
    }
    if(!r->ioc_table || r->ioc_table->state != 2) {
        if(r->meta_type == AMT_VALUESET || r->meta_type == AMT_VALUE) {
            arg->expr = r;
            if(r->module) arg->mod = r->module;
            (void)asn1f_parse_class_object(arg);
            arg->expr = saved_expr;
            arg->mod = saved_mod;
        }
    }
    rclass = asn1f_find_terminal_type(arg, r);
    if(!r->ioc_table || r->ioc_table->state != 2 || rclass != eclass) {
        FATAL("\"%s\" at line %d in information object set %s is not an "
              "object or object set of class %s (X.681 12.10)",
              r->Identifier, lineno, set->Identifier, eclass->Identifier);
        return NULL;
    }
    return r->ioc_table;
}

/* The table of an object or object set that an element refers to. */
static const asn1p_ioc_table_t *
_objset_operand_table(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                      const asn1p_constraint_t *ct) {
    return _objset_table_of(arg, set, eclass, _objset_lookup(arg, set, ct),
                            ct->_lineno);
}

/*
 * A parameterized information object set used where an object set element
 * can be written (X.683 8.1, 9.2): "P { S0 }", "P { { S0 | S1 } }". Its body
 * (kept as text by the scanner, see asn1f_hoist_table_object_sets()) is
 * evaluated in the module that defines it, with each parameter standing for
 * the table of its actual parameter (X.683 9.6).
 */
struct pset_env {
    const asn1p_paramlist_t *params;
    const asn1p_ioc_table_t **tables;
};
static const struct pset_env *g_pset_env;

/* The reference an element of an object set expression is made of, if any. */
static const asn1p_ref_t *
_objset_element_ref(const asn1p_constraint_t *ct) {
    if(ct->type == ACT_EL_VALUE && ct->value
       && ct->value->type == ATV_REFERENCED)
        return ct->value->value.reference;
    if(ct->type == ACT_EL_TYPE && ct->containedSubtype) {
        if(ct->containedSubtype->type == ATV_REFERENCED)
            return ct->containedSubtype->value.reference;
        if(ct->containedSubtype->type == ATV_TYPE
           && ct->containedSubtype->value.v_type->expr_type == A1TC_REFERENCE
           && !ct->containedSubtype->value.v_type->rhs_pspecs)
            return ct->containedSubtype->value.v_type->reference;
    }
    return NULL;
}

/* The table of the actual parameter the element names, or NULL. */
static const asn1p_ioc_table_t *
_pset_env_table(const asn1p_constraint_t *ct) {
    const asn1p_ref_t *ref = _objset_element_ref(ct);
    if(!g_pset_env || !ref || ref->comp_count != 1) return NULL;
    for(int k = 0; k < g_pset_env->params->params_count; k++) {
        if(strcmp(g_pset_env->params->params[k].argument,
                  ref->components[0].name) == 0)
            return g_pset_env->tables[k];
    }
    return NULL;
}

static asn1p_ioc_table_t *
_objset_pset_instance(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                      const asn1p_constraint_t *ct) {
    asn1p_expr_t *vt = ct->containedSubtype->value.v_type;
    const asn1p_ref_t *ref = vt->reference;
    const char *name = ref->components[ref->comp_count - 1].name;
    asn1p_module_t *pmod = NULL;
    asn1p_expr_t *pset = NULL;
    asn1p_expr_t *a;
    asn1p_ioc_table_t **act = NULL;
    asn1p_ioc_table_t *result = NULL;
    int cap, nact = 0, k;
    const char *btxt;
    size_t blen;

    if(ref->comp_count == 1)
        pset = _asn1f_find_pset(arg, arg->mod, name, strlen(name), &pmod);
    if(!pset) {
        FATAL("\"%s\" at line %d in information object set %s is not a "
              "parameterized information object set (X.683 8.1)",
              name, ct->_lineno, set->Identifier);
        return NULL;
    }
    cap = pset->lhs_params->params_count;
    TQ_FOR(a, &vt->rhs_pspecs->members, next) nact++;
    if(nact != cap) {
        FATAL("The parameterized information object set %s takes %d actual "
              "parameter(s), %d given, at line %d (X.683 9.2)",
              pset->Identifier, cap, nact, ct->_lineno);
        return NULL;
    }
    act = calloc(cap + 1, sizeof(*act));
    assert(act);
    k = 0;
    TQ_FOR(a, &vt->rhs_pspecs->members, next) {
        const asn1p_ioc_table_t *opt = NULL;
        if(a->meta_type == AMT_TYPEREF && a->reference
           && a->reference->comp_count == 1 && g_pset_env) {
            /* a parameter of the set this instance is written in */
            for(int q = 0; q < g_pset_env->params->params_count; q++) {
                if(strcmp(g_pset_env->params->params[q].argument,
                          a->reference->components[0].name) == 0)
                    opt = g_pset_env->tables[q];
            }
        }
        if(opt) {
            act[k] = _ot_copy(opt);
        } else if(a->meta_type == AMT_TYPEREF && a->reference) {
            opt = _objset_table_of(
                arg, set, eclass,
                asn1f_lookup_symbol(arg, NULL, a->reference), ct->_lineno);
            act[k] = opt ? _ot_copy(opt) : NULL;
        } else if(a->meta_type == AMT_VALUESET && a->constraints) {
            act[k] = _objset_eval(arg, set, eclass, a->constraints);
        } else {
            FATAL("The actual parameter %d of %s at line %d is not an "
                  "information object set (X.683 9.2)",
                  k + 1, pset->Identifier, ct->_lineno);
        }
        if(!act[k]) goto done;
        k++;
    }

    _asn1f_pset_body(pset, &btxt, &blen);
    {
        char *text = malloc(blen + 128);
        asn1p_t *asn;
        asn1p_module_t *tmod;
        asn1p_expr_t *body;
        int n;
        assert(text);
        n = snprintf(text, blen + 128,
                     "M DEFINITIONS ::=\nBEGIN\nX C ::= { %.*s }\nEND\n",
                     (int)blen, btxt);
        asn = asn1p_parse_buffer(text, n, pmod->source_file_name,
                                 ct->_lineno, A1P_NOFLAGS);
        free(text);
        tmod = asn ? TQ_FIRST(&(asn->modules)) : NULL;
        body = tmod ? TQ_REMOVE(&(tmod->members), next) : NULL;
        if(!body || !body->constraints) {
            FATAL("Cannot parse the body of the parameterized information "
                  "object set %s (X.683 8.1)", pset->Identifier);
            if(body) asn1p_expr_free(body);
            if(asn) asn1p_delete(asn);
            goto done;
        }
        body->parent_expr = NULL;
        asn1p_expr_set_source(body, pmod, pset->_lineno);
        if(body->constraints->type == ACT_CA_SET
           && body->constraints->el_count == 1) {
            asn1p_constraint_t *inner = body->constraints->elements[0];
            body->constraints->elements[0] = NULL;
            body->constraints->el_count = 0;
            asn1p_constraint_free(body->constraints);
            body->constraints = inner;
        }
        asn1p_delete(asn);
        {
            struct pset_env env;
            const struct pset_env *saved_env = g_pset_env;
            asn1p_module_t *saved_mod = arg->mod;
            asn1_namespace_t *saved_ns = arg->ns;
            env.params = pset->lhs_params;
            env.tables = (const asn1p_ioc_table_t **)(uintptr_t)act;
            g_pset_env = &env;
            if(pmod != saved_mod) {
                arg->mod = pmod;
                arg->ns = asn1_namespace_new_from_module(pmod, 1);
            }
            result = _objset_eval(arg, set, eclass, body->constraints);
            if(pmod != saved_mod) {
                asn1_namespace_free(arg->ns);
                arg->ns = saved_ns;
                arg->mod = saved_mod;
            }
            g_pset_env = saved_env;
        }
        asn1p_expr_free(body);
    }
done:
    for(k = 0; k < cap; k++) asn1p_ioc_table_free(act[k]);
    free(act);
    return result;
}

static asn1p_ioc_table_t *
_ot_copy(const asn1p_ioc_table_t *t) {
    asn1p_ioc_table_t *r = asn1p_ioc_table_new();
    asn1p_ioc_table_append(r, (asn1p_ioc_table_t *)(uintptr_t)t);
    r->extensible = t->extensible;
    r->root_rows = t->root_rows;
    return r;
}

static asn1p_ioc_table_t *
_objset_eval(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
             const asn1p_constraint_t *ct) {
    asn1p_ioc_table_t *acc = NULL;
    asn1p_ioc_table_t *sub;
    const asn1p_ioc_table_t *opt;
    enum objset_op op;
    int seen_ext = 0;
    size_t root_at_ext = 0;

    switch(ct->type) {
    case ACT_EL_EXT:
        acc = asn1p_ioc_table_new();
        acc->extensible = 1;
        return acc;
    case ACT_EL_VALUE:
        if(ct->value->type == ATV_UNPARSED) {
            asn1p_ioc_row_t *row = asn1p_ioc_row_new(eclass);
            int ret;
            assert(row);
            eclass->_type_unique_index++;
            ret = _asn1f_parse_object_text(
                arg, eclass, row, ct->value->value.string.buf + 1,
                ct->value->value.string.buf + ct->value->value.string.size - 1,
                eclass->_type_unique_index);
            if(ret) {
                LOG(ret, "Cannot parse %s of CLASS %s found at line %d",
                    set->Identifier, eclass->Identifier, set->_lineno);
                asn1p_ioc_row_delete(row);
                return NULL;
            }
            if(!eclass->ioc_table) eclass->ioc_table = asn1p_ioc_table_new();
            {
                asn1p_ioc_row_t *copy = asn1p_ioc_row_clone(row);
                if(_asn1f_add_unique_row(arg, eclass, copy) != 0) {
                    asn1p_ioc_row_delete(row);
                    return NULL;
                }
            }
            acc = asn1p_ioc_table_new();
            asn1p_ioc_table_add(acc, row);
            return acc;
        }
        /* FALLTHROUGH */
    case ACT_EL_TYPE:
        if(ct->containedSubtype && ct->containedSubtype->type == ATV_TYPE
           && ct->containedSubtype->value.v_type->rhs_pspecs)
            return _objset_pset_instance(arg, set, eclass, ct);
        opt = _pset_env_table(ct);
        if(!opt) opt = _objset_operand_table(arg, set, eclass, ct);
        return opt ? _ot_copy(opt) : NULL;
    case ACT_CA_AEX:
        FATAL("ALL EXCEPT in information object set %s at line %d: it "
              "shall not be used when the elements are information objects "
              "(X.680 50.3)",
              set->Identifier, ct->_lineno);
        return NULL;
    case ACT_CA_UNI:
        op = OSO_UNION;
        break;
    case ACT_CA_INT:
        op = OSO_INTERSECTION;
        break;
    case ACT_CA_EXC:
        op = OSO_EXCEPT;
        break;
    case ACT_CA_SET:
    case ACT_CA_CSV:
        op = OSO_UNION;
        break;
    default:
        FATAL("Unsupported element of information object set %s at line %d",
              set->Identifier, ct->_lineno);
        return NULL;
    }

    if(ct->type == ACT_CA_EXC && ct->el_count != 2) {
        FATAL("Malformed EXCEPT in information object set %s at line %d",
              set->Identifier, ct->_lineno);
        return NULL;
    }

    acc = asn1p_ioc_table_new();
    for(size_t i = 0; i < ct->el_count; i++) {
        asn1p_ioc_table_t *next;
        if(ct->elements[i]->type == ACT_EL_EXT) {
            /* "...": what precedes is the root (X.681 12.3) */
            seen_ext = 1;
            root_at_ext = acc->rows;
            continue;
        }
        sub = _objset_eval(arg, set, eclass, ct->elements[i]);
        if(!sub) {
            asn1p_ioc_table_free(acc);
            return NULL;
        }
        if(i == 0) {
            asn1p_ioc_table_free(acc);
            acc = sub;
            continue;
        }
        if(seen_ext) {
            /* the additional element set joins as additions: the root is
             * what precedes the marker, so union only of "all" rows */
            size_t nroot = root_at_ext;
            asn1p_ioc_table_t *prev = acc;
            asn1p_ioc_table_t *r = asn1p_ioc_table_new();
            for(size_t k = 0; k < nroot; k++)
                asn1p_ioc_table_add(r, asn1p_ioc_row_clone(prev->row[k]));
            r->root_rows = nroot;
            for(size_t k = nroot; k < prev->rows; k++)
                asn1p_ioc_table_add(r, asn1p_ioc_row_clone(prev->row[k]));
            for(size_t k = 0; k < sub->rows; k++) {
                if(!_ot_has((const asn1p_ioc_row_t *const *)r->row, r->rows,
                            sub->row[k]))
                    asn1p_ioc_table_add(r, asn1p_ioc_row_clone(sub->row[k]));
            }
            r->extensible = 1;
            asn1p_ioc_table_free(prev);
            asn1p_ioc_table_free(sub);
            acc = r;
            continue;
        }
        next = _ot_combine(op, acc, sub);
        asn1p_ioc_table_free(acc);
        asn1p_ioc_table_free(sub);
        acc = next;
    }
    if(seen_ext) {
        if(!acc->extensible) acc->root_rows = root_at_ext < acc->rows
                                                  ? root_at_ext
                                                  : acc->rows;
        acc->extensible = 1;
    }
    return acc;
}

static int
_asn1f_parse_object_set_arithmetic(arg_t *arg, asn1p_expr_t *expr,
                                   asn1p_expr_t *eclass) {
    asn1p_ioc_table_t *result;

    expr->ioc_table->state = 1;
    result = _objset_eval(arg, expr, eclass, expr->constraints);
    if(!result) {
        asn1p_ioc_table_free(expr->ioc_table);
        expr->ioc_table = NULL;
        return -1;
    }
    if(result->rows == 0 && !result->extensible) {
        FATAL("Information object set %s at line %d has no objects and is "
              "not extensible: an object set has at least one object "
              "(X.681 12.3), and an empty inextensible set is allowed in "
              "set arithmetic but shall not be used in a table constraint "
              "(X.681 15.12)",
              expr->Identifier, expr->_lineno);
        asn1p_ioc_table_free(result);
        asn1p_ioc_table_free(expr->ioc_table);
        expr->ioc_table = NULL;
        return -1;
    }
    asn1p_ioc_table_free(expr->ioc_table);
    expr->ioc_table = result;
    result->state = 2;
    return 0;
}

/*
 * A value assigned to an identifier (UNIQUE) field shall be unambiguous within
 * a defined information object set (X.681 9.7): two different objects of the
 * set (extension additions included) shall not have the same value there.
 * Equal objects were already dropped as duplicates. The values are compared
 * as the comparison of a duplicate row does.
 */
static const asn1p_value_t *
_asn1f_unique_abstract_value(arg_t *arg, asn1p_expr_t *cv) {
    asn1p_expr_t *term;
    if(!cv->value || cv->value->type != ATV_REFERENCED) return cv->value;
    term = asn1f_find_terminal_value(arg, cv);
    return (term && term->value) ? term->value : cv->value;
}

static int
_asn1f_unique_same(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b) {
    if(a->value && b->value
       && (a->value->type == ATV_REFERENCED
           || b->value->type == ATV_REFERENCED)) {
        /* a value reference and the value it names are the same value */
        const asn1p_value_t *va = _asn1f_unique_abstract_value(arg, a);
        const asn1p_value_t *vb = _asn1f_unique_abstract_value(arg, b);
        if(va->type != ATV_REFERENCED && vb->type != ATV_REFERENCED)
            return asn1p_value_compare(va, vb) == 0;
    }
    return asn1p_expr_compare(a, b) == 0;
}

/*
 * The value of an identifier field in an object: the setting or, when the
 * object omits it, the DEFAULT of the field (X.681 9.7: the value an object
 * has in the field, a default included). NULL when it has none.
 */
static const asn1p_value_t *
_asn1f_unique_cell_value(arg_t *arg, const struct asn1p_ioc_cell_s *c) {
    if(c->value) return _asn1f_unique_abstract_value(arg, c->value);
    if((c->field->marker.flags & EM_DEFAULT) == EM_DEFAULT
       && c->field->marker.default_value) {
        asn1p_expr_t tmp = *c->field;
        tmp.meta_type = AMT_VALUE;
        tmp.value = c->field->marker.default_value;
        return _asn1f_unique_abstract_value(arg, &tmp);
    }
    return NULL;
}

static int
_asn1f_check_unique_fields(arg_t *arg, asn1p_expr_t *set) {
    const asn1p_ioc_table_t *it = set->ioc_table;

    if(!it) return 0;
    for(size_t i = 0; i < it->rows; i++) {
        const asn1p_ioc_row_t *a = it->row[i];
        for(size_t j = i + 1; j < it->rows; j++) {
            const asn1p_ioc_row_t *b = it->row[j];
            if(a->columns != b->columns) continue;
            if(asn1p_ioc_row_match(a, b) == 0) continue;
            for(size_t c = 0; c < a->columns; c++) {
                const struct asn1p_ioc_cell_s *ca = &a->column[c];
                const struct asn1p_ioc_cell_s *cb = &b->column[c];
                const asn1p_value_t *va;
                if(!ca->field->unique) continue;
                if(ca->value && cb->value) {
                    if(!_asn1f_unique_same(arg, ca->value, cb->value))
                        continue;
                    va = ca->value->value;
                } else {
                    /* an omitted field has its DEFAULT, if it has one */
                    const asn1p_value_t *vb;
                    va = _asn1f_unique_cell_value(arg, ca);
                    vb = _asn1f_unique_cell_value(arg, cb);
                    if(!va || !vb) continue;
                    if(va->type == ATV_REFERENCED
                       || vb->type == ATV_REFERENCED
                       || asn1p_value_compare(va, vb) != 0)
                        continue;
                }
                FATAL("Information object set %s at line %d has two "
                      "different objects with the value %s in the "
                      "identifier field %s%s: a value of an identifier "
                      "field shall be unambiguous within an information "
                      "object set (X.681 9.7)",
                      set->Identifier, set->_lineno,
                      asn1f_printable_value((asn1p_value_t *)(uintptr_t)va),
                      ca->field->Identifier,
                      (ca->value && cb->value) ? ""
                                               : " (an omitted field has "
                                                 "its DEFAULT)");
                return -1;
            }
        }
    }
    return 0;
}

int
asn1f_parse_class_object(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *eclass;
    enum {
        FROM_VALUE,
        FROM_CONSTRAINT,
        FROM_ARITHMETIC,
    } source = FROM_VALUE;

	if(expr->ioc_table && expr->ioc_table->state == 2)
		return 0;	/* Already computed (as an operand of another set) */

	if(expr->meta_type == AMT_VALUE
	&& expr->expr_type == A1TC_REFERENCE
	&& expr->value && expr->value->type == ATV_UNPARSED) {
        source = FROM_VALUE;
    } else if(expr->meta_type != AMT_VALUESET
	|| expr->expr_type != A1TC_REFERENCE) {
        return 0;
    } else if(expr->value && expr->value->type == ATV_UNPARSED) {
        source = FROM_VALUE;
    } else if(!expr->value) {
        if(asn1f_object_set_is_arithmetic(arg, expr->constraints)) {
            source = FROM_ARITHMETIC;
        } else if(_asn1f_constraint_looks_like_object_set(arg, expr->constraints)) {
            source = FROM_CONSTRAINT;
        } else {
            return 0;
        }
    } else {
        return 0;
    }

	/*
	 * Find the governing class.
	 */
	eclass = asn1f_find_terminal_type(arg, expr);
	if(!eclass
	|| eclass->meta_type != AMT_OBJECTCLASS
	|| eclass->expr_type != A1TC_CLASSDEF) {
		return 0;
	}

	DEBUG("Value %s of CLASS %s found at line %d",
		expr->Identifier, eclass->Identifier, expr->_lineno);

    struct parse_object_key key = {
        .arg = arg,
        .expr = expr,
        .eclass = eclass,
        .sequence = eclass->_type_unique_index
    };

    if(!expr->ioc_table) {
        expr->ioc_table = asn1p_ioc_table_new();
    }

    if(!eclass->ioc_table) {
        eclass->ioc_table = asn1p_ioc_table_new();
    }

    switch(source) {
    case FROM_ARITHMETIC:
        if(_asn1f_parse_object_set_arithmetic(arg, expr, eclass) != 0) {
            return -1;
        }
        return _asn1f_check_unique_fields(arg, expr);
    case FROM_VALUE:
        if(_asn1f_parse_object_cb(expr->value->value.string.buf + 1,
                           expr->value->value.string.size - 2, &key)
           != 0) {
            return -1;
        }
        break;
    case FROM_CONSTRAINT:
        if(_asn1f_foreach_unparsed(arg, expr->constraints,
                                   _asn1f_parse_object_cb, &key)
           != 0) {
            return -1;
        }
    }

    eclass->_type_unique_index = key.sequence;
    expr->ioc_table->state = 2;

	return _asn1f_check_unique_fields(arg, expr);
}

#define	SKIPSPACES	for(; buf < bend && isspace(*buf); buf++)

static int
_asn1f_parse_class_object_data(arg_t *arg, asn1p_expr_t *eclass,
		struct asn1p_ioc_row_s *row, asn1p_wsyntx_t *syntax,
		const uint8_t *buf, const uint8_t *bend,
		int optional_mode, const uint8_t **newpos, int counter) {
	struct asn1p_wsyntx_chunk_s *chunk;
	int ret;

	TQ_FOR(chunk, (&syntax->chunks), next) {
		switch(chunk->type) {
		case WC_LITERAL: {
			int token_len = strlen(chunk->content.token);
			SKIPSPACES;
			if(bend - buf < token_len
			|| memcmp(buf, chunk->content.token, token_len)) {
				if(!optional_mode) {
					FATAL("While parsing object class value %s at line %d: Expected: \"%s\", found: \"%s\"",
					arg->expr->Identifier, arg->expr->_lineno, chunk->content.token, buf);
				}
				if(newpos) *newpos = buf;
				return -1;
			}
			buf += token_len;
		    } break;
		case WC_WHITESPACE: break;	/* Ignore whitespace */
		case WC_FIELD: {
			struct asn1p_ioc_cell_s *cell;
			asn1p_wsyntx_chunk_t *next_literal;
			const uint8_t *buf_old = buf;
			const uint8_t *p = 0;

			SKIPSPACES;

			next_literal = asn1f_next_literal_chunk(syntax, chunk, buf);
			if(!next_literal) {
				p += (bend - p);
			} else {
				p = (uint8_t *)strstr((const char *)buf, (const char *)next_literal->content.token);
				if(!p) {
					if (!optional_mode)
						FATAL("Next literal \"%s\" not found !", next_literal->content.token);

					if(newpos) *newpos = buf_old;
					return -1;
				}
			}
			cell = asn1p_ioc_row_cell_fetch(row,
					chunk->content.token);
			if(cell == NULL) {
				FATAL("Field reference %s found in WITH SYNAX {} clause does not match actual field in Object Class %s",
					chunk->content.token,
					eclass->Identifier, eclass->_lineno);
				if(newpos) *newpos = buf;
				return -1;
			}
			DEBUG("Reference %s satisfied by %s (%d)",
				chunk->content.token,
				buf, p - buf);
			ret = _asn1f_assign_cell_value(arg, cell, buf, p, counter);
			if(ret) return ret;
			buf = p;
			if(newpos) *newpos = buf;
		    } break;
		case WC_OPTIONALGROUP: {
			const uint8_t *np = 0;
			SKIPSPACES;
			ret = _asn1f_parse_class_object_data(arg, eclass, row,
				chunk->content.syntax, buf, bend, 1, &np, counter);
			if(newpos) *newpos = np;
			if(ret && np != buf)
				return ret;
			buf = np;
		    } break;
		}
	}


	if(newpos) *newpos = buf;
	return 0;
}


/*
 * A field written "&obj Class" or "&Objs Class" is read by the grammar as a
 * fixed type value (set) field, as a class is written as a type is: it is an
 * object (set) field when the name after the field name is a class (X.681 9.8,
 * 9.9).
 */
static int
_asn1f_field_has_class_type(arg_t *arg, const asn1p_expr_t *field) {
    asn1p_expr_t *ft = TQ_FIRST(&field->members);
    asn1p_expr_t *r;
    if(field->expr_type != A1TC_CLASSFIELD_FTVFS
       && field->expr_type != A1TC_CLASSFIELD_FTVSFS)
        return 0;
    if(!ft || !ft->reference) return 0;
    r = WITH_MODULE(field->module ? field->module : arg->mod,
                    asn1f_lookup_symbol(arg, NULL, ft->reference));
    return r && r->meta_type == AMT_OBJECTCLASS;
}

/*
 * The setting of a field that is not a type field or a fixed type value field
 * (a variable-type value field, a value set field, an object field, an
 * object set field; X.681 9.4, 9.5, 9.6, 9.8, 9.9, 11.7): no table of
 * the code generator is built on such a field, so the setting is checked
 * for its shape and noted as given, and the cell keeps no value (it is
 * emitted as undefined, as for an OPTIONAL field left out).
 */
static int
_asn1f_check_setting_only(arg_t *arg, struct asn1p_ioc_cell_s *cell,
                          const uint8_t *buf, const uint8_t *bend) {
    const char *what;
    int braces = 0;
    int is_class = _asn1f_field_has_class_type(arg, cell->field);

    while(bend > buf && isspace(bend[-1])) bend--;
    for(; buf < bend && isspace(*buf); buf++);
    switch(cell->field->expr_type) {
    case A1TC_CLASSFIELD_FTVSFS:
        if(is_class) {
            what = "an object set"; braces = 1; break;
        }
        /* FALLTHROUGH */
    case A1TC_CLASSFIELD_VTVSFS:
        what = "a value set"; braces = 1; break;
    case A1TC_CLASSFIELD_OSFS:
        what = "an object set"; braces = 1; break;
    case A1TC_CLASSFIELD_OFS:
        what = "an object"; break;
    case A1TC_CLASSFIELD_FTVFS:
        what = is_class ? "an object" : "a value"; break;
    default:
        what = "a value"; break;
    }
    if(buf >= bend || (braces && (*buf != '{' || bend[-1] != '}'))) {
        FATAL("The setting of the field %s in %s at line %d is not %s "
              "(X.681 11.7)",
              cell->field->Identifier, arg->expr->Identifier,
              arg->expr->_lineno, what);
        return -1;
    }
    cell->given = 1;
    return 0;
}

static int
_asn1f_assign_cell_value(arg_t *arg, struct asn1p_ioc_cell_s *cell,
                         const uint8_t *buf, const uint8_t *bend, int counter) {
    asn1p_expr_t *expr = (asn1p_expr_t *)NULL;
	char *mivr; /* Most Immediate Value Representation */
	int new_ref = 1;
	asn1p_t *asn;
	asn1p_expr_t *type_expr = (asn1p_expr_t *)NULL;
	int i, ret = 0, psize;
	char *pp;

	if((bend - buf) <= 0) {
		FATAL("Assignment warning: empty string is being assigned into %s for %s at line %d",
			cell->field->Identifier,
			arg->expr->Identifier, arg->expr->_lineno);
		return -1;
	}

	if(cell->field->expr_type != A1TC_CLASSFIELD_TFS
	   && (cell->field->expr_type != A1TC_CLASSFIELD_FTVFS
	       || _asn1f_field_has_class_type(arg, cell->field)))
		return _asn1f_check_setting_only(arg, cell, buf, bend);

	mivr = malloc(bend - buf + 1);
	assert(mivr);
	memcpy(mivr, buf, bend - buf);
	mivr[bend - buf] = '\0';
	/* remove trailing space */
	for (i = bend - buf - 1; (i > 0) && isspace(mivr[i]); i--)
		mivr[i] = '\0';

	/* This value 100 should be larger than following formatting string */
	psize = bend - buf + 100;
	pp = calloc(1, psize);
	if(pp == NULL) {
		free(mivr);
		return -1;
	}

	if(cell->field->expr_type == A1TC_CLASSFIELD_TFS) {
		ret = snprintf(pp, psize,
			"M DEFINITIONS ::=\nBEGIN\n"
			"V ::= %s\n"
			"END\n",
			mivr
		);
	} else if(cell->field->expr_type == A1TC_CLASSFIELD_FTVFS) {
		const char *tname;
		type_expr = TQ_FIRST(&(cell->field->members));
		if(type_expr->reference)
			tname = type_expr->reference->components[0].name;
		else if(_asn1f_cell_inline_composite(type_expr->expr_type))
			/*
			 * The value of a SEQUENCE, SET, CHOICE, SEQUENCE OF or SET
			 * OF type written in the class: its notation does not
			 * depend on the type (X.680 25.3, 29.8, 30.3), so the
			 * type's keyword, which is not a type of its own without
			 * its body, is replaced by a type the grammar takes; the
			 * generator reads the value against the field's type.
			 */
			tname = "NULL";
		else
			tname = _asn1p_expr_type2string(type_expr->expr_type);
		ret = snprintf(pp, psize,
				"M DEFINITIONS ::=\nBEGIN\n"
				"v %s ::= %s\n"
				"END\n",
				tname, mivr
			);
	} else {
		assert(!"unreachable: other field kinds are handled above");
	}
	DEBUG("ASN.1:\n\n%s\n", pp);

	assert(ret < psize);
	psize = ret;

	asn = asn1p_parse_buffer(pp, psize,
		arg->expr->module->source_file_name, arg->expr->_lineno, A1P_NOFLAGS);
	free(pp);
	if(asn == NULL) {
		FATAL("Cannot parse Setting token %s "
			"at line %d",
			mivr,
			arg->expr->_lineno
		);
		free(mivr);
		return -1;
	} else {
        asn1p_module_t *mod = TQ_FIRST(&(asn->modules));
        assert(mod);

        /* This member removal is safe with respect to members hash since the
         * entire asn module will be deleted down below.
         */
        expr = TQ_REMOVE(&(mod->members), next);
		assert(expr);

        expr->parent_expr = NULL;
        asn1p_expr_set_source(expr, arg->expr->module, arg->expr->_lineno);
        expr->_type_unique_index = counter;
        DEBUG("Parsed identifier %s, mivr [%s], reference [%s] value [%s]",
              expr->Identifier, mivr, asn1p_ref_string(expr->reference),
              asn1f_printable_value(expr->value));
        free(expr->Identifier);
        if(expr->value) {
			expr->Identifier = strdup(asn1f_printable_value(expr->value));
        } else if (expr->reference) {
			expr->Identifier = strdup(expr->reference->components[expr->reference->comp_count - 1].name);
		} else {
			expr->Identifier = mivr;
		}
		asn1p_delete(asn);
	}

	/*
	 * The value of a field whose type is written inline with named
	 * numbers (ENUMERATED { a, b }, INTEGER { x(1) }, BIT STRING { f(0) })
	 * is an identifier of that type: the parse above saw only the type's
	 * keyword, so resolve the identifier against the field's own list.
	 */
	if(type_expr && !type_expr->reference && expr->value
	   && expr->value->type == ATV_REFERENCED
	   && expr->value->value.reference->comp_count == 1
	   && (type_expr->expr_type == ASN_BASIC_ENUMERATED
	       || type_expr->expr_type == ASN_BASIC_INTEGER
	       || type_expr->expr_type == ASN_BASIC_BIT_STRING)) {
		const char *id = expr->value->value.reference->components[0].name;
		asn1p_expr_t *m;
		TQ_FOR(m, &(type_expr->members), next) {
			if(m->Identifier && m->expr_type == A1TC_UNIVERVAL
			   && m->value && m->value->type == ATV_INTEGER
			   && strcmp(m->Identifier, id) == 0) {
				asn1p_value_t *nv =
					asn1p_value_fromint(m->value->value.v_integer);
				if(nv) {
					asn1p_value_free(expr->value);
					expr->value = nv;
				}
				break;
			}
		}
	}

	if(expr->reference &&
		!asn1f_lookup_symbol(arg, expr->rhs_pspecs, expr->reference)) {

		if(!type_expr) {
			FATAL("Cannot find %s referenced by %s at line %d",
				mivr, arg->expr->Identifier,
				arg->expr->_lineno);
			asn1p_expr_free(expr);
			free(mivr);
			return -1;
		}
		asn1p_ref_free(expr->reference);
		new_ref = 0;
		expr->reference = type_expr->reference;
		if (asn1f_value_resolve(arg, expr, 0)) {
			expr->reference = 0;
			asn1p_expr_free(expr);
			FATAL("Cannot find %s referenced by %s at line %d",
				mivr, arg->expr->Identifier,
				arg->expr->_lineno);
			free(mivr);
			return -1;
		}
	}

	DEBUG("Field %s assignment of %s got %s",
		cell->field->Identifier, mivr, expr->Identifier);

	/*
	 * A type written directly in the object (TYPE INTEGER (0..7),
	 * TYPE SEQUENCE { a INTEGER (0..3) }) was parsed on its own, after the
	 * module's fixing passes: run their per-type steps on it now, or it
	 * misses the module's tagging (AUTOMATIC TAGS), enumerator numbering,
	 * PER constraints and constraint checks.
	 */
	if(expr->meta_type == AMT_TYPE
	   && _asn1f_cell_type_constraints(arg, expr)) {
		FATAL("Cannot process the type %s at line %d",
			mivr, arg->expr->_lineno);
		if(expr->Identifier != mivr) free(mivr);
		asn1p_expr_free(expr);
		return -1;
	}

	cell->value = expr;
	cell->new_ref = new_ref;

	if(expr->Identifier != mivr) {
		free(mivr);
    }

	return 0;
}

static asn1p_wsyntx_chunk_t *
asn1f_next_literal_chunk(asn1p_wsyntx_t *syntax, asn1p_wsyntx_chunk_t *chunk, const uint8_t *buf)
{
	asn1p_wsyntx_chunk_t *next_chunk;

	next_chunk = TQ_NEXT(chunk, next);
	do {
		if(next_chunk == (struct asn1p_wsyntx_chunk_s *)0) {
			if(!syntax->parent)
				break;
			next_chunk = TQ_NEXT(syntax->parent, next);
		} else if(next_chunk->type == WC_LITERAL) {
			if(strstr((const char *)buf, (char *)next_chunk->content.token))
				break;
			if(!syntax->parent)
				break;
			next_chunk = TQ_NEXT(syntax->parent, next);
		} else if(next_chunk->type == WC_WHITESPACE) {
			next_chunk = TQ_NEXT(next_chunk, next);
		} else if(next_chunk->type == WC_OPTIONALGROUP) {
			syntax = next_chunk->content.syntax;
			next_chunk = TQ_FIRST(((&next_chunk->content.syntax->chunks)));
		} else 
			break;
	} while (next_chunk);

	return next_chunk;
}

/* The per-type steps of the module fixing pipeline (asn1fix.c: fix_simple,
 * dereference types, top-level and constructed tagging / extensibility /
 * COMPONENTS OF, automatic tagging, BIT STRING, constraint resolution,
 * constraint pull-up), for a type that
 * was parsed from an object cell after that pipeline had run. Tagging uses
 * the module of the object set (arg->mod), so AUTOMATIC TAGS apply as they
 * do to the module's own types. */
static int
_cell_fix_simple(arg_t *arg) {
	int rvalue = 0;
	int ret = asn1f_fix_enum(arg);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_integer(arg);
	RET2RVAL(ret, rvalue);
	return rvalue;
}

static int
_cell_fix_constructed(arg_t *arg) {
	int rvalue = 0;
	int ret;
	switch(arg->expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		break;
	default:
		return 0;
	}
	ret = asn1f_check_unique_expr(arg);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_constr_ext(arg);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_constr_tag(arg, 0);
	RET2RVAL(ret, rvalue);
	ret = asn1f_pull_components_of(arg);
	RET2RVAL(ret, rvalue);
	return rvalue;
}

static int
_cell_resolve_constraints(arg_t *arg) {
	asn1p_expr_t *top = asn1f_find_terminal_type(arg, arg->expr);
	return asn1constraint_resolve(arg, arg->expr->constraints,
								  top ? top->expr_type : A1TC_INVALID, 0);
}

static int
_cell_pullup_constraints(arg_t *arg) {
	return asn1constraint_pullup(arg);
}

static int
_asn1f_cell_type_constraints(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *saved = arg->expr;
	int rvalue = 0;
	int ret;

	arg->expr = expr;
	ret = asn1f_recurse_expr(arg, _cell_fix_simple);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, asn1f_fix_dereference_types);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_constr_tag(arg, 1);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_fix_constructed);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, asn1f_fix_constr_autotag);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, asn1f_fix_bit_string);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_resolve_constraints);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_pullup_constraints);
	RET2RVAL(ret, rvalue);
	arg->expr = saved;

	return rvalue < 0 ? -1 : 0;
}


/*
 * Parameterized information object sets (X.683 8.1, 9.2) are kept as the
 * parameterized type "Name { Class : Param } ::= Class (CONSTRAINED BY
 * { --PSET-- ObjectSetSpec })" (asn1p_lex_wrap.c). A use "Name { Actual, ... }"
 * in an object set expression is replaced here by the ObjectSetSpec with each
 * parameter replaced by "( Actual )" (X.683 9.6: the actual parameter takes
 * the place of the parameter), before the text is parsed as a set.
 */
/* Whether m is a parameterized information object set assignment. */
static int
_asn1f_is_pset(const asn1p_expr_t *m) {
    const asn1p_constraint_t *ct;
    if(!m->lhs_params || !m->Identifier || !m->constraints) return 0;
    ct = m->constraints;
    if(ct->type == ACT_CA_SET && ct->el_count == 1) ct = ct->elements[0];
    return ct->type == ACT_CT_CTDBY && ct->value
           && ct->value->type == ATV_UNPARSED
           && ct->value->value.string.size > 12
           && strncmp((const char *)ct->value->value.string.buf + 1,
                      " --PSET-- ", 10) == 0;
}

/*
 * The parameterized set of that name: one of this module or, as for any
 * symbol, one imported into it (X.683 8.1: it is an assignment like the
 * others), perhaps through several modules. *pmod is the module that has it.
 */
static asn1p_expr_t *
_asn1f_find_pset(arg_t *arg, asn1p_module_t *from, const char *name,
                 size_t len, asn1p_module_t **pmod) {
    char ident[128];
    asn1p_module_t *mod = from;
    int hops;

    if(len == 0 || len >= sizeof(ident)) return NULL;
    memcpy(ident, name, len);
    ident[len] = '\0';
    for(hops = 0; hops < 8 && mod; hops++) {
        asn1p_expr_t *m = asn1f_lookup_in_module(mod, ident);
        if(m && m->module == mod && _asn1f_is_pset(m)) {
            if(pmod) *pmod = mod;
            return m;
        }
        if(m) return NULL;
        mod = asn1f_lookup_in_imports(arg, mod, ident);
    }
    return NULL;
}

/* The text between the braces of "{ --PSET-- body }" */
static void
_asn1f_pset_body(const asn1p_expr_t *pset, const char **btxt, size_t *blen) {
    const asn1p_constraint_t *ct = pset->constraints;
    if(ct->type == ACT_CA_SET && ct->el_count == 1) ct = ct->elements[0];
    *btxt = (const char *)ct->value->value.string.buf + 1 + 10;
    *blen = ct->value->value.string.size - 1 - 10 - 1;
}

static int
_asn1f_isident(int c) {
    return isalnum(c) || c == '-';
}

static char *_asn1f_expand_psets(arg_t *arg, asn1p_module_t *ctx,
                                 const char *in, size_t len,
                                 int depth, int line);

/* Replace the identifiers of the parameters in the body. */
static char *
_asn1f_pset_instantiate(arg_t *arg, asn1p_expr_t *pset,
                        asn1p_module_t *pmod, char **actual,
                        const char *body, size_t blen) {
    char *out = NULL;
    size_t olen = 0;
    size_t i = 0;
    while(i < blen) {
        if(body[i] == '-' && i + 1 < blen && body[i + 1] == '-') {
            /* a comment */
            size_t j = i + 2;
            while(j + 1 < blen && !(body[j] == '-' && body[j + 1] == '-')) j++;
            j = (j + 2 <= blen) ? j + 2 : blen;
            out = realloc(out, olen + (j - i) + 1);
            memcpy(out + olen, body + i, j - i);
            olen += j - i;
            i = j;
        } else if(isalpha((unsigned char)body[i]) && (!i || !_asn1f_isident((unsigned char)body[i - 1])) && (!i || (body[i - 1] != '&' && body[i - 1] != '.'))) {
            size_t j = i;
            int k, hit = -1;
            while(j < blen && _asn1f_isident((unsigned char)body[j])) j++;
            for(k = 0; k < pset->lhs_params->params_count; k++) {
                const char *a = pset->lhs_params->params[k].argument;
                if(strlen(a) == j - i && strncmp(a, body + i, j - i) == 0)
                    hit = k;
            }
            if(hit >= 0) {
                size_t al = strlen(actual[hit]);
                out = realloc(out, olen + al + 8);
                memcpy(out + olen, " ( ", 3);
                memcpy(out + olen + 3, actual[hit], al);
                memcpy(out + olen + 3 + al, " ) ", 3);
                olen += al + 6;
            } else {
                /*
                 * A name of the body means what it means in the module of
                 * the parameterized set: write it with that module when it
                 * is used from another one.
                 */
                const char *qual = NULL;
                char tok[128];
                if(pmod != arg->mod && isupper((unsigned char)body[i])
                   && j - i < sizeof(tok)) {
                    memcpy(tok, body + i, j - i);
                    tok[j - i] = '\0';
                    if(_asn1f_find_pset(arg, pmod, tok, strlen(tok), NULL)) {
                        qual = NULL; /* expanded in the module of pset */
                    } else if(asn1f_lookup_in_module(pmod, tok)) {
                        qual = pmod->ModuleName;
                    } else {
                        asn1p_module_t *im =
                            asn1f_lookup_in_imports(arg, pmod, tok);
                        if(im) qual = im->ModuleName;
                    }
                }
                if(qual) {
                    size_t ql = strlen(qual);
                    out = realloc(out, olen + ql + 1 + (j - i) + 1);
                    memcpy(out + olen, qual, ql);
                    out[olen + ql] = '.';
                    olen += ql + 1;
                }
                out = realloc(out, olen + (j - i) + 1);
                memcpy(out + olen, body + i, j - i);
                olen += j - i;
            }
            i = j;
        } else {
            out = realloc(out, olen + 2);
            out[olen++] = body[i++];
        }
        out[olen] = '\0';
    }
    (void)arg;
    if(!out) out = strdup("");
    out[olen] = '\0';
    return out;
}

static char *
_asn1f_expand_psets(arg_t *arg, asn1p_module_t *ctx, const char *in,
                    size_t len, int depth,
                    int line) {
    char *out = NULL;
    size_t olen = 0, i = 0;

    if(depth > 8) {
        FATAL("A parameterized information object set at line %d is "
              "defined in terms of itself (X.683)", line);
        return NULL;
    }
    out = malloc(1);
    out[0] = '\0';
    while(i < len) {
        size_t start = i, j;
        asn1p_expr_t *pset = NULL;
        asn1p_module_t *pmod = NULL;
        if(in[i] == '-' && i + 1 < len && in[i + 1] == '-') {
            j = i + 2;
            while(j + 1 < len && !(in[j] == '-' && in[j + 1] == '-')) j++;
            j = (j + 2 <= len) ? j + 2 : len;
        } else if(isalpha((unsigned char)in[i]) && (!i || (!_asn1f_isident((unsigned char)in[i - 1]) && in[i - 1] != '&' && in[i - 1] != '.'))) {
            j = i;
            while(j < len && _asn1f_isident((unsigned char)in[j])) j++;
            pset = _asn1f_find_pset(arg, ctx, in + i, j - i, &pmod);
        } else {
            j = i + 1;
        }
        if(pset) {
            size_t k = j;
            int nact = 0, d = 0, cap = pset->lhs_params->params_count;
            char **actual = calloc(cap + 1, sizeof(char *));
            size_t astart;
            const char *btxt;
            size_t blen;
            char *inst, *exp;

            while(k < len && isspace((unsigned char)in[k])) k++;
            if(k >= len || in[k] != '{') {
                FATAL("The parameterized information object set %s needs "
                      "%d actual parameter(s) at line %d (X.683 9.2)",
                      pset->Identifier, cap, line);
                free(actual); free(out);
                return NULL;
            }
            k++;
            astart = k;
            for(; k < len; k++) {
                if(in[k] == '{' || in[k] == '(') d++;
                else if((in[k] == '}' || in[k] == ')') && d > 0) d--;
                else if(in[k] == ',' || in[k] == '}') {
                    if(d) continue;
                    if(nact < cap) {
                        actual[nact] = malloc(k - astart + 1);
                        memcpy(actual[nact], in + astart, k - astart);
                        actual[nact][k - astart] = '\0';
                    }
                    nact++;
                    astart = k + 1;
                    if(in[k] == '}') break;
                }
            }
            if(k >= len || nact != cap) {
                FATAL("The parameterized information object set %s takes "
                      "%d actual parameter(s), %d given, at line %d "
                      "(X.683 9.2)", pset->Identifier, cap, nact, line);
                for(k = 0; k < (size_t)cap; k++) free(actual[k]);
                free(actual); free(out);
                return NULL;
            }
            /* the actual parameters are written in the module of the use */
            for(size_t q = 0; q < (size_t)cap; q++) {
                char *e = _asn1f_expand_psets(arg, ctx, actual[q],
                                              strlen(actual[q]), depth + 1,
                                              line);
                if(!e) {
                    for(size_t r = 0; r < (size_t)cap; r++) free(actual[r]);
                    free(actual); free(out);
                    return NULL;
                }
                free(actual[q]);
                actual[q] = e;
            }
            /* "{ --PSET-- body }" without the braces and the marker */
            _asn1f_pset_body(pset, &btxt, &blen);
            inst = _asn1f_pset_instantiate(arg, pset, pmod, actual, btxt,
                                           blen);
            for(size_t q = 0; q < (size_t)cap; q++) free(actual[q]);
            free(actual);
            exp = _asn1f_expand_psets(arg, pmod, inst, strlen(inst), depth + 1,
                                      line);
            free(inst);
            if(!exp) { free(out); return NULL; }
            out = realloc(out, olen + strlen(exp) + 8);
            memcpy(out + olen, " ( ", 3);
            strcpy(out + olen + 3, exp);
            olen += 3 + strlen(exp);
            memcpy(out + olen, " ) ", 4);
            olen += 3;
            free(exp);
            i = k + 1;
            continue;
        }
        out = realloc(out, olen + (j - start) + 1);
        memcpy(out + olen, in + start, j - start);
        olen += j - start;
        out[olen] = '\0';
        i = j;
    }
    return out;
}

/*
 * Table constraint with an object set expression (X.682 10.3
 * SimpleTableConstraint ::= ObjectSet): "CL.&id({ S0 ^ S1 })". The scanner
 * hands "{ ... }" to the grammar as CONSTRAINED BY { --OBJSET-- ... }
 * (asn1p_lex_wrap.c). Here the text becomes an information object set of
 * the class of the field, a hidden member of the module, and the constraint
 * becomes the table constraint of that set, as if it was written by name.
 */
static int
_asn1f_hoist_one(arg_t *arg, asn1p_expr_t *expr, asn1p_constraint_t *ct,
                 size_t at, int *counter) {
    asn1p_constraint_t *el = ct->elements[at];
    const asn1p_ref_t *fref = expr->reference;
    asn1p_ref_t *cref, *sref;
    asn1p_constraint_t *crc, *ref_ct;
    asn1p_expr_t *set;
    asn1p_t *asn;
    asn1p_module_t *tmod;
    char *text, *name, *expanded;
    size_t len = el->value->value.string.size;
    int ret;

    /*
     * The set becomes a member of the module, once: it cannot name a
     * parameter of the parameterized type the constraint is written in,
     * whose actual value differs in each specialization.
     */
    for(const asn1p_expr_t *pe = expr; pe; pe = pe->parent_expr) {
        const char *buf = (const char *)el->value->value.string.buf;
        if(!pe->lhs_params) continue;
        for(size_t i = 0; i < len; i++) {
            size_t j = i;
            if(!isalpha((unsigned char)buf[i])
               || (i && (_asn1f_isident((unsigned char)buf[i - 1])
                         || buf[i - 1] == '&' || buf[i - 1] == '.')))
                continue;
            while(j < len && _asn1f_isident((unsigned char)buf[j])) j++;
            for(int k = 0; k < pe->lhs_params->params_count; k++) {
                const char *a = pe->lhs_params->params[k].argument;
                if(a && strlen(a) == j - i && strncmp(a, buf + i, j - i) == 0) {
                    FATAL("The object set expression in a table constraint "
                          "of %s at line %d names the parameter %s of the "
                          "parameterized type %s: an object set expression "
                          "that depends on a parameter is not supported "
                          "(a parameter alone, as in { %s }, is)",
                          expr->Identifier ? expr->Identifier : "?",
                          el->_lineno, a, pe->Identifier ? pe->Identifier : "?",
                          a);
                    return -1;
                }
            }
            i = j;
        }
    }
    expanded = _asn1f_expand_psets(
        arg, arg->mod, (const char *)el->value->value.string.buf, len, 0,
        el->_lineno);
    if(!expanded) return -1;
    len = strlen(expanded);
    text = malloc(len + 128);
    assert(text);
    ret = snprintf(text, len + 128,
                   "M DEFINITIONS ::=\nBEGIN\nX C ::= %.*s\nEND\n",
                   (int)len, expanded);
    free(expanded);
    asn = asn1p_parse_buffer(text, ret, arg->mod->source_file_name,
                             el->_lineno, A1P_NOFLAGS);
    free(text);
    if(!asn) {
        FATAL("Cannot parse the object set in the table constraint at "
              "line %d (X.682 10.3)", el->_lineno);
        return -1;
    }
    tmod = TQ_FIRST(&(asn->modules));
    set = tmod ? TQ_REMOVE(&(tmod->members), next) : NULL;
    if(!set || set->meta_type != AMT_VALUESET || !set->constraints) {
        FATAL("The object set in the table constraint at line %d is not "
              "an ObjectSet (X.682 10.3)", el->_lineno);
        asn1p_delete(asn);
        return -1;
    }
    set->parent_expr = NULL;
    asn1p_expr_set_source(set, arg->mod, el->_lineno);
    /* the class: the reference of the field without its last component */
    cref = asn1p_ref_clone((asn1p_ref_t *)(uintptr_t)fref);
    free(cref->components[cref->comp_count - 1].name);
    cref->comp_count--;
    asn1p_ref_free(set->reference);
    set->reference = cref;
    /* a single "{ ... }" body is a constraint set with one element */
    if(set->constraints->type == ACT_CA_SET && set->constraints->el_count == 1) {
        asn1p_constraint_t *inner = set->constraints->elements[0];
        set->constraints->elements[0] = NULL;
        set->constraints->el_count = 0;
        asn1p_constraint_free(set->constraints);
        set->constraints = inner;
    }
    free(set->Identifier);
    name = malloc(48);
    assert(name);
    snprintf(name, 48, "ObjectSet-%d-%d", el->_lineno, ++*counter);
    set->Identifier = name;
    asn1p_delete(asn);
    asn1p_module_member_add(arg->mod, set);

    sref = asn1p_ref_new(el->_lineno, arg->mod);
    asn1p_ref_add_component(sref, name, 0);
    ref_ct = asn1p_constraint_new(el->_lineno, arg->mod);
    ref_ct->type = ACT_EL_VALUE;
    ref_ct->value = asn1p_value_fromref(sref, 0);
    crc = asn1p_constraint_new(el->_lineno, arg->mod);
    crc->type = ACT_CA_CRC;
    asn1p_constraint_insert(crc, ref_ct);
    asn1p_constraint_free(el);
    ct->elements[at] = crc;
    return 0;
}

static int
_asn1f_hoist_in_constraint(arg_t *arg, asn1p_expr_t *expr,
                           asn1p_constraint_t *ct, int *counter) {
    int rvalue = 0;
    if(!ct) return 0;
    for(size_t i = 0; i < ct->el_count; i++) {
        asn1p_constraint_t *el = ct->elements[i];
        if(el->type == ACT_CT_CTDBY && el->value
           && el->value->type == ATV_UNPARSED
           && el->value->value.string.size > 14
           && strncmp((const char *)el->value->value.string.buf + 1,
                      " --OBJSET-- ", 12) == 0) {
            if(!expr->reference || expr->reference->comp_count < 2
               || expr->reference->components[expr->reference->comp_count - 1]
                          .name[0] != '&') {
                FATAL("An object set expression is written in a constraint "
                      "of %s at line %d, which is not a field of a class: a "
                      "table constraint is for a class field type (X.682 "
                      "10.3)",
                      expr->Identifier ? expr->Identifier : "?",
                      el->_lineno);
                rvalue = -1;
                continue;
            }
            if(_asn1f_hoist_one(arg, expr, ct, i, counter)) rvalue = -1;
        } else if(_asn1f_hoist_in_constraint(arg, expr, el, counter)) {
            rvalue = -1;
        }
    }
    return rvalue;
}

static int
_asn1f_hoist_walk(arg_t *arg, asn1p_expr_t *expr, int *counter) {
    asn1p_expr_t *m;
    int rvalue = 0;
    if(_asn1f_hoist_in_constraint(arg, expr, expr->constraints, counter))
        rvalue = -1;
    TQ_FOR(m, &(expr->members), next) {
        if(_asn1f_hoist_walk(arg, m, counter)) rvalue = -1;
    }
    return rvalue;
}

int
asn1f_hoist_table_object_sets(arg_t *arg) {
    asn1p_expr_t *expr;
    asn1p_expr_t *last = NULL;
    int counter = 0;
    int rvalue = 0;

    /* New sets are added at the end: walk only the members present now */
    TQ_FOR(expr, &(arg->mod->members), next) last = expr;
    TQ_FOR(expr, &(arg->mod->members), next) {
        if(_asn1f_hoist_walk(arg, expr, &counter)) rvalue = -1;
        if(expr == last) break;
    }
    return rvalue;
}
