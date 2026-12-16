/*-
 * The DURATION type (X.680 38.4, [UNIVERSAL 34]). The value is its notation
 * without the quotes. See asn_time.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_DURATION_H_
#define	_DURATION_H_

#include <OCTET_STRING.h>
#include <asn_time.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef OCTET_STRING_t DURATION_t;

extern asn_TYPE_descriptor_t asn_DEF_DURATION;
extern asn_TYPE_descriptor_t asn_DEF_DURATION_ioc;
extern asn_TYPE_operation_t asn_OP_DURATION;

asn_struct_compare_f DURATION_compare;
int DURATION_default_cmp(const DURATION_t *st, const uint8_t *defv, size_t deflen);
asn_constr_check_f DURATION_constraint;
ber_type_decoder_f DURATION_decode_ber;
der_type_encoder_f DURATION_encode_der;
xer_type_decoder_f DURATION_decode_xer;
xer_type_encoder_f DURATION_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f DURATION_decode_jer;
jer_type_encoder_f DURATION_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
asn_random_fill_f DURATION_random_fill;

#define DURATION_free   OCTET_STRING_free
#define DURATION_print  OCTET_STRING_print_utf8

#ifdef __cplusplus
}
#endif

#endif	/* _DURATION_H_ */
