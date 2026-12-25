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

#endif	/* ASN1FIX_DEREFV_H */
