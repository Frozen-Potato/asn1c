/*
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_CHOICE_UNKNOWN_H
#define ASN_CHOICE_UNKNOWN_H

#include <asn_application.h>
#include <OCTET_STRING.h>
#include <OPEN_TYPE_raw.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * An alternative of an extensible CHOICE that this specification does not
 * know: an extension addition of a later version of the module (X.680
 * 6 b): a decoder does not fail on it, what is done with it is up to the
 * application). asn1c -fopen-type-unknown adds it to every extensible
 * CHOICE as the alternative <T>_PR_unknown (member "unknown"). Without that
 * flag the decoders skip such an alternative and leave the CHOICE with
 * no alternative present (<T>_PR_NOTHING).
 *
 * The alternative is kept as it was received, together with the codec that
 * decoded it:
 *   BER, DER  the complete TLV, tag included
 *   OER       the tag, the length determinant and the contents
 *   UPER/APER the open type contents; "index" is the extension addition
 *             number as it was on the wire (0 for the first addition)
 *   JER       the JSON text of the whole object {"name": value}
 *   XER       the text of the whole element <name>...</name>
 * It can only be encoded again with the codec that decoded it (DER and
 * BER count as one: the octets are written back as they are, so der_encode()
 * gives DER only if the received octets were DER). Any other codec fails.
 * "index" is 0 unless codec is UPER or APER.
 */
typedef enum CHOICE_unknown_codec {
	CHOICE_UNKNOWN_NONE = 0,	/* not set: encoding fails */
	CHOICE_UNKNOWN_BER  = 1,	/* BER / DER */
	CHOICE_UNKNOWN_OER  = 2,
	CHOICE_UNKNOWN_UPER = 3,
	CHOICE_UNKNOWN_APER = 4,
	CHOICE_UNKNOWN_JER  = 5,
	CHOICE_UNKNOWN_XER  = 6
} CHOICE_unknown_codec_e;

typedef struct CHOICE_unknown {
	asn_int_t codec;	/* CHOICE_unknown_codec_e */
	asn_int_t index;	/* UPER/APER: the extension addition number */
	OCTET_STRING_t raw;	/* the encoding, as received */
} CHOICE_unknown_t;

extern asn_TYPE_descriptor_t asn_DEF_CHOICE_unknown;
extern asn_TYPE_operation_t asn_OP_CHOICE_unknown;

asn_struct_free_f CHOICE_unknown_free;
asn_struct_print_f CHOICE_unknown_print;
asn_struct_compare_f CHOICE_unknown_compare;
asn_constr_check_f CHOICE_unknown_constraint;
ber_type_decoder_f CHOICE_unknown_decode_ber;
der_type_encoder_f CHOICE_unknown_encode_der;
xer_type_decoder_f CHOICE_unknown_decode_xer;
xer_type_encoder_f CHOICE_unknown_encode_xer;
#if !defined(ASN_DISABLE_OER_SUPPORT)
oer_type_decoder_f CHOICE_unknown_decode_oer;
oer_type_encoder_f CHOICE_unknown_encode_oer;
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
#if !defined(ASN_DISABLE_PER_SUPPORT)
per_type_decoder_f CHOICE_unknown_decode_uper;
per_type_encoder_f CHOICE_unknown_encode_uper;
per_type_decoder_f CHOICE_unknown_decode_aper;
per_type_encoder_f CHOICE_unknown_encode_aper;
#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f CHOICE_unknown_decode_jer;
jer_type_encoder_f CHOICE_unknown_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */

#ifdef __cplusplus
}
#endif

#endif	/* ASN_CHOICE_UNKNOWN_H */
