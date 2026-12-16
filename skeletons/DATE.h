/*-
 * The DATE type (X.680 38.4, [UNIVERSAL 31]). The value is its notation
 * without the quotes. See asn_time.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_DATE_H_
#define	_DATE_H_

#include <OCTET_STRING.h>
#include <asn_time.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef OCTET_STRING_t DATE_t;

extern asn_TYPE_descriptor_t asn_DEF_DATE;
extern asn_TYPE_descriptor_t asn_DEF_DATE_ioc;
extern asn_TYPE_operation_t asn_OP_DATE;

asn_struct_compare_f DATE_compare;
int DATE_default_cmp(const DATE_t *st, const uint8_t *defv, size_t deflen);
asn_constr_check_f DATE_constraint;
ber_type_decoder_f DATE_decode_ber;
der_type_encoder_f DATE_encode_der;
xer_type_decoder_f DATE_decode_xer;
xer_type_encoder_f DATE_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f DATE_decode_jer;
jer_type_encoder_f DATE_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
asn_random_fill_f DATE_random_fill;

#define DATE_free   OCTET_STRING_free
#define DATE_print  OCTET_STRING_print_utf8

#ifdef __cplusplus
}
#endif

#endif	/* _DATE_H_ */
