#ifndef	ASN1FIX_PARAMETERIZATION_H
#define	ASN1FIX_PARAMETERIZATION_H

asn1p_expr_t *asn1f_parameterization_fork(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *rhs_pspecs);

int asn1f_expand_value_instances(arg_t *);
/* The same for one reference "p{ actuals }" written in arg->mod */
int asn1f_expand_instance(arg_t *, asn1p_value_t *);

/* -E -F prints the name of an object of another module */
int asn1f_keep_object_name(arg_t *, asn1p_constraint_t *);
int asn1f_text_has_object_instance(arg_t *, const char *text);

int asn1f_check_dummy_tags(arg_t *, const asn1p_expr_t *,
                           const asn1p_paramlist_t *);

/* -fcompound-names: two instances of a type do not clash in their C names */
void asn1f_set_compound_names(int on);

#endif	/* ASN1FIX_PARAMETERIZATION_H */
