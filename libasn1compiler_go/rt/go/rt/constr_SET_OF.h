/*-
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	CONSTR_SET_OF_H
#define	CONSTR_SET_OF_H

#include <asn_application.h>
#include <asn_SET_OF.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct asn_SET_OF_specifics_s {
    /*
     * Target structure description.
     */
    unsigned struct_size;       /* Size of the target structure. */
    unsigned ctx_offset;        /* Offset of the asn_struct_ctx_t member */

    /* XER-specific stuff */
    int as_XMLValueList; /* The member type must be encoded like this */
} asn_SET_OF_specifics_t;

/*
 * A set specialized functions dealing with the SET OF type.
 */
asn_struct_free_f SET_OF_free;
asn_struct_print_f SET_OF_print;
asn_struct_compare_f SET_OF_compare;
asn_constr_check_f SET_OF_constraint;
ber_type_decoder_f SET_OF_decode_ber;
der_type_encoder_f SET_OF_encode_der;
xer_type_decoder_f SET_OF_decode_xer;
xer_type_encoder_f SET_OF_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f SET_OF_decode_jer;
jer_type_encoder_f SET_OF_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
oer_type_decoder_f SET_OF_decode_oer;

/*
 * The memory that a list element which takes no bit of a message needs, in
 * units of ASN__ZERO_UNIT bytes (asn_internal.h).
 */
size_t asn__zero_elem_units(const asn_TYPE_descriptor_t *td);
oer_type_encoder_f SET_OF_encode_oer;
oer_type_encoder_f SEQUENCE_OF_encode_oer; /* Same without sorting; declared here as constr_SET_OF_oer.c defines it */
#ifndef ASN_DISABLE_OER_SUPPORT
/* Internal: write the components in the CANONICAL-OER order (X.696 31.8). */
ssize_t SET_OF__encode_oer_sorted(const asn_TYPE_member_t *elm,
                                  const asn_anonymous_set_ *list,
                                  asn_app_consume_bytes_f *cb, void *app_key);
#endif
per_type_decoder_f SET_OF_decode_uper;
per_type_encoder_f SET_OF_encode_uper;
per_type_decoder_f SET_OF_decode_aper;
per_type_encoder_f SET_OF_encode_aper;
asn_random_fill_f  SET_OF_random_fill;
/* For a SET OF whose element is an open type selected by a component of the
 * enclosing SEQUENCE (ATF_OPEN_TYPE element): that SEQUENCE's structure, as
 * the decoders of the SEQUENCE (or a copy made for the check and the JER
 * encoder) set it, else NULL. It is the generated member "_asn_outer" right
 * before the asn_struct_ctx_t. */
const void *SET_OF_outer(const asn_TYPE_descriptor_t *td, const void *sptr);
extern asn_TYPE_operation_t asn_OP_SET_OF;

#ifdef __cplusplus
}
#endif

#endif	/* CONSTR_SET_OF_H */
