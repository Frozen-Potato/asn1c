#include <stdio.h>
#include <stdlib.h>
#include "asn1fix_internal.h"
#include "asn1fix_cws.h"

static int _asn1f_parse_class_object_data(arg_t *, asn1p_expr_t *eclass,
		struct asn1p_ioc_row_s *row, asn1p_wsyntx_t *syntax,
		const uint8_t *buf, const uint8_t *bend,
		int optional_mode, const uint8_t **newpos, int counter);
static int _asn1f_assign_cell_value(arg_t *arg, struct asn1p_ioc_cell_s *cell, const uint8_t *buf, const uint8_t *bend, int counter);
static asn1p_wsyntx_chunk_t *asn1f_next_literal_chunk(asn1p_wsyntx_t *syntax, asn1p_wsyntx_chunk_t *chunk, const uint8_t *buf);
static int _asn1f_cell_type_constraints(arg_t *arg, asn1p_expr_t *expr);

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

	if(!eclass->with_syntax) {
		DEBUG("Can't process classes without %s just yet",
			"WITH SYNTAX");
		return 0;
	}

	row = asn1p_ioc_row_new(eclass);
	assert(row);

	ret = _asn1f_parse_class_object_data(arg, eclass, row,
		eclass->with_syntax,
		expr->value->value.string.buf + 1,
		expr->value->value.string.buf
			+ expr->value->value.string.size - 1,
		0, 0, 0);

	asn1p_ioc_row_delete(row);

	return ret;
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

    ret = _asn1f_parse_class_object_data(arg, eclass, row, eclass->with_syntax,
                                         buf, buf + size, 0, 0, key->sequence);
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
    ret = _asn1f_parse_class_object_data(arg, eclass, row, eclass->with_syntax,
                                         buf, buf + size, 0, 0, key->sequence);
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
       || eclass->expr_type != A1TC_CLASSDEF || !eclass->with_syntax)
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

/* The table of an object or object set that an element refers to. */
static const asn1p_ioc_table_t *
_objset_operand_table(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                      const asn1p_constraint_t *ct) {
    asn1p_expr_t *r = _objset_lookup(arg, set, ct);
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
              r->Identifier, ct->_lineno, set->Identifier,
              eclass->Identifier);
        return NULL;
    }
    return r->ioc_table;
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
            ret = _asn1f_parse_class_object_data(
                arg, eclass, row, eclass->with_syntax,
                ct->value->value.string.buf + 1,
                ct->value->value.string.buf + ct->value->value.string.size - 1,
                0, 0, eclass->_type_unique_index);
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
        opt = _objset_operand_table(arg, set, eclass, ct);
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
                if(!ca->field->unique || !ca->value || !cb->value) continue;
                if(!_asn1f_unique_same(arg, ca->value, cb->value)) continue;
                FATAL("Information object set %s at line %d has two "
                      "different objects with the value %s in the "
                      "identifier field %s: a value of an identifier field "
                      "shall be unambiguous within an information object "
                      "set (X.681 9.7)",
                      set->Identifier, set->_lineno,
                      asn1f_printable_value(ca->value->value),
                      ca->field->Identifier);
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

	if(!eclass->with_syntax) {
		DEBUG("Can't process classes without %s just yet",
			"WITH SYNTAX");
		return 0;
	}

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
		type_expr = TQ_FIRST(&(cell->field->members));
		ret = snprintf(pp, psize,
				"M DEFINITIONS ::=\nBEGIN\n"
				"v %s ::= %s\n"
				"END\n",
				type_expr->reference ? 
					type_expr->reference->components[0].name : 
					_asn1p_expr_type2string(type_expr->expr_type),
				mivr
			);
	} else {
		WARNING("asn1c only be able to parse TypeFieldSpec and FixedTypeValueFieldSpec. Failed when parsing %s at line %d\n", mivr, arg->expr->_lineno);
		free(mivr);
		free(pp);
		return -1;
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
