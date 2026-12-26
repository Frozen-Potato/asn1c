#ifndef	ASN1FIX_DEREFV_H
#define	ASN1FIX_DEREFV_H

int asn1f_fix_dereference_values(arg_t *);

int asn1f_fix_dereference_defaults(arg_t *);
int asn1f_fix_dereference_defaults_ex(arg_t *, const char *param_of,
                                      const char *param_gov);

/*
 * Names which the body of a parameterized object set of another module writes
 * inside the value of a DEFAULT: ASN1F_BODY_VALUE marks, see asn1fix_derefv.c
 */
int asn1f_resolve_body_values(arg_t *);
/* The same in the setting (v) of a value field of the type (type) */
int asn1f_resolve_body_setting(arg_t *, asn1p_expr_t *type, asn1p_value_t *v);
/* The marks in the named numbers and constraints of a type */
void asn1f_set_body_modules(arg_t *arg, asn1p_expr_t *type);

#endif	/* ASN1FIX_DEREFV_H */
