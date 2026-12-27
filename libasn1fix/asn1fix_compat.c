#include "asn1fix_internal.h"

static int asn1f_check_same_children(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b);
static int asn1f_check_field_list(arg_t *arg, const asn1p_expr_t *a);

/* The answers of the fixer to asn1f_same_type() */
static asn1p_expr_t *
compat_terminal(void *key, asn1p_expr_t *te) {
	arg_t *arg = key;
	return WITH_MODULE_NAMESPACE(te->module, ns,
		asn1f_find_terminal_type_ex(arg->asn, ns, te));
}

static const char *
compat_element_name(const asn1p_expr_t *el) {
	return el->Identifier;
}

/* Whether a and b are identical type definitions (X.680 C.3) */
int
asn1f_identical_types(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b) {
	asn1f_type_view_t view = { compat_terminal, compat_element_name, arg };
	return asn1f_same_type(&view, a, b) == 1;
}

/*
 * Check that the expressions given are compatible in their type.
 * ORDER DOES MATTER! (See .h).
 */
int
asn1f_check_type_compatibility(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b) {
	asn1p_expr_type_e atype, btype;

	atype = a->expr_type;
	btype = b->expr_type;

	DEBUG("(%s:%x@%d, %s:%x@%d)",
		a->Identifier, atype, a->_lineno,
		b->Identifier, btype, b->_lineno);

	/*
	 * Expected terminal type!
	 */
	assert(atype != A1TC_REFERENCE);
	assert(btype != A1TC_REFERENCE);

	if(a == b)
		return 0;	/* Fairly obviously */

	if(atype != btype) {
		/*
		 * Limited cross-compatibility of integer types.
		 */
		if((atype == A1TC_UNIVERVAL && btype == ASN_BASIC_INTEGER)
		|| (atype == A1TC_UNIVERVAL && btype == ASN_BASIC_ENUMERATED)
		)
			return 0;

		/* Limited cross-compatibility of string types */
		if((atype & ASN_STRING_MASK)
		&& (btype & ASN_STRING_MASK)) {
			/* X.680, B.5 */
			int akm = (atype & ASN_STRING_KM_MASK)
				|| atype == ASN_STRING_UTF8String;
			int bkm = (btype & ASN_STRING_KM_MASK)
				|| btype == ASN_STRING_UTF8String;
			return (akm == bkm) ? 0 : -1;
		}

		DEBUG("\t%s and %s are not compatible",
			a->Identifier, b->Identifier);
		return -1;	/* Fairly obviously */
	}

	switch(atype) {
	case ASN_BASIC_INTEGER:
		/* All integers are compatible, X.680, B.4.5 */
		return 0;
	case ASN_BASIC_ENUMERATED:
		/*
		 * Enumerations are not compatible
		 * unless their definitions are the same.
		 */
		if(asn1f_check_same_children(arg, a, b)) {
			DEBUG("\tEnumerations are different %s and %s",
				a->Identifier, b->Identifier);
			return -1;
		}
		return 0;
	case ASN_BASIC_BOOLEAN:
	case ASN_BASIC_NULL:
	case ASN_BASIC_REAL:
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
	case ASN_BASIC_RELATIVE_OID:
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
	case ASN_BASIC_TIME:
	case ASN_BASIC_DATE:
	case ASN_BASIC_TIME_OF_DAY:
	case ASN_BASIC_DATE_TIME:
	case ASN_BASIC_DURATION:
		/*
		 * A value reference of the same built-in type, whatever the
		 * subtype constraints of either (X.680 14.9, B.4, B.5). The
		 * value is copied from the referenced one.
		 */
		return 0;
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
	case ASN_CONSTR_CHOICE: {
		/*
		 * Identical type definitions (X.680 C.4.1, C.6.1).
		 */
		asn1f_type_view_t view = { compat_terminal,
			compat_element_name, arg };
		/*
		 * A type with no member at all may be what is left of a
		 * COMPONENTS OF that was refused: not taken either.
		 */
		if(TQ_FIRST(&(a->members)) && TQ_FIRST(&(b->members))
		&& asn1f_same_type(&view, a, b) == 1)
			return 0;
		DEBUG("\t%s and %s are not identical",
			a->Identifier, b->Identifier);
		return -1;
	}
	default:
		if((atype & ASN_STRING_MASK)
		&& (btype & ASN_STRING_MASK)) {
			/* String type is compatible with the same type */
			return 0;
		}
		/* Compatibility is not defined yet */
		DEBUG("\tCompatibility rule is not defined for %s and %s",
			a->Identifier, b->Identifier);
		return -1;
	}

	return 0;
}

/*
 * Check that the children are exactly same.
 */
static int
asn1f_check_same_children(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b) {
	asn1p_expr_t *achild;
	asn1p_expr_t *bchild;

	achild = TQ_FIRST(&(a->members));
	bchild = TQ_FIRST(&(b->members));

	/*
	 * A value taken from an object, "o.&e", of a field whose type is
	 * written in place: it has the type ENUMERATED and no list of its
	 * own, so the governor's list is compared with that of the field.
	 */
	if(!achild || !bchild) {
		if(!achild && !bchild) return 0;
		if(!achild) return b->meta_type == AMT_VALUE ? 0 : -1;
		if(b->meta_type != AMT_VALUE) return -1;
		return asn1f_check_field_list(arg, a);
	}

	while(1) {
		if(achild->expr_type != bchild->expr_type)
			return -1;

		if(achild->Identifier && bchild->Identifier) {
			if(strcmp(achild->Identifier, bchild->Identifier))
				return -1;
		} else if(!(!achild->Identifier && !bchild->Identifier)) {
			return -1;
		}

		if(achild->value && bchild->value) {
			if(achild->value->type != bchild->value->type)
				return -1;
			switch(achild->value->type) {
			case ATV_INTEGER:
				if(achild->value->value.v_integer
				!= bchild->value->value.v_integer)
					return -1;
				break;
			case ATV_REFERENCED:
			default:
				DEBUG("Value %s at lines %d and "
					"%d cannot be used in "
					"semantical equality check",
					asn1f_printable_value(achild->value),
					achild->value->value.reference->_lineno,
					bchild->value->value.reference->_lineno
				);
				return -1;
			}
		} else if(!(!achild->value && !bchild->value)) {
			/* One of values is defined, and another is not */
			return -1;
		}

		achild = TQ_NEXT(achild, next);
		bchild = TQ_NEXT(bchild, next);

		if(achild && bchild)
			continue;
		else if(!achild && !bchild)
			break;
		else
			return -1;
	}

	DEBUG("\t%s:%x@%d and %s:%x@%d are semantically equivalent",
		a->Identifier, a->expr_type, a->_lineno,
		b->Identifier, b->expr_type, b->_lineno);

	return 0;
}

/*
 * asn1f_same_type(): the one comparison of two type definitions, used above
 * and by the compiler for a value inside braces.
 */
#define	SAME_TYPE_DEPTH	32

typedef struct { const asn1p_expr_t *a, *b; } same_pair_t;

/*
 * The number of an enumeration item of e, which the fixer may not have
 * assigned yet: those of X.680 20.3 in the root and 20.6 after it.  Returns
 * 0 when it cannot be told (a named number not yet replaced by its value).
 */
static int
enum_number(const asn1p_expr_t *e, const asn1p_expr_t *item,
		asn1c_integer_t *num) {
	const asn1p_expr_t *m, *o;
	asn1c_integer_t next = 0, last = -1;
	int ext = 0;

	if(item->value) {
		if(item->value->type != ATV_INTEGER) return 0;
		*num = item->value->value.v_integer;
		return 1;
	}
	TQ_FOR(m, &(e->members), next) {
		asn1c_integer_t v;
		if(m->expr_type == A1TC_EXTENSIBLE) { ext = 1; continue; }
		if(m->expr_type != A1TC_UNIVERVAL) continue;
		if(m->value) {
			if(m->value->type != ATV_INTEGER) return 0;
			v = m->value->value.v_integer;
		} else {
			/* the next number no item of the root is named with */
			v = ext ? (last < 0 ? 0 : last + 1) : next;
			for(o = TQ_FIRST(&(e->members));
					o && o->expr_type != A1TC_EXTENSIBLE;) {
				if(o->value && o->value->type == ATV_INTEGER
				   && o->value->value.v_integer == v) {
					v++;
					o = TQ_FIRST(&(e->members));
				} else {
					o = TQ_NEXT(o, next);
				}
			}
			if(!ext) next = v + 1;
		}
		if(ext) last = v;
		if(m == item) { *num = v; return 1; }
	}
	return 0;
}

/* The named numbers, named bits or enumerations of a and b are the same */
static int
same_names(const asn1p_expr_t *a, const asn1p_expr_t *b) {
	const asn1p_expr_t *m, *o;
	const int enums = a->expr_type == ASN_BASIC_ENUMERATED;
	int na = 0, nb = 0;
	TQ_FOR(o, &(b->members), next)
		if(o->expr_type == A1TC_UNIVERVAL) nb++;
	TQ_FOR(m, &(a->members), next) {
		if(m->expr_type != A1TC_UNIVERVAL) continue;
		na++;
		TQ_FOR(o, &(b->members), next) {
			asn1c_integer_t x, y;
			if(o->expr_type != A1TC_UNIVERVAL || !m->Identifier
			   || !o->Identifier || strcmp(m->Identifier, o->Identifier))
				continue;
			if(enums && enum_number(a, m, &x) && enum_number(b, o, &y)
					? x == y
					: m->value && o->value
					  && !asn1p_value_compare(m->value, o->value))
				break;
		}
		if(!o) return 0;
	}
	return na == nb;
}

/*
 * "a" is "v ENUMERATED {...} ::= obj.&field": whether its list is that of
 * the type of the class field. 0 also where that cannot be told here (the
 * value is still looked up in the list of "a" where it is read).
 */
static int
asn1f_check_field_list(arg_t *arg, const asn1p_expr_t *a) {
	const asn1p_ref_t *ref;
	asn1p_ref_t object;
	asn1p_expr_t *obj, *cls, *field, *type;

	if(!a->value || a->value->type != ATV_REFERENCED) return 0;
	ref = a->value->value.reference;
	if(ref->comp_count < 2
	   || ref->components[ref->comp_count - 1].name[0] != '&')
		return 0;
	object = *ref;
	object.comp_count--;
	if(object.components[object.comp_count - 1].name[0] == '&') return 0;
	obj = asn1f_lookup_symbol(arg, NULL, &object);
	if(!obj) return 0;
	cls = WITH_MODULE(obj->module, asn1f_find_terminal_type(arg, obj));
	if(!cls || cls->expr_type != A1TC_CLASSDEF) return 0;
	TQ_FOR(field, &(cls->members), next)
		if(!strcmp(field->Identifier,
			ref->components[ref->comp_count - 1].name))
			break;
	if(!field || !(type = TQ_FIRST(&(field->members)))
	   || type->expr_type != ASN_BASIC_ENUMERATED
	   || !TQ_FIRST(&(type->members)))
		return 0;
	return same_names(a, type) ? 0 : -1;
}

/*
 * The members of a SEQUENCE, SET or CHOICE without the "..." markers, those of
 * a [[ ]] group in the place of the group. NULL when memory is out.
 */
static asn1p_expr_t **
same_members(const asn1p_expr_t *type, int *n) {
	asn1p_expr_t **a = NULL, **t;
	asn1p_expr_t *m, *gm;
	int cnt = 0, cap = 0;
	TQ_FOR(m, &(type->members), next) {
		int group = asn1f_is_ext_group(m);
		for(gm = group ? TQ_FIRST(&(m->members)) : m; gm;
		    gm = group ? TQ_NEXT(gm, next) : NULL) {
			if(gm->expr_type == A1TC_EXTENSIBLE) continue;
			if(cnt == cap) {
				cap = cap ? cap * 2 : 16;
				t = realloc(a, cap * sizeof(*a));
				if(!t) { free(a); return NULL; }
				a = t;
			}
			a[cnt++] = gm;
		}
	}
	*n = cnt;
	if(!a) a = malloc(sizeof(*a));
	return a;
}

static int
same_type(const asn1f_type_view_t *view, asn1p_expr_t *a, asn1p_expr_t *b,
		same_pair_t *seen, int n) {
	asn1p_expr_t *ta = view->terminal(view->key, a);
	asn1p_expr_t *tb = view->terminal(view->key, b);
	asn1p_expr_t **ma, **mb, *el;
	asn1p_expr_type_e t;
	int i, k, na = 0, nb = 0, r, res = 1;

	if(!ta || !tb) return -1;
	if(ta == tb) return 1;
	t = ta->expr_type;
	/* an open type, a class field or the like: not a built-in type */
	if(t == ASN_TYPE_ANY || tb->expr_type == ASN_TYPE_ANY
	   || !((t & (ASN_BASIC_MASK | ASN_STRING_MASK)) || (t & ASN_CONSTR_MASK))
	   || !((tb->expr_type & (ASN_BASIC_MASK | ASN_STRING_MASK))
		|| (tb->expr_type & ASN_CONSTR_MASK)))
		return -1;
	if(t != tb->expr_type) return 0;
	if(t == ASN_BASIC_INTEGER || t == ASN_BASIC_BIT_STRING
	   || t == ASN_BASIC_ENUMERATED)
		/* inside another type the names are part of its definition; on
		 * their own integers and bit strings map anyway (C.4.5, C.4.6) */
		return same_names(ta, tb)
			|| (n == 0 && t != ASN_BASIC_ENUMERATED);
	if(t != ASN_CONSTR_SEQUENCE && t != ASN_CONSTR_SET
	   && t != ASN_CONSTR_SEQUENCE_OF && t != ASN_CONSTR_SET_OF
	   && t != ASN_CONSTR_CHOICE)
		return 1;
	for(i = 0; i < n; i++)
		if(seen[i].a == ta && seen[i].b == tb) return 1;
	if(n >= SAME_TYPE_DEPTH) return -1;
	seen[n].a = ta;
	seen[n].b = tb;
	if(t == ASN_CONSTR_SEQUENCE_OF || t == ASN_CONSTR_SET_OF) {
		asn1p_expr_t *ea = TQ_FIRST(&(ta->members));
		asn1p_expr_t *eb = TQ_FIRST(&(tb->members));
		const char *ia, *ib;
		if(!ea || !eb) return -1;
		ia = view->element_name(ea);
		ib = view->element_name(eb);
		if(!ia != !ib || (ia && strcmp(ia, ib))) return 0;
		return same_type(view, ea, eb, seen, n + 1);
	}
	ma = same_members(ta, &na);
	mb = same_members(tb, &nb);
	if(!ma || !mb) { free(ma); free(mb); return -1; }
	if(na != nb) res = 0;
	for(i = 0; i < na && res; i++) {
		asn1p_expr_t *m = ma[i];
		int oa, ob;
		if(!m->Identifier) { res = -1; break; }
		el = NULL;
		/* SEQUENCE components in order, SET and CHOICE by name */
		if(t == ASN_CONSTR_SEQUENCE)
			el = mb[i];
		else for(k = 0; k < nb; k++)
			if(mb[k]->Identifier && !strcmp(mb[k]->Identifier, m->Identifier))
				el = mb[k];
		if(!el || !el->Identifier || strcmp(el->Identifier, m->Identifier)) {
			res = 0;
			break;
		}
		if(!m->marker.default_value != !el->marker.default_value) {
			res = 0;
			break;
		}
		oa = (m->marker.flags & EM_OPTIONAL) == EM_OPTIONAL;
		ob = (el->marker.flags & EM_OPTIONAL) == EM_OPTIONAL;
		if(!m->marker.default_value) {
			if(oa != ob) { res = 0; break; }
		} else if(asn1p_value_compare(m->marker.default_value,
				el->marker.default_value)) {
			res = -1;	/* two notations may be one value */
			break;
		}
		r = same_type(view, m, el, seen, n + 1);
		if(r != 1) res = r;
	}
	free(ma);
	free(mb);
	return res;
}

int
asn1f_same_type(const asn1f_type_view_t *view, asn1p_expr_t *a,
		asn1p_expr_t *b) {
	same_pair_t seen[SAME_TYPE_DEPTH];
	return same_type(view, a, b, seen, 0);
}
