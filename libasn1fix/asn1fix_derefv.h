#ifndef	ASN1FIX_DEREFV_H
#define	ASN1FIX_DEREFV_H

int asn1f_fix_dereference_values(arg_t *);

int asn1f_fix_dereference_defaults(arg_t *);
int asn1f_fix_dereference_defaults_ex(arg_t *, const char *param_of,
                                      const char *param_gov);

#endif	/* ASN1FIX_DEREFV_H */
