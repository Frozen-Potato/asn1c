/*
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_OPEN_TYPE_RAW_H
#define ASN_OPEN_TYPE_RAW_H

#include <asn_application.h>
#include <OCTET_STRING.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The value of an open type whose identifier is not in the extensible
 * object set that governs it (X.681 14.10: a receiver of an extensible set
 * may accept such a value). asn1c -fopen-type-unknown adds it to such an
 * open type as the alternative <T>_PR_unknown (member "unknown").
 *
 * The value is kept as it was received: the open type contents (the
 * octets inside the PER / OER open type wrapper, the whole BER TLV, the
 * JSON text of the JER value), together with the codec that decoded it.
 * It can only be encoded again with that same codec (DER and BER count
 * as one: the octets are written back as they are). The value cannot be
 * canonicalized, so der_encode() gives DER only if the received octets
 * were DER.
 */
typedef enum OPEN_TYPE_raw_codec {
	OPEN_TYPE_RAW_NONE = 0,	/* not set: encoding fails */
	OPEN_TYPE_RAW_BER  = 1,	/* BER / DER: one complete TLV */
	OPEN_TYPE_RAW_OER  = 2,	/* OER: the open type contents */
	OPEN_TYPE_RAW_UPER = 3,	/* unaligned PER: the open type contents */
	OPEN_TYPE_RAW_APER = 4,	/* aligned PER: the open type contents */
	OPEN_TYPE_RAW_JER  = 5,	/* JER: the JSON text of the value */
	OPEN_TYPE_RAW_XER  = 6	/* XER: the XML element of the value */
} OPEN_TYPE_raw_codec_e;

typedef struct OPEN_TYPE_raw {
	asn_int_t codec;		/* OPEN_TYPE_raw_codec_e */
	OCTET_STRING_t raw;	/* the encoding, as received */
} OPEN_TYPE_raw_t;

extern asn_TYPE_descriptor_t asn_DEF_OPEN_TYPE_raw;
extern asn_TYPE_operation_t asn_OP_OPEN_TYPE_raw;

asn_struct_free_f OPEN_TYPE_raw_free;
asn_struct_print_f OPEN_TYPE_raw_print;
asn_struct_compare_f OPEN_TYPE_raw_compare;
asn_constr_check_f OPEN_TYPE_raw_constraint;
ber_type_decoder_f OPEN_TYPE_raw_decode_ber;
der_type_encoder_f OPEN_TYPE_raw_encode_der;
xer_type_decoder_f OPEN_TYPE_raw_decode_xer;
xer_type_encoder_f OPEN_TYPE_raw_encode_xer;
#if !defined(ASN_DISABLE_OER_SUPPORT)
oer_type_decoder_f OPEN_TYPE_raw_decode_oer;
oer_type_encoder_f OPEN_TYPE_raw_encode_oer;
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
#if !defined(ASN_DISABLE_PER_SUPPORT)
per_type_decoder_f OPEN_TYPE_raw_decode_uper;
per_type_encoder_f OPEN_TYPE_raw_encode_uper;
per_type_decoder_f OPEN_TYPE_raw_decode_aper;
per_type_encoder_f OPEN_TYPE_raw_encode_aper;
#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f OPEN_TYPE_raw_decode_jer;
jer_type_encoder_f OPEN_TYPE_raw_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */

/*
 * A component or a type which is an open type whose type nothing selects
 * (CL.&Type ({S}) without a component relation, X.681 14.2, X.682 10.6 a):
 * the value is an OPEN_TYPE_raw_t. Unlike asn_DEF_OPEN_TYPE_raw, which a
 * holder of an open type calls for the contents, asn_DEF_OPEN_TYPE_value
 * reads and writes the whole component: the open type wrapper of PER and
 * OER, the explicit tags of BER (those of a tagged defined type are in its
 * descriptor, X.680 31.2.7 c), the XML element of the component. Its value
 * in XER is the content of that element, typed or an xmlhstring (X.693 8.5).
 *
 * The application fills codec and raw with the encoding of the value in the
 * rules in which it is to be sent (OPEN_TYPE_raw_fromType()). It can only be
 * encoded in those rules: other encoders fail, and nothing converts it.
 * Except: a value from BER, PER or OER is written in BASIC-XER as an
 * xmlhstring, and a value read as an xmlhstring is written by the BER, PER
 * and OER encoders as the octets which it spells (the application is then
 * responsible for their rules; BER takes one complete TLV only).
 * That the value is of a type of the object set is not checked. DER does not
 * check that the octets are DER. There is no random fill.
 */
typedef OPEN_TYPE_raw_t OPEN_TYPE_value_t;

extern asn_TYPE_descriptor_t asn_DEF_OPEN_TYPE_value;
extern asn_TYPE_operation_t asn_OP_OPEN_TYPE_value;

#define	OPEN_TYPE_value_free		OPEN_TYPE_raw_free
#define	OPEN_TYPE_value_compare		OPEN_TYPE_raw_compare

asn_struct_print_f OPEN_TYPE_value_print;
ber_type_decoder_f OPEN_TYPE_value_decode_ber;
asn_constr_check_f OPEN_TYPE_value_constraint;
der_type_encoder_f OPEN_TYPE_value_encode_der;
xer_type_decoder_f OPEN_TYPE_value_decode_xer;
xer_type_encoder_f OPEN_TYPE_value_encode_xer;
#if !defined(ASN_DISABLE_OER_SUPPORT)
oer_type_decoder_f OPEN_TYPE_value_decode_oer;
oer_type_encoder_f OPEN_TYPE_value_encode_oer;
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
#if !defined(ASN_DISABLE_PER_SUPPORT)
per_type_decoder_f OPEN_TYPE_value_decode_uper;
per_type_encoder_f OPEN_TYPE_value_encode_uper;
per_type_decoder_f OPEN_TYPE_value_decode_aper;
per_type_encoder_f OPEN_TYPE_value_encode_aper;
#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f OPEN_TYPE_value_decode_jer;
#define	OPEN_TYPE_value_encode_jer	OPEN_TYPE_raw_encode_jer
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */

/*
 * default_value_cmp of an open type with a DEFAULT and no component relation,
 * whose type has a universal tag of its own: 0 if sptr holds the BER encoding
 * of the DEFAULT, which DER leaves out (X.690 11.5). td is that type and xml
 * the value as the XER document <d>...</d>. Bytes of another codec do not tell
 * their type.
 */
int OPEN_TYPE_raw_default_cmp(const asn_TYPE_descriptor_t *td, const char *xml,
                              const void *sptr);

/*
 * Put the encoding of sptr, of type td, in the rules of syntax into st (which
 * is zeroed or holds an earlier value). Returns 0, or -1.
 */
int OPEN_TYPE_raw_fromType(OPEN_TYPE_raw_t *st,
                           enum asn_transfer_syntax syntax,
                           const asn_TYPE_descriptor_t *td, const void *sptr);
/*
 * Decode the value of st, in the rules in which it was received, as type td
 * into a new structure *struct_ptr. Returns 0, or -1 (also for an
 * xmlhstring: its rules are not known).
 */
int OPEN_TYPE_raw_toType(const OPEN_TYPE_raw_t *st,
                         const asn_TYPE_descriptor_t *td, void **struct_ptr);

/*
 * The check of a type constraint (X.680 51.6) by generated code: is the value
 * of sptr a value of td (and passes check), equal to the XER text xer if
 * given? Also 1 where this cannot be told: values received in PER or OER
 * (X.691 11.2.1: they do not tell the type of the value, X.681 14.8), an
 * xmlhstring, a value whose codec is not set; with later, values in XER and
 * JER which td does not decode.
 */
int OPEN_TYPE_value_is(const void *sptr, const asn_TYPE_descriptor_t *td,
                       asn_constr_check_f *check, const char *xer,
                       size_t xer_size, int later);

/*
 * Write a kept XER element (content 0) or content of an element (content 1)
 * in CANONICAL-XER, as far as this is possible without its type (for the
 * encoders of CHOICE and open type).
 * Returns the number of bytes, -1 if cb or an allocation fails.
 */
ssize_t OPEN_TYPE_raw_canonical_xer(const void *buf, size_t size, int content,
                                    asn_app_consume_bytes_f *cb, void *app_key);

#ifdef __cplusplus
}
#endif

#endif	/* ASN_OPEN_TYPE_RAW_H */
