/*-
 * Copyright (c) 2017-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_OPEN_TYPE_H
#define ASN_OPEN_TYPE_H

#include <asn_application.h>
#include <asn_ioc.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OPEN_TYPE_free CHOICE_free
#define OPEN_TYPE_print CHOICE_print
#define OPEN_TYPE_compare CHOICE_compare
#define OPEN_TYPE_constraint CHOICE_constraint
#define OPEN_TYPE_decode_ber NULL
#define OPEN_TYPE_encode_der CHOICE_encode_der
#define OPEN_TYPE_decode_xer NULL
#define OPEN_TYPE_decode_oer NULL
#define OPEN_TYPE_decode_uper NULL
#define OPEN_TYPE_decode_aper NULL

xer_type_encoder_f OPEN_TYPE_encode_xer;
extern asn_TYPE_operation_t asn_OP_OPEN_TYPE;

/*
 * What a link of a chain of structures (the _asn_outer members, X.682 10.10)
 * holds in its _asn_outer while the decoder of the structure with the
 * identifier decodes it for the first time (ATF_OUTER_LATE): the selectors
 * of the open types below then set asn_type_selector_result_t::late and the
 * open type decoders skip the value. Only its address is used.
 */
extern const char OPEN_TYPE_outer_late;

/*
 * A component relation with no UNIQUE field may select several rows of the
 * object set, with different types (X.682 10.19 "one or more selected
 * rows", 10.20). The selector of such a member gives the first one; this
 * gives the next one with a type at or after *row and moves *row past it,
 * presence_index 0 at the end.
 */
typedef asn_type_selector_result_t(asn_type_rows_f)(
    const asn_TYPE_descriptor_t *parent_type, const void *parent_structure,
    size_t *row);

/*
 * The ioc_key of such a member: a key without a set (see asn_table_key_t)
 * whose column is 1.
 */
typedef struct asn_type_rows_key_s {
    asn_table_key_t table;
    asn_type_rows_f *rows;
} asn_type_rows_key_t;

/* The rows function of an ioc_key, or 0 */
asn_type_rows_f *OPEN_TYPE_rows(const asn_ioc_key_t *key);

/*
 * Whether the alternative `present` of the member elm is the type of a row
 * that its component relation selects; `selected` is what its selector gave
 * for holder.
 */
int OPEN_TYPE_row_selected(const asn_TYPE_descriptor_t *td, const void *holder,
                           const asn_TYPE_member_t *elm,
                           asn_type_selector_result_t selected,
                           unsigned present);

/*
 * The DEFAULT "Type : Value" (X.681 14.6) of an open type member with a table
 * constraint: one entry for each alternative of the open type td which is of
 * that type and permits the value.
 */
typedef struct asn_open_type_default_s {
    unsigned present; /* 1-based index of the alternative */
    unsigned flags;   /* 1: a base 2 REAL is marked; 2: compare times */
    const char *xml;  /* the value, as the XER document <d>...</d> */
} asn_open_type_default_t;

/*
 * default_value_set of such a member. With *sptr NULL, the open type is made
 * with the first alternative of the table. Else its `present` says which
 * alternative to fill; returns 1 when the table has no such alternative.
 * Returns 0 when filled and -1 on failure.
 */
int OPEN_TYPE_default_set(const asn_TYPE_descriptor_t *td, void **sptr,
                          const asn_open_type_default_t *dflt, size_t count);
/* default_value_cmp: 0 if the value of sptr is the DEFAULT */
int OPEN_TYPE_default_cmp(const asn_TYPE_descriptor_t *td, const void *sptr,
                          const asn_open_type_default_t *dflt, size_t count);

/* One decoding of the value as the alternative `selected` says; strict:
 * PER padding bits have to be zero */
typedef asn_dec_rval_t(asn_open_type_try_f)(
    void *args, const asn_type_selector_result_t *selected, int strict);

/*
 * Decode the value of a member: of the types of the selected rows, in the
 * order of the objects, take the first which decodes completely and satisfies
 * the constraints, else the first which decodes. pd is what try_f reads, or 0.
 */
asn_dec_rval_t OPEN_TYPE_try_rows(const asn_codec_ctx_t *opt_codec_ctx,
                                  const asn_TYPE_descriptor_t *td,
                                  void *sptr, const void *holder,
                                  const asn_TYPE_member_t *elm, void **slot,
                                  struct asn_bit_data_s *pd,
                                  asn_open_type_try_f *try_f, void *args);

/*
 * Decode an Open Type which is potentially constraiend
 * by the other members of the parent structure.
 */
/*
 * Nonzero when the open type CHOICE td ends with the alternative that
 * keeps the value of an id its object set does not know
 * (asn1c -fopen-type-unknown, OPEN_TYPE_raw.h).
 */
int OPEN_TYPE_has_unknown(const asn_TYPE_descriptor_t *td);

/*
 * Whether the member takes a BER TLV of any tag: an open type without a tag of
 * its own (X.681 14.2 b: its tag is indeterminate), or an untagged CHOICE that
 * has such an open type as its only alternative. X.680 25.6 and 29.3 allow
 * them only where the position alone tells the component.
 */
int OPEN_TYPE_takes_any_tag(const asn_TYPE_member_t *elm);

asn_dec_rval_t OPEN_TYPE_ber_get(const asn_codec_ctx_t *opt_codec_ctx,
                                 const asn_TYPE_descriptor_t *parent_type,
                                 void *parent_structure,
                                 const asn_TYPE_member_t *element,
                                 const void *ptr, size_t size);

asn_dec_rval_t OPEN_TYPE_xer_get(const asn_codec_ctx_t *opt_codec_ctx,
                                 const asn_TYPE_descriptor_t *parent_type,
                                 void *parent_structure,
                                 const asn_TYPE_member_t *element,
                                 const void *ptr, size_t size);

/*
 * An open type that is the ELEMENT of a SET OF or SEQUENCE OF, selected by a
 * component of the enclosing SEQUENCE (X.682 10.10, the SET OF is no level):
 * as the getters above, but the open type structure is *elem (allocated when
 * NULL, released on failure), and the selector is called with `outer`, the
 * structure of that SEQUENCE, and td, the descriptor of the SET OF.
 */
asn_dec_rval_t OPEN_TYPE_ber_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                                      const asn_TYPE_descriptor_t *td,
                                      const void *outer,
                                      const asn_TYPE_member_t *element,
                                      void **elem, const void *ptr,
                                      size_t size);
/* wrapper: the name of the XML element around the value (OPEN_TYPE) */
asn_dec_rval_t OPEN_TYPE_xer_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                                      const asn_TYPE_descriptor_t *td,
                                      const void *outer,
                                      const asn_TYPE_member_t *element,
                                      void **elem, const char *wrapper,
                                      const void *ptr, size_t size);
/*
 * The further table constraints of the component elm (memb_ptr), if it has
 * any (X.682 10.21). `holder` is what the selectors of its component relations
 * take, NULL when that is not known (they are then not checked).
 */
int OPEN_TYPE_check_tables(const asn_TYPE_descriptor_t *td, const void *holder,
                           const asn_TYPE_member_t *elm, const void *memb_ptr,
                           asn_app_constraint_failed_f *ctfailcb,
                           void *app_key);
/*
 * Random filling: replace a value which the constraints of the types in a
 * further table constraint refuse. Returns -1 when it has to be filled again.
 */
int OPEN_TYPE_fit_row_value(struct asn_random_fill_ctx_s *ctx,
                            const asn_TYPE_descriptor_t *td,
                            const void *holder, const asn_TYPE_member_t *elm,
                            void *base);

/* The relation check of one element: 0 when it holds or cannot be checked
 * (no outer, an id that selects nothing); -1 when the id is absent
 * (X.682 10.18) or selects another alternative. */
int OPEN_TYPE_check_elem(const asn_TYPE_descriptor_t *td,
                         const void *outer,
                         const asn_TYPE_member_t *element, const void *elem,
                         asn_app_constraint_failed_f *ctfailcb, void *app_key);

#if !defined(ASN_DISABLE_JER_SUPPORT)
/*
 * JER: the value of an open type is the JER of the selected type, unwrapped.
 * The selector needs the identifier member to be decoded before it.
 */
#define OPEN_TYPE_decode_jer NULL
jer_type_encoder_f OPEN_TYPE_encode_jer;

asn_dec_rval_t OPEN_TYPE_jer_get(const asn_codec_ctx_t *opt_codec_ctx,
                                 const asn_TYPE_descriptor_t *parent_type,
                                 void *parent_structure,
                                 const asn_TYPE_member_t *element,
                                 const void *ptr, size_t size);

asn_dec_rval_t OPEN_TYPE_jer_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                                      const asn_TYPE_descriptor_t *td,
                                      const void *outer,
                                      const asn_TYPE_member_t *element,
                                      void **elem, const void *ptr,
                                      size_t size);

/* The check of one element before the JER encoder writes it: 0, or -1 when
 * the id selects no alternative or another one than the element holds. */
int OPEN_TYPE_jer_check_elem(const asn_TYPE_descriptor_t *td,
                             const void *outer,
                             const asn_TYPE_member_t *element,
                             const void *elem);

asn_enc_rval_t OPEN_TYPE_jer_put(const asn_TYPE_descriptor_t *parent_type,
                                 const void *parent_structure,
                                 const asn_TYPE_member_t *element, int ilevel,
                                 enum jer_encoder_flags_e flags,
                                 asn_app_consume_bytes_f *cb, void *app_key);
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */

#if !defined(ASN_DISABLE_OER_SUPPORT)
oer_type_encoder_f OPEN_TYPE_encode_oer;
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */

asn_dec_rval_t OPEN_TYPE_oer_get(const asn_codec_ctx_t *opt_codec_ctx,
                                 const asn_TYPE_descriptor_t *parent_type,
                                 void *parent_structure,
                                 asn_TYPE_member_t *element, const void *ptr,
                                 size_t size);

asn_dec_rval_t OPEN_TYPE_oer_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                                      const asn_TYPE_descriptor_t *td,
                                      const void *outer, asn_TYPE_member_t *element,
                                      void **elem, const void *ptr,
                                      size_t size);

asn_dec_rval_t OPEN_TYPE_uper_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                                       const asn_TYPE_descriptor_t *td,
                                       const void *outer,
                                       const asn_TYPE_member_t *element,
                                       void **elem, asn_per_data_t *pd);

asn_dec_rval_t OPEN_TYPE_aper_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                                       const asn_TYPE_descriptor_t *td,
                                       const void *outer,
                                       const asn_TYPE_member_t *element,
                                       void **elem, asn_per_data_t *pd);

asn_dec_rval_t OPEN_TYPE_uper_get(const asn_codec_ctx_t *opt_codec_ctx,
                                  const asn_TYPE_descriptor_t *parent_type,
                                  void *parent_structure,
                                  const asn_TYPE_member_t *element,
                                  asn_per_data_t *pd);

asn_dec_rval_t OPEN_TYPE_aper_get(const asn_codec_ctx_t *opt_codec_ctx,
                                  const asn_TYPE_descriptor_t *parent_type,
                                  void *parent_structure,
                                  const asn_TYPE_member_t *element,
                                  asn_per_data_t *pd);

asn_enc_rval_t OPEN_TYPE_encode_uper(
    const asn_TYPE_descriptor_t *type_descriptor,
    const asn_per_constraints_t *constraints, const void *struct_ptr,
    asn_per_outp_t *per_output);

asn_enc_rval_t OPEN_TYPE_encode_aper(
    const asn_TYPE_descriptor_t *type_descriptor,
    const asn_per_constraints_t *constraints, const void *struct_ptr,
    asn_per_outp_t *per_output);

#ifdef __cplusplus
}
#endif

#endif	/* ASN_OPEN_TYPE_H */
