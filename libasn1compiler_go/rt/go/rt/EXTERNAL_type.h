/*-
 * The EXTERNAL type (X.680 37, [UNIVERSAL 8]).
 * Redistribution and modifications are permitted subject to BSD license.
 *
 * The structure is the sequence type every encoding rule uses for it
 * (X.690 8.18.1, X.691 29.1, X.693 8.4.1, X.696 26.1, X.697 37.1):
 * direct-reference, indirect-reference, data-value-descriptor and an
 * encoding CHOICE of single-ASN1-type, octet-aligned and arbitrary.
 *
 * At least one of direct_reference and indirect_reference shall be set
 * (X.690 8.18.4, X.691 29.4, Table of identification alternatives).
 *
 * single-ASN1-type holds the octets of the contained value as they are on
 * the wire: a BER/DER TLV for BER and DER, a complete PER or OER encoding
 * for PER and OER. The library does not decode or check them, and does not
 * transcode them between encoding rules. XER and JER need the typed value
 * (X.693 8.4.5): encoding or decoding single-ASN1-type in XER or JER fails.
 */
#ifndef	ASN_SKELETON_EXTERNAL_H_
#define	ASN_SKELETON_EXTERNAL_H_

#include <asn_application.h>
#include <OBJECT_IDENTIFIER.h>
#include <INTEGER.h>
#include <ObjectDescriptor.h>
#include <ANY.h>
#include <OCTET_STRING.h>
#include <BIT_STRING.h>
#include <constr_CHOICE.h>
#include <constr_SEQUENCE.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum EXTERNAL__encoding_PR {
	EXTERNAL__encoding_PR_NOTHING,	/* No components present */
	EXTERNAL__encoding_PR_single_ASN1_type,
	EXTERNAL__encoding_PR_octet_aligned,
	EXTERNAL__encoding_PR_arbitrary
} EXTERNAL__encoding_PR;

typedef struct EXTERNAL {
	OBJECT_IDENTIFIER_t	*direct_reference;	/* OPTIONAL */
	INTEGER_t	*indirect_reference;	/* OPTIONAL */
	ObjectDescriptor_t	*data_value_descriptor;	/* OPTIONAL */
	struct EXTERNAL__encoding {
		EXTERNAL__encoding_PR present;
		union EXTERNAL__encoding_u {
			ANY_t	 single_ASN1_type;
			OCTET_STRING_t	 octet_aligned;
			BIT_STRING_t	 arbitrary;
		} choice;

		/* Context for parsing across buffer boundaries */
		asn_struct_ctx_t _asn_ctx;
	} encoding;

	/* Context for parsing across buffer boundaries */
	asn_struct_ctx_t _asn_ctx;
} EXTERNAL_t;

extern asn_TYPE_descriptor_t asn_DEF_EXTERNAL;
extern asn_TYPE_operation_t asn_OP_EXTERNAL;
/* Shared with the descriptors of types defined as EXTERNAL */
extern asn_TYPE_member_t asn_MBR_EXTERNAL[4];
extern asn_SEQUENCE_specifics_t asn_SPC_EXTERNAL_specs;

#define	EXTERNAL_free		SEQUENCE_free
#define	EXTERNAL_print		SEQUENCE_print
#define	EXTERNAL_compare	SEQUENCE_compare

asn_constr_check_f EXTERNAL_constraint;
ber_type_decoder_f EXTERNAL_decode_ber;
der_type_encoder_f EXTERNAL_encode_der;
xer_type_decoder_f EXTERNAL_decode_xer;
xer_type_encoder_f EXTERNAL_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f EXTERNAL_decode_jer;
jer_type_encoder_f EXTERNAL_encode_jer;
/* single-ASN1-type: always fails, see above */
jer_type_decoder_f EXTERNAL_single_decode_jer;
jer_type_encoder_f EXTERNAL_single_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
#ifndef ASN_DISABLE_OER_SUPPORT
oer_type_decoder_f EXTERNAL_decode_oer;
oer_type_encoder_f EXTERNAL_encode_oer;
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
#ifndef ASN_DISABLE_PER_SUPPORT
per_type_decoder_f EXTERNAL_decode_uper;
per_type_encoder_f EXTERNAL_encode_uper;
per_type_decoder_f EXTERNAL_decode_aper;
per_type_encoder_f EXTERNAL_encode_aper;
#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */
asn_random_fill_f EXTERNAL_random_fill;

/* A value without a reference is not an EXTERNAL value */
int EXTERNAL__has_reference(const void *sptr);

#ifdef __cplusplus
}
#endif

#endif	/* ASN_SKELETON_EXTERNAL_H_ */
