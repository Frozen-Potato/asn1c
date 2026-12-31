#include "asn1fix_internal.h"
#include <asn1_namespace.h>

#define	ADD_TAG(skip, newtag)	do {					\
	void *__p;							\
	if(skip && !(flags & AFT_FULL_COLLECT)) {			\
		if(newtag.tag_mode != TM_IMPLICIT)			\
			skip--;						\
		break;							\
	} else {							\
		if(newtag.tag_mode == TM_IMPLICIT)			\
			skip++;						\
	}								\
	__p = realloc((*tags),						\
		sizeof(struct asn1p_type_tag_s) * (count + 1));		\
	if(!__p) return -1;						\
	*tags = __p;							\
	(*tags)[count++] = newtag;					\
	if((flags & AFT_FETCH_OUTMOST)) return count;			\
} while(0)

/* X.691, #22.2 */
static int asn1f_fetch_minimal_choice_root_tag(arg_t *arg, struct asn1p_type_tag_s *tag, enum asn1f_aft_flags_e flags);

static int
asn1f_fetch_tags_impl(arg_t *arg, struct asn1p_type_tag_s **tags, int count, int skip, enum asn1f_aft_flags_e flags) {
	asn1p_expr_t *expr = arg->expr;

	DEBUG("Fetching tag from %s: meta %d, type %s", expr->Identifier,
		expr->meta_type, expr->expr_type);

	/* If this type is tagged, add this tag first */
	if(expr->tag.tag_class != TC_NOCLASS) {
		int n;
		for(n = 0; n <= expr->tag.inner_count; n++) {
			struct asn1p_type_tag_s t
				= asn1p_tag_nth(&expr->tag, n);
			ADD_TAG(skip, t);
		}
	}

	/* REMOVE ME */
	if(expr->expr_type == A1TC_EXTENSIBLE) {
		struct asn1p_type_tag_s tt;
		memset(&tt, 0, sizeof(tt));
		tt.tag_class = -1;
		ADD_TAG(skip, tt);
		return count;
	}

	if(expr->meta_type == AMT_TYPE) {
		struct asn1p_type_tag_s tt;
		memset(&tt, 0, sizeof(tt));
		tt.tag_class = TC_UNIVERSAL;
		tt.tag_value = (expr->expr_type == A1TC_INSTANCE
				|| (expr->_mark & TM_INSTANCE_OF))
			? 8 /* X.681 C.4 */
			: expr_type2uclass_value[expr->expr_type];
		if(tt.tag_value == 0) {
			if(expr->expr_type == ASN_TYPE_ANY
				&& (flags & AFT_IMAGINARY_ANY))
				tt.tag_value = -1;
			else if(expr->expr_type != ASN_CONSTR_CHOICE)
				return -1;
			else if(count) return count;
			else if((flags & AFT_CANON_CHOICE) == 0)
				return -1;
			else if(asn1f_fetch_minimal_choice_root_tag(arg,
					&tt, flags))
				return -1;
		}
		ADD_TAG(skip, tt);
		return count;
	}

	if(expr->meta_type == AMT_TYPEREF) {
		asn1p_expr_t *nexpr;
		DEBUG("Following the reference %s", expr->Identifier);
		nexpr = asn1f_lookup_symbol(arg, expr->rhs_pspecs, expr->reference);
		if(nexpr == NULL) {
			if(errno != EEXIST)	/* -fknown-extern-type */
				return -1;
			if(!count)
				return 0;	/* OK */
			if((*tags)[count-1].tag_mode == TM_IMPLICIT) {
				WARNING("Tagging mode for %s "
					"is IMPLICIT, assuming %s "
					"has exactly one tag",
					expr->Identifier,
					asn1f_printable_reference(expr->reference)
				);
				return count;
			}
			FATAL("Tagging mode %s -> %s "
				"dangerously incompatible",
				expr->Identifier,
				asn1f_printable_reference(expr->reference)
			);
			return -1;
		} else {
			arg->expr = nexpr;
		}
		if(expr->_mark & TM_RECURSION)
			return -1;
		expr->_mark |= TM_RECURSION;
		count = asn1f_fetch_tags_impl(arg, tags, count, skip, flags);
		expr->_mark &= ~TM_RECURSION;
		return count;
	}

	DEBUG("No tags discovered for type %d", expr->expr_type);

	return -1;
}

static int
asn1f_fetch_minimal_choice_root_tag(arg_t *arg, struct asn1p_type_tag_s *tag, enum asn1f_aft_flags_e flags) {
	struct asn1p_type_tag_s min_tag;
	asn1p_expr_t *v;

	memset(&min_tag, 0, sizeof(min_tag));
	min_tag.tag_class = TC_PRIVATE + 1;

	TQ_FOR(v, &(arg->expr->members), next) {
		arg_t tmparg = *arg;
		struct asn1p_type_tag_s *tags = 0;
		int count;

		if(v->expr_type == A1TC_EXTENSIBLE)
			break;	/* Search only within extension root */

		tmparg.expr = v;
		count  = asn1f_fetch_tags_impl(&tmparg, &tags, 0, 0, flags);
		if(count <= 0) continue;

		if(tags[0].tag_class < min_tag.tag_class)
			min_tag = tags[0];
		else if(tags[0].tag_class == min_tag.tag_class
			&& tags[0].tag_value < min_tag.tag_value)
				min_tag = tags[0];
		free(tags);
	}

	if(min_tag.tag_class == TC_PRIVATE + 1)
		return -1;
	else
		*tag = min_tag;
	return 0;
}

int
asn1f_fetch_outmost_tag(asn1p_t *asn, asn1_namespace_t *ns, asn1p_module_t *mod, asn1p_expr_t *expr, struct asn1p_type_tag_s *tag, enum asn1f_aft_flags_e flags) {
	struct asn1p_type_tag_s *tags;
	int count;

	flags |= AFT_FETCH_OUTMOST;

	count = asn1f_fetch_tags(asn, ns, mod, expr, &tags, flags);
	if(count <= 0) return count;

	*tag = tags[0];
	free(tags);

	return 0;
}

int
asn1f_fetch_tags(asn1p_t *asn, asn1_namespace_t *ns, asn1p_module_t *mod, asn1p_expr_t *expr, struct asn1p_type_tag_s **tags_r, enum asn1f_aft_flags_e flags) {
	arg_t arg;
	struct asn1p_type_tag_s *tags = 0;
	int count;

	memset(&arg, 0, sizeof(arg));
	arg.asn = asn;
	arg.ns = ns;
	arg.mod = mod;
	arg.expr = expr;

	count = asn1f_fetch_tags_impl(&arg, &tags, 0, 0, flags);
	if (count <= 0) {
		free(tags);
		tags = 0;
	}
	*tags_r = tags;
	return count;
}

static int
walk_constraint_tags(const asn1p_constraint_t *ct, asn1f_tag_ref_f *cb,
		     void *key) {
	const asn1p_value_t *v[4];
	unsigned int i;
	int ret = 0;

	if(!ct) return 0;
	v[0] = ct->containedSubtype;
	v[1] = ct->value;
	v[2] = ct->range_start;
	v[3] = ct->range_stop;
	for(i = 0; i < 4; i++)
		if(v[i] && v[i]->type == ATV_TYPE)
			ret |= asn1f_walk_tag_refs(v[i]->value.v_type, cb, key);
	for(i = 0; i < ct->el_count; i++)
		ret |= walk_constraint_tags(ct->elements[i], cb, key);
	return ret;
}

int
asn1f_walk_tag_refs(asn1p_expr_t *expr, asn1f_tag_ref_f *cb, void *key) {
	asn1p_expr_t *m;
	int ret = 0;
	int n;

	if(!expr) return 0;
	if(expr->tag.number_ref)
		ret |= cb(expr, &expr->tag.number_ref, &expr->tag.tag_value,
			  key);
	for(n = 0; n < expr->tag.inner_count; n++)
		if(expr->tag.inner[n].number_ref)
			ret |= cb(expr, &expr->tag.inner[n].number_ref,
				  &expr->tag.inner[n].tag_value, key);
	TQ_FOR(m, &(expr->members), next)
		ret |= asn1f_walk_tag_refs(m, cb, key);
	if(expr->rhs_pspecs)
		ret |= asn1f_walk_tag_refs(expr->rhs_pspecs, cb, key);
	ret |= walk_constraint_tags(expr->constraints, cb, key);
	if(expr->value && expr->value->type == ATV_TYPE)
		ret |= asn1f_walk_tag_refs(expr->value->value.v_type, cb, key);
	/* "&Type DEFAULT [n] INTEGER" */
	if(expr->marker.default_value
	   && expr->marker.default_value->type == ATV_TYPE)
		ret |= asn1f_walk_tag_refs(
			expr->marker.default_value->value.v_type, cb, key);
	return ret;
}

/* The named number "name" of the type of the value "v" (X.680 19.12) */
static asn1p_expr_t *
named_number(arg_t *arg, asn1p_expr_t *v, const char *name) {
	asn1p_expr_t *t = v;
	int hops;

	for(hops = 0; t && hops < 32; hops++) {
		asn1p_expr_t *m;
		TQ_FOR(m, &(t->members), next)
			if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
			   && !strcmp(m->Identifier, name) && m->value)
				return m;
		if(t->expr_type != A1TC_REFERENCE || !t->reference) break;
		t = WITH_MODULE(t->module,
				asn1f_lookup_symbol(arg, NULL, t->reference));
	}
	return NULL;
}

/*
 * The number which the DefinedValue of a ClassNumber stands for: a value of
 * an integer type which is not negative (X.680 31.2.3).  NULL, or why not.
 */
static const char *
tag_number(arg_t *arg, asn1p_module_t *mod, const asn1p_value_t *v,
	   asn1c_integer_t *num) {
	int hops;

	for(hops = 0; hops < 1000; hops++) {
		asn1p_expr_t *expr, *type, *item;
		asn1p_module_t *m;
		asn1p_ref_t *ref;

		if(v->type == ATV_INTEGER) {
			if(v->value.v_integer < 0) return "is negative";
			*num = v->value.v_integer;
			return NULL;
		}
		if(v->type != ATV_REFERENCED) return "is not of type INTEGER";
		ref = v->value.reference;
		m = ref->module ? ref->module : mod;
		/* (a parameterized value is instantiated by the lookup) */
		expr = WITH_MODULE(m, asn1f_lookup_symbol(arg, v->pspecs, ref));
		if(!expr) return "is not defined";
		if(expr->meta_type != AMT_VALUE
		   || expr->expr_type == A1TC_UNIVERVAL || !expr->value)
			return "is not a value";
		if(expr->lhs_params && !v->pspecs) return "needs actual parameters";
		type = WITH_MODULE(expr->module,
				   asn1f_find_terminal_type(arg, expr));
		if(!type || type->expr_type != ASN_BASIC_INTEGER)
			return "is not of type INTEGER";
		v = expr->value;
		mod = expr->module;
		if(v->type == ATV_REFERENCED && !v->pspecs
		   && v->value.reference->comp_count == 1
		   && (item = named_number(
			       arg, expr, v->value.reference->components[0].name))) {
			v = item->value;
			mod = item->module ? item->module : mod;
		}
	}
	return "is defined in terms of itself";
}

struct resolve_key {
	arg_t *arg;
	const asn1p_paramlist_t *params;
};

static int
resolve_tag_ref(asn1p_expr_t *expr, struct asn1p_value_s **number_ref,
		asn1c_integer_t *tag_value, void *keyp) {
	struct resolve_key *key = keyp;
	arg_t *arg = key->arg;
	const asn1p_value_t *v = *number_ref;
	asn1p_module_t *mod = expr->module ? expr->module : arg->mod;
	const char *why;
	int i;

	/* a dummy reference hides the value of the name (X.683 8.4) */
	if(key->params && v->type == ATV_REFERENCED
	   && v->value.reference->comp_count == 1)
		for(i = 0; i < key->params->params_count; i++)
			if(!strcmp(key->params->params[i].argument,
				   v->value.reference->components[0].name))
				return 0;

	why = tag_number(arg, mod, v, tag_value);
	*number_ref = NULL;
	if(!why) return 0;
	FATAL("The tag number \"%s\" at line %d in module %s %s "
	      "(X.680 31.2.3)",
	      v->type == ATV_INTEGER
		      ? asn1p_itoa(v->value.v_integer)
		      : asn1f_printable_value((asn1p_value_t *)(uintptr_t)v),
	      expr->_lineno, mod->ModuleName, why);
	*tag_value = 0;
	return -1;
}

int
asn1f_resolve_actual_tag_number(asn1p_expr_t *expr,
				struct asn1p_value_s **number_ref,
				asn1c_integer_t *tag_value, void *arg) {
	struct resolve_key key = {arg, NULL};
	return resolve_tag_ref(expr, number_ref, tag_value, &key);
}

/* The module of the text which was parsed is gone: it stands for expr's */
static int
rehome_tag_ref(asn1p_expr_t *expr, struct asn1p_value_s **number_ref,
	       asn1c_integer_t *tag_value, void *key) {
	(void)tag_value;
	(void)key;
	if((*number_ref)->type == ATV_REFERENCED)
		(*number_ref)->value.reference->module = expr->module;
	return 0;
}

int
asn1f_resolve_parsed_tag_numbers(arg_t *arg, asn1p_expr_t *expr) {
	asn1f_walk_tag_refs(expr, rehome_tag_ref, NULL);
	return asn1f_resolve_tag_numbers(arg, expr);
}

int
asn1f_resolve_tag_numbers(arg_t *arg, asn1p_expr_t *expr) {
	struct resolve_key key;

	key.arg = arg;
	key.params = expr->lhs_params;
	return asn1f_walk_tag_refs(expr, resolve_tag_ref, &key) ? -1 : 0;
}
