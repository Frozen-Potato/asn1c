/*-
 * The EMBEDDED PDV type (X.680 36, [UNIVERSAL 11]).
 * Redistribution and modifications are permitted subject to BSD license.
 *
 * The structure is the type every encoding rule uses for it in the general
 * case (X.690 8.17, X.691 28.3, X.693, X.696 25.3, X.697 36): the
 * associated type of X.680 36.5 without data-value-descriptor, which is
 * always absent.  In BER the tag of data-value is still [2].
 *
 * data-value holds the octets of the complete encoding of the value in the
 * transfer syntax which identification names.  The library does not decode
 * or check them.
 *
 * In the "predefined" case of PER and OER (an inner type constraint that
 * fixes syntaxes to one value or identification to fixed: X.691 28.1-28.2,
 * X.696 25.1-25.2) a type has the same structure and the operations of
 * PDV_predefined.[ch].
 */
#ifndef	ASN_SKELETON_EMBEDDED_PDV_H_
#define	ASN_SKELETON_EMBEDDED_PDV_H_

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

typedef enum EMBEDDED_PDV__identification_PR {
	EMBEDDED_PDV__identification_PR_NOTHING,	/* No components present */
	EMBEDDED_PDV__identification_PR_syntaxes,
	EMBEDDED_PDV__identification_PR_syntax,
	EMBEDDED_PDV__identification_PR_presentation_context_id,
	EMBEDDED_PDV__identification_PR_context_negotiation,
	EMBEDDED_PDV__identification_PR_transfer_syntax,
	EMBEDDED_PDV__identification_PR_fixed
} EMBEDDED_PDV__identification_PR;

typedef struct EMBEDDED_PDV {
	struct EMBEDDED_PDV__identification {
		EMBEDDED_PDV__identification_PR present;
		union EMBEDDED_PDV__identification_u {
			struct EMBEDDED_PDV__identification__syntaxes {
				OBJECT_IDENTIFIER_t	 abstract;
				OBJECT_IDENTIFIER_t	 transfer;

				/* Context for parsing across buffer boundaries */
				asn_struct_ctx_t _asn_ctx;
			} syntaxes;
			OBJECT_IDENTIFIER_t	 syntax;
			INTEGER_t	 presentation_context_id;
			struct EMBEDDED_PDV__identification__context_negotiation {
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
	OCTET_STRING_t	 data_value;

	/* Context for parsing across buffer boundaries */
	asn_struct_ctx_t _asn_ctx;
} EMBEDDED_PDV_t;

extern asn_TYPE_descriptor_t asn_DEF_EMBEDDED_PDV;
extern asn_TYPE_operation_t asn_OP_EMBEDDED_PDV;
/* Shared with the descriptors of types defined as EMBEDDED PDV */
extern asn_TYPE_member_t asn_MBR_EMBEDDED_PDV[2];
extern asn_SEQUENCE_specifics_t asn_SPC_EMBEDDED_PDV_specs;
extern const asn_TYPE_tag2member_t asn_MAP_EMBEDDED_PDV_tag2el[];
/* The initializer of those specifics, for the predefined case */
#define	EMBEDDED_PDV_SPECIFICS	{ \
	sizeof(struct EMBEDDED_PDV), \
	offsetof(struct EMBEDDED_PDV, _asn_ctx), \
	asn_MAP_EMBEDDED_PDV_tag2el, \
	2,	/* Count of tags in the map */ \
	0, 0, 0,	/* Optional elements (not needed) */ \
	-1	/* First extension addition */ }

#define	EMBEDDED_PDV_free		SEQUENCE_free
#define	EMBEDDED_PDV_print		SEQUENCE_print
#define	EMBEDDED_PDV_compare		SEQUENCE_compare
#define	EMBEDDED_PDV_constraint	SEQUENCE_constraint
#define	EMBEDDED_PDV_decode_ber	SEQUENCE_decode_ber
#define	EMBEDDED_PDV_encode_der	SEQUENCE_encode_der
#define	EMBEDDED_PDV_decode_xer	SEQUENCE_decode_xer
#define	EMBEDDED_PDV_encode_xer	SEQUENCE_encode_xer
#define	EMBEDDED_PDV_decode_jer	SEQUENCE_decode_jer
#define	EMBEDDED_PDV_encode_jer	SEQUENCE_encode_jer
#define	EMBEDDED_PDV_decode_oer	SEQUENCE_decode_oer
#define	EMBEDDED_PDV_encode_oer	SEQUENCE_encode_oer
#define	EMBEDDED_PDV_decode_uper	SEQUENCE_decode_uper
#define	EMBEDDED_PDV_encode_uper	SEQUENCE_encode_uper
#define	EMBEDDED_PDV_decode_aper	SEQUENCE_decode_aper
#define	EMBEDDED_PDV_encode_aper	SEQUENCE_encode_aper
#define	EMBEDDED_PDV_random_fill	SEQUENCE_random_fill

#ifdef __cplusplus
}
#endif

#endif	/* ASN_SKELETON_EMBEDDED_PDV_H_ */
