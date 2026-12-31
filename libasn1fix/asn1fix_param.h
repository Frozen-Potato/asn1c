#ifndef	ASN1FIX_PARAMETERIZATION_H
#define	ASN1FIX_PARAMETERIZATION_H

/*
 * cb() for each tag of expr, and of what is written in it, whose number is a
 * DefinedValue: not 0 if one of the calls returned so.
 */
typedef int (asn1f_tag_ref_f)(asn1p_expr_t *expr,
		struct asn1p_value_s **number_ref, asn1c_integer_t *tag_value,
		void *key);
int asn1f_walk_tag_refs(asn1p_expr_t *expr, asn1f_tag_ref_f *cb, void *key);

/*
 * Put the numbers in the place of the references of "[n]", before anything
 * compares tags: 0, or -1 after a message.
 */
int asn1f_resolve_tag_numbers(arg_t *arg, asn1p_expr_t *expr);
/* One number which is an actual parameter: no dummy reference hides it */
asn1f_tag_ref_f asn1f_resolve_actual_tag_number;
/* The same for a type which was read from a text of its own, now in place */
int asn1f_resolve_parsed_tag_numbers(arg_t *arg, asn1p_expr_t *expr);

asn1p_expr_t *asn1f_parameterization_fork(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *rhs_pspecs);

int asn1f_expand_value_instances(arg_t *);
asn1p_expr_t *asn1f_find_param_template(arg_t *, const asn1p_ref_t *name);
/* The same for one reference "p{ actuals }" written in arg->mod */
int asn1f_expand_instance(arg_t *, asn1p_value_t *);
/* A name, to be freed, of an object written in braces in arg->mod */
char *asn1f_name_braced_object(arg_t *, const asn1p_ref_t *governor,
	asn1p_module_t *governor_module, const char *text);

/* -E -F prints the name of an object of another module */
int asn1f_keep_object_name(arg_t *, asn1p_constraint_t *);
int asn1f_text_has_object_instance(arg_t *, const char *text);

int asn1f_check_dummy_tags(arg_t *, const asn1p_expr_t *,
                           const asn1p_paramlist_t *);

#endif	/* ASN1FIX_PARAMETERIZATION_H */
