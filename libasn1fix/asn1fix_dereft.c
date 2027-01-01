#include "asn1fix_internal.h"

/* Read the TM_CLASS_ALIAS mark set below. Do not repeat the type lookup
 * here: in a generator it can fork another parameterized instance. */
int
asn1f_is_class_assignment(const asn1p_expr_t *expr) {
    return expr->meta_type == AMT_OBJECTCLASS
        || (expr->_mark & TM_CLASS_ALIAS) != 0;
}

/* Check the Type syntax without rewriting the opaque contents operand. */
static int
check_contents_references(arg_t *arg, const asn1p_constraint_t *ct) {
	int result = 0;

	if(!ct) return 0;
	if(ct->type == ACT_CT_CTNG && ct->value && ct->value->type == ATV_TYPE) {
		asn1p_expr_t *type = ct->value->value.v_type;
		asn1p_expr_t *parent = type->parent_expr;
		asn1f_opaque_instance_t *instances = NULL;
		arg_t local = *arg;

		local.expr = type;
		if(!local.opaque_instances) local.opaque_instances = &instances;
		type->parent_expr = arg->expr;
		RET2RVAL(asn1f_recurse_expr(&local, asn1f_fix_dereference_types),
		         result);
		type->parent_expr = parent;
		while(instances) {
			asn1f_opaque_instance_t *entry = instances;
			instances = entry->next;
			asn1p_expr_free(entry->actuals);
			asn1p_expr_free(entry->instance);
			free(entry);
		}
	}
	for(unsigned int i = 0; i < ct->el_count; i++) {
		RET2RVAL(check_contents_references(arg, ct->elements[i]), result);
	}
	return result;
}

/*
 * "C.&Type" where C is a parameter whose governor is a class, and so an
 * object set, not a class.
 */
static int
is_field_of_object_set(const asn1p_expr_t *expr) {
	const asn1p_ref_t *ref = expr->reference;
	const asn1p_expr_t *top = expr;
	int i;

	if(ref->comp_count != 2 || ref->components[1].name[0] != '&'
	   /* the last field name of "&o.&X" */
	   || !isupper((unsigned char)strrchr(ref->components[1].name, '&')[1])
	   || !isupper((unsigned char)ref->components[0].name[0]))
		return 0;
	while(top->parent_expr) top = top->parent_expr;
	for(i = 0; top->lhs_params && i < top->lhs_params->params_count; i++) {
		const struct asn1p_param_s *p = &top->lhs_params->params[i];
		if(p->governor
		   && !strcmp(p->argument, ref->components[0].name))
			return 1;
	}
	return 0;
}

int
asn1f_fix_dereference_types(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *type_expr;
	int r_value = check_contents_references(arg, expr->constraints);

	/* A type actual inside an opaque operand must resolve even if unused. */
	if(arg->opaque_instances && expr->rhs_pspecs
	   && !(expr->rhs_pspecs->_mark & TM_PSPECS_INHERITED)) {
		asn1p_expr_t *actual;
		asn1p_expr_t *parent = expr->rhs_pspecs->parent_expr;
		expr->rhs_pspecs->parent_expr = expr;
		TQ_FOR(actual, &expr->rhs_pspecs->members, next) {
			arg->expr = actual;
			RET2RVAL(asn1f_recurse_expr(arg, asn1f_fix_dereference_types),
			         r_value);
		}
		arg->expr = expr;
		expr->rhs_pspecs->parent_expr = parent;
	}

	if(expr->expr_type != A1TC_REFERENCE
	|| expr->meta_type != AMT_TYPEREF) {
		if(expr->expr_type == ASN_BASIC_BIT_STRING && TQ_FIRST(&expr->members))
			RET2RVAL(asn1constraint_check_named_bit_contents(arg, expr->constraints), r_value);
		return r_value;
	}

	DEBUG("(\"%s\":%x ::= \"%s\") for line %d",
		expr->Identifier, expr->expr_type,
		asn1f_printable_value(expr->value),
		expr->_lineno);

	assert(TQ_FIRST(&(expr->members)) == 0);
	assert(expr->reference);

	/*
	 * Follow the reference.
	 */
	type_expr = asn1f_check_type(arg, expr);
	if(type_expr == NULL) {
		const char *type_name;
		asn1p_expr_t *idexpr;

		if(errno == EEXIST) {
			/* Ignore missing type
			 * if known to be defined externally:
			 * -fknown-extern-type=<name>
			 */
			return r_value;
		}

		if(expr->_mark & TM_BROKEN) return -1;
		if(expr->rhs_pspecs && (expr->rhs_pspecs->_mark & TM_BROKEN))
			return -1;
		type_name = asn1f_printable_reference(expr->reference);
		/* Avoid NULL in case of unnamed T ::= SEQUENCE OF ... */
		for(idexpr = expr; !idexpr->Identifier && idexpr->parent_expr;
			idexpr = idexpr->parent_expr);
		if(is_field_of_object_set(expr))
			FATAL("\"%s\" referenced by \"%s\" at line %d is not "
				"permitted: %s is a dummy reference with a "
				"class as its governor (X.683 8.3 c), and a "
				"type field of an object set is not a type "
				"(X.681 15.11, Table 1)", type_name,
				idexpr->Identifier, expr->_lineno,
				expr->reference->components[0].name);
		else
			FATAL("Unknown type \"%s\" referenced by \"%s\" at line %d",
				type_name, idexpr->Identifier, expr->_lineno);
		return -1;
	}

	if(type_expr->expr_type == A1TC_CLASSDEF)
		expr->_mark |= TM_CLASS_ALIAS;

	if(type_expr->expr_type == ASN_BASIC_BIT_STRING && TQ_FIRST(&type_expr->members))
		RET2RVAL(asn1constraint_check_named_bit_contents(arg, expr->constraints), r_value);
	return r_value;
}

