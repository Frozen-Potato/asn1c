/*-
 * The DATE-TIME type (X.680 38.4, [UNIVERSAL 33]). The value is its notation
 * without the quotes. See asn_time.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_DATE_TIME_H_
#define	_DATE_TIME_H_

#include <OCTET_STRING.h>
#include <asn_time.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef OCTET_STRING_t DATE_TIME_t;

extern asn_TYPE_descriptor_t asn_DEF_DATE_TIME;
extern asn_TYPE_descriptor_t asn_DEF_DATE_TIME_ioc;
extern asn_TYPE_operation_t asn_OP_DATE_TIME;

asn_struct_compare_f DATE_TIME_compare;
int DATE_TIME_default_cmp(const DATE_TIME_t *st, const uint8_t *defv, size_t deflen);
asn_constr_check_f DATE_TIME_constraint;
ber_type_decoder_f DATE_TIME_decode_ber;
der_type_encoder_f DATE_TIME_encode_der;
xer_type_decoder_f DATE_TIME_decode_xer;
xer_type_encoder_f DATE_TIME_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f DATE_TIME_decode_jer;
jer_type_encoder_f DATE_TIME_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
asn_random_fill_f DATE_TIME_random_fill;

#define DATE_TIME_free   OCTET_STRING_free
#define DATE_TIME_print  OCTET_STRING_print_utf8

#ifdef __cplusplus
}
#endif

#endif	/* _DATE_TIME_H_ */
