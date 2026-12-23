/*-
 * The "predefined" case of EMBEDDED PDV and CHARACTER STRING in PER and OER.
 * Redistribution and modifications are permitted subject to BSD license.
 *
 * An inner type constraint fixes identification to the fixed alternative, or
 * syntaxes to one value (X.691 28.1 a, 31.1 a; X.696 25.1 a, 28.1 a).  Only
 * data-value or string-value is encoded, as a value of the OCTET STRING type
 * (X.691 28.2, 31.2; X.696 25.2, 28.2).  A constraint on data-value or
 * string-value is not visible to PER and OER (X.691 10.3.15, X.696 8.2.2 m),
 * so that OCTET STRING has no constraint.
 *
 * The encoders fail for a value whose identification is not the fixed one;
 * the decoders set identification to it.  BER, DER, XER and JER encode the
 * associated type as for any other EMBEDDED PDV or CHARACTER STRING.
 */
#ifndef	ASN_SKELETON_PDV_PREDEFINED_H_
#define	ASN_SKELETON_PDV_PREDEFINED_H_

#include <asn_application.h>
#include <OBJECT_IDENTIFIER.h>
#include <OCTET_STRING.h>
#include <constr_CHOICE.h>
#include <constr_SEQUENCE.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The values of the identification presence index */
#define	ASN_PDV_PREDEFINED_SYNTAXES	1
#define	ASN_PDV_PREDEFINED_FIXED	6

/*
 * The specifics of a predefined EMBEDDED PDV or CHARACTER STRING type.
 */
typedef struct asn_PDV_predefined_specifics_s {
	/* The first member: the SEQUENCE operations use it */
	asn_SEQUENCE_specifics_t spec;
	unsigned identification;	/* ASN_PDV_PREDEFINED_... */
	/* The contents octets of the two values of syntaxes, else 0 */
	const uint8_t *abstract;
	size_t abstract_size;
	const uint8_t *transfer;
	size_t transfer_size;
} asn_PDV_predefined_specifics_t;

/* Fails (-1) if identification is not the one the constraint fixes */
int PDV_predefined_identification_check(const asn_TYPE_descriptor_t *td,
	const void *sptr, asn_app_constraint_failed_f *ctfailcb,
	void *app_key);

extern asn_TYPE_operation_t asn_OP_PDV_predefined;

asn_constr_check_f PDV_predefined_constraint;
oer_type_decoder_f PDV_predefined_decode_oer;
oer_type_encoder_f PDV_predefined_encode_oer;
per_type_decoder_f PDV_predefined_decode_uper;
per_type_encoder_f PDV_predefined_encode_uper;
per_type_decoder_f PDV_predefined_decode_aper;
per_type_encoder_f PDV_predefined_encode_aper;
asn_random_fill_f  PDV_predefined_random_fill;

#ifdef __cplusplus
}
#endif

#endif	/* ASN_SKELETON_PDV_PREDEFINED_H_ */
