#ifndef	ASN1FIX_PARAMETERIZATION_H
#define	ASN1FIX_PARAMETERIZATION_H

asn1p_expr_t *asn1f_parameterization_fork(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *rhs_pspecs);

int asn1f_expand_value_instances(arg_t *);

int asn1f_check_dummy_tags(arg_t *, const asn1p_expr_t *,
                           const asn1p_paramlist_t *);

/* -fcompound-names: two instances of a type do not clash in their C names */
void asn1f_set_compound_names(int on);

#endif	/* ASN1FIX_PARAMETERIZATION_H */
