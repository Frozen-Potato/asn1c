/*-
 * The CHARACTER STRING type (X.680 44, [UNIVERSAL 29]).
 * Redistribution and modifications are permitted subject to BSD license.
 *
 * The structure is the type every encoding rule uses for it in the general
 * case (X.690 8.24, X.691 31.3, X.693, X.696 28.3, X.697 39): the
 * associated type of X.680 44.5 without data-value-descriptor, which is
 * always absent.  In BER the tag of string-value is still [2].
 *
 * string-value holds the octets of the complete encoding of the value in the
 * transfer syntax which identification names.  The library does not decode
 * or check them.
 *
 * In the "predefined" case of PER and OER (an inner type constraint that
 * fixes syntaxes to one value or identification to fixed: X.691 31.1-31.2,
 * X.696 28.1-28.2) a type has the same structure and the operations of
 * PDV_predefined.[ch].
 */
#ifndef	ASN_SKELETON_CHARACTER_STRING_H_
#define	ASN_SKELETON_CHARACTER_STRING_H_

#include <asn_application.h>
#include <OBJECT_IDENTIFIER.h>
#include <INTEGER.h>
#include <NULL.h>
#include <OCTET_STRING.h>
#include <constr_CHOICE.h>
#include <constr_SEQUENCE.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum CHARACTER_STRING__identification_PR {
	CHARACTER_STRING__identification_PR_NOTHING,	/* No components present */
	CHARACTER_STRING__identification_PR_syntaxes,
	CHARACTER_STRING__identification_PR_syntax,
	CHARACTER_STRING__identification_PR_presentation_context_id,
	CHARACTER_STRING__identification_PR_context_negotiation,
	CHARACTER_STRING__identification_PR_transfer_syntax,
	CHARACTER_STRING__identification_PR_fixed
} CHARACTER_STRING__identification_PR;

typedef struct CHARACTER_STRING {
	struct CHARACTER_STRING__identification {
		CHARACTER_STRING__identification_PR present;
		union CHARACTER_STRING__identification_u {
			struct CHARACTER_STRING__identification__syntaxes {
				OBJECT_IDENTIFIER_t	 abstract;
				OBJECT_IDENTIFIER_t	 transfer;

				/* Context for parsing across buffer boundaries */
				asn_struct_ctx_t _asn_ctx;
			} syntaxes;
			OBJECT_IDENTIFIER_t	 syntax;
			INTEGER_t	 presentation_context_id;
			struct CHARACTER_STRING__identification__context_negotiation {
				INTEGER_t	 presentation_context_id;
				OBJECT_IDENTIFIER_t	 transfer_syntax;

				/* Context for parsing across buffer boundaries */
				asn_struct_ctx_t _asn_ctx;
			} context_negotiation;
			OBJECT_IDENTIFIER_t	 transfer_syntax;
			NULL_t	 fixed;
		} choice;

		/* Context for parsing across buffer boundaries */
		asn_struct_ctx_t _asn_ctx;
	} identification;
	OCTET_STRING_t	 string_value;

	/* Context for parsing across buffer boundaries */
	asn_struct_ctx_t _asn_ctx;
} CHARACTER_STRING_t;

extern asn_TYPE_descriptor_t asn_DEF_CHARACTER_STRING;
extern asn_TYPE_operation_t asn_OP_CHARACTER_STRING;
/* Shared with the descriptors of types defined as CHARACTER STRING */
extern asn_TYPE_member_t asn_MBR_CHARACTER_STRING[2];
extern asn_SEQUENCE_specifics_t asn_SPC_CHARACTER_STRING_specs;
extern const asn_TYPE_tag2member_t asn_MAP_CHARACTER_STRING_tag2el[];
/* The initializer of those specifics, for the predefined case */
#define	CHARACTER_STRING_SPECIFICS	{ \
	sizeof(struct CHARACTER_STRING), \
	offsetof(struct CHARACTER_STRING, _asn_ctx), \
	asn_MAP_CHARACTER_STRING_tag2el, \
	2,	/* Count of tags in the map */ \
	0, 0, 0,	/* Optional elements (not needed) */ \
	-1	/* First extension addition */ }

#define	CHARACTER_STRING_free		SEQUENCE_free
#define	CHARACTER_STRING_print		SEQUENCE_print
#define	CHARACTER_STRING_compare		SEQUENCE_compare
#define	CHARACTER_STRING_constraint	SEQUENCE_constraint
#define	CHARACTER_STRING_decode_ber	SEQUENCE_decode_ber
#define	CHARACTER_STRING_encode_der	SEQUENCE_encode_der
#define	CHARACTER_STRING_decode_xer	SEQUENCE_decode_xer
#define	CHARACTER_STRING_encode_xer	SEQUENCE_encode_xer
#define	CHARACTER_STRING_decode_jer	SEQUENCE_decode_jer
#define	CHARACTER_STRING_encode_jer	SEQUENCE_encode_jer
#define	CHARACTER_STRING_decode_oer	SEQUENCE_decode_oer
#define	CHARACTER_STRING_encode_oer	SEQUENCE_encode_oer
#define	CHARACTER_STRING_decode_uper	SEQUENCE_decode_uper
#define	CHARACTER_STRING_encode_uper	SEQUENCE_encode_uper
#define	CHARACTER_STRING_decode_aper	SEQUENCE_decode_aper
#define	CHARACTER_STRING_encode_aper	SEQUENCE_encode_aper
#define	CHARACTER_STRING_random_fill	SEQUENCE_random_fill

#ifdef __cplusplus
}
#endif

#endif	/* ASN_SKELETON_CHARACTER_STRING_H_ */
