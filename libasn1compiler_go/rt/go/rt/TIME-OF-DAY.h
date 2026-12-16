/*-
 * The TIME-OF-DAY type (X.680 38.4, [UNIVERSAL 32]). The value is its notation
 * without the quotes. See asn_time.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_TIME_OF_DAY_H_
#define	_TIME_OF_DAY_H_

#include <OCTET_STRING.h>
#include <asn_time.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef OCTET_STRING_t TIME_OF_DAY_t;

extern asn_TYPE_descriptor_t asn_DEF_TIME_OF_DAY;
extern asn_TYPE_descriptor_t asn_DEF_TIME_OF_DAY_ioc;
extern asn_TYPE_operation_t asn_OP_TIME_OF_DAY;

asn_struct_compare_f TIME_OF_DAY_compare;
int TIME_OF_DAY_default_cmp(const TIME_OF_DAY_t *st, const uint8_t *defv, size_t deflen);
asn_constr_check_f TIME_OF_DAY_constraint;
ber_type_decoder_f TIME_OF_DAY_decode_ber;
der_type_encoder_f TIME_OF_DAY_encode_der;
xer_type_decoder_f TIME_OF_DAY_decode_xer;
xer_type_encoder_f TIME_OF_DAY_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f TIME_OF_DAY_decode_jer;
jer_type_encoder_f TIME_OF_DAY_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
asn_random_fill_f TIME_OF_DAY_random_fill;

#define TIME_OF_DAY_free   OCTET_STRING_free
#define TIME_OF_DAY_print  OCTET_STRING_print_utf8

#ifdef __cplusplus
}
#endif

#endif	/* _TIME_OF_DAY_H_ */
