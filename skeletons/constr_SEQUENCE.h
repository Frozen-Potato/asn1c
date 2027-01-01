/*-
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_CONSTR_SEQUENCE_H_
#define	_CONSTR_SEQUENCE_H_

#include <asn_application.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct asn_SEQUENCE_specifics_s {
	/*
	 * Target structure description.
	 */
	unsigned struct_size;	/* Size of the target structure. */
	unsigned ctx_offset;	/* Offset of the asn_struct_ctx_t member */

	/*
	 * Tags to members mapping table (sorted).
	 */
	const asn_TYPE_tag2member_t *tag2el;
	unsigned tag2el_count;

	/*
	 * Optional members of the extensions root (roms) or additions (aoms).
	 * Meaningful for PER.
	 */
	const int *oms;         /* Optional MemberS */
	unsigned roms_count;    /* Root optional members count */
	unsigned aoms_count;    /* Additions optional members count */

	/*
	 * Description of an extensions group.
	 * Root components are clustered at the beginning of the structure,
	 * whereas extensions are clustered at the end. -1 means not extensible.
	 */
	signed first_extension;       /* First extension addition */
} asn_SEQUENCE_specifics_t;

/*
 * A SEQUENCE type with an extension marker pair and root components after the
 * second marker (the trailing roots, X.680 25.1) has these specifics and the
 * asn_OP_SEQUENCE_TAIL operations. Its (elements) and (spec) are in the order
 * the PER and OER encodings have, where the trailing roots stand before the
 * extension additions (X.691 19.9 NOTE 2, X.696 16.1). The BER, DER and XER
 * order is the textual one (X.690 8.9.2; X.680 25.20), with the trailing
 * roots after the additions: (view_elements) lists the components in that
 * order, and (view) describes it (its (spec).first_extension is the first
 * addition, (tail_roots) the number of the trailing roots, and its
 * (view_elements) and (view) are NULL).
 */
typedef struct asn_SEQUENCE_tail_specifics_s {
	asn_SEQUENCE_specifics_t spec;
	struct asn_TYPE_member_s *view_elements;
	const struct asn_SEQUENCE_tail_specifics_s *view;
	unsigned tail_roots;
} asn_SEQUENCE_tail_specifics_t;


/*
 * A set specialized functions dealing with the SEQUENCE type.
 */
asn_struct_free_f SEQUENCE_free;
asn_struct_print_f SEQUENCE_print;
asn_struct_compare_f SEQUENCE_compare;
asn_constr_check_f SEQUENCE_constraint;
ber_type_decoder_f SEQUENCE_decode_ber;
der_type_encoder_f SEQUENCE_encode_der;
xer_type_decoder_f SEQUENCE_decode_xer;
xer_type_encoder_f SEQUENCE_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f SEQUENCE_decode_jer;
jer_type_encoder_f SEQUENCE_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
oer_type_decoder_f SEQUENCE_decode_oer;
oer_type_encoder_f SEQUENCE_encode_oer;
per_type_decoder_f SEQUENCE_decode_uper;
per_type_encoder_f SEQUENCE_encode_uper;
per_type_decoder_f SEQUENCE_decode_aper;
per_type_encoder_f SEQUENCE_encode_aper;
asn_random_fill_f  SEQUENCE_random_fill;
extern asn_TYPE_operation_t asn_OP_SEQUENCE;
extern asn_TYPE_operation_t asn_OP_SEQUENCE_TAIL;

/*
 * An extension addition group [[ ]] (a member flagged ATF_EXTENSION_GROUP,
 * whose type is a SEQUENCE) has no encoding of its own in BER, DER and XER:
 * its components are encoded as components of the SEQUENCE or SET holding
 * it (X.690 8.9.2, 8.11.2; X.693 25.2). These helpers serve the codecs of
 * both.
 */
/* The index of the group's component with the BER tag, or -1. */
ssize_t SEQUENCE_group_component_by_tag(const asn_TYPE_member_t *group,
                                        ber_tlv_tag_t tag);
/* BER-decode one component of the group (the one with the tag at ptr, or
 * the one being decoded when resuming) into the group's structure in st,
 * allocating it. An open type component that may precede the id that selects
 * its type is not decoded but skipped (more: nonzero when members follow the
 * group in the holder): *aside is set to its index plus one and the
 * consumed octets are its TLV, for SEQUENCE_group_open_get() to decode when
 * the holder is read (else *aside is 0). */
asn_dec_rval_t SEQUENCE_group_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                                         const asn_TYPE_member_t *group,
                                         void *st, const void *ptr,
                                         size_t size, int more,
                                         size_t *aside, int *redo);
/* As SEQUENCE_group_struct(), for a decoder that decodes the group for the
 * first time: if the group has ATF_OUTER_LATE (it leads to an open type whose
 * id may follow it), its structure holds OPEN_TYPE_outer_late as its holder
 * until the holder decodes the components again. */
void *SEQUENCE_group_struct_first(const asn_TYPE_member_t *group, void *st);
/* Whether component i of the group has to be decoded again (BER, XER): the
 * group has ATF_OUTER_LATE and the component ATF_OUTER_REF. A decoder sets
 * *aside to i plus one and *redo to 1 for it; SEQUENCE_group_late_redo()
 * decodes it again, from its TLV or element, when all the members are in. */
int SEQUENCE_group_redo_comp(const asn_TYPE_member_t *group, size_t i);
asn_dec_rval_t SEQUENCE_group_late_redo(const asn_codec_ctx_t *opt_codec_ctx,
                                        const asn_TYPE_member_t *group,
                                        void *st, size_t i, int xer,
                                        const void *ptr, size_t size);
/* Whether a decoder of the holder sets an open type component of the group
 * aside (see above): one that has a later component, or any when more; or has
 * a component to decode again (ATF_OUTER_LATE). */
int SEQUENCE_group_defers_open(const asn_TYPE_member_t *group, int more);
/* The number of members and group components of td: the most open types a
 * decoder can have set aside. */
size_t SEQUENCE_open_slots(const asn_TYPE_descriptor_t *td);
/* Decode the open type component i of the group of st that was set aside
 * (BER, or XER when xer is nonzero), from its TLV or element. */
asn_dec_rval_t SEQUENCE_group_open_get(const asn_codec_ctx_t *opt_codec_ctx,
                                       const asn_TYPE_member_t *group,
                                       void *st, size_t i, const void *ptr,
                                       size_t size, int xer);
/* Whether component i of the group was decoded into its structure gptr: it
 * may appear once. */
int SEQUENCE_group_component_isdone(const asn_TYPE_member_t *group,
                                    const void *gptr, size_t i);
/* The size of the XML element at buf (an open type to set aside), whose
 * tokenizer state is *state; 0 when more is needed, -1 if it is not one. */
ssize_t SEQUENCE_xer_span(const void *buf, size_t size, int *state);
/* The index of the group's component whose XER tag (opening or empty) is
 * the tag of tag_size bytes at tag_ptr, or -1. */
ssize_t SEQUENCE_group_component_xer(const asn_TYPE_member_t *group,
                                     const void *tag_ptr, size_t tag_size);
/* Random filling of a value field with a component relation which is an
 * alternative of a CHOICE or an element of a list (constr_SEQUENCE.c). */
int SEQUENCE_rel_value_set(const asn_TYPE_descriptor_t *td, const void *holder,
                           const asn_TYPE_member_t *elm, void *value);
/* Whether a component relation of the member elm needs its holder. */
int SEQUENCE_has_selector(const asn_TYPE_member_t *elm);
/* The component relation check of member elm (X.682 10.19, 10.20), shared
 * with SET_constraint(). 0 if it holds or cannot be checked. */
int SEQUENCE_check_relation(const asn_TYPE_descriptor_t *td, const void *sptr,
                            const asn_TYPE_member_t *elm, const void *memb_ptr,
                            asn_app_constraint_failed_f *ctfailcb,
                            void *app_key);
/* The group's structure in st, allocated if absent (NULL on failure). It
 * is told that st is its holder (SEQUENCE_group_set_outer). Only the
 * decoders write the pointer. */
void *SEQUENCE_group_struct(const asn_TYPE_member_t *group, void *st);
/* Tell the group's structure gptr that st holds it: for a group with a
 * component typed by a component outside the group (ATF_GROUP_OUTER; the
 * pointer is the generated member just before the group's asn_struct_ctx_t),
 * else nothing. gptr may be NULL. */
void SEQUENCE_group_set_outer(const asn_TYPE_member_t *group, void *gptr,
                              const void *st);
/* A shallow copy of the group's structure gptr that is told st holds it
 * (for the constraint check and the JER encoder, which hold const
 * structures); release it with FREEMEM(). NULL on failure. */
void *SEQUENCE_group_with_outer(const asn_TYPE_member_t *group,
                                const void *gptr, const void *st);
/*
 * Random fill: fill the alternative number presence (1-based) of the open
 * type elm into base, an allocated CHOICE struct, and make it present.
 * Returns 1 when done, 0 when it cannot be.
 */
int SEQUENCE_open_fill(asn_random_fill_ctx_t *ctx,
                       const asn_TYPE_descriptor_t *td, void *st,
                       const asn_TYPE_member_t *elm, size_t max_length);
int SEQUENCE_open_alt_fill(asn_random_fill_ctx_t *ctx,
                           const asn_TYPE_member_t *elm, void *base,
                           unsigned presence, size_t max_length);

/*
 * asn_random_fill_component() for a member of st that may carry ATF_OUTER_REF:
 * sets _asn_outer before each draw, also when the value is drawn again for an
 * inner constraint.
 */
asn_random_fill_result_t SEQUENCE_random_fill_component(
    asn_random_fill_ctx_t *ctx, const asn_TYPE_member_t *elm, void **memb_ptr2,
    const void *st, size_t max_length, int required);

/* A member with ATF_OUTER_REF (a SEQUENCE, SET, CHOICE, SET OF or SEQUENCE OF
 * on the way from an open type to the component that selects its type, X.682
 * 10.10): before the decoders of st (the structure that holds it) decode it,
 * make its structure exist (*memb_ptr2, the member or the pointer to it) and
 * tell it that st holds it (the generated member "_asn_outer" right before
 * its asn_struct_ctx_t). 0, or -1 on allocation failure. Any other member:
 * nothing. */
int SEQUENCE_outer_ref_set(const asn_TYPE_member_t *elm, void **memb_ptr2,
                           const void *st);
/* A member with ATF_OUTER_LATE, decoded the first time: put OPEN_TYPE_outer_late
 * in its _asn_outer (after SEQUENCE_outer_ref_set()), so that the open types
 * below it, whose id may follow it in st, are skipped. Any other member:
 * nothing. */
void SEQUENCE_outer_late_mark(const asn_TYPE_member_t *elm, void **memb_ptr2);
/* Before decoding such a member again, once all the members of st are in:
 * empty it (a pointer member is freed) and return the pointer to the pointer
 * to hand to its decoder after SEQUENCE_outer_ref_set(elm, ..., st). tmp is
 * the storage of the pointer of a member that is not a pointer. */
void **SEQUENCE_late_reset(const asn_TYPE_member_t *elm, void *st,
                           void **tmp);
/* Decode such a member of st again (BER, or XER when xer is nonzero) from its
 * encoding (ptr, size) that was decoded the first time, now that all the
 * members of st are in. */
asn_dec_rval_t SEQUENCE_late_redo(const asn_codec_ctx_t *opt_codec_ctx,
                                  const asn_TYPE_member_t *elm, void *st,
                                  int xer, const void *ptr, size_t size);
/* Whether td has a member with ATF_OUTER_LATE. */
int SEQUENCE_has_late(const asn_TYPE_descriptor_t *td);
/* A shallow copy of such a member's structure memb_ptr that is told st holds
 * it (for the constraint check and the JER encoder, which hold const
 * structures); release it with FREEMEM(). NULL on failure. */
void *SEQUENCE_outer_ref_copy(const asn_TYPE_member_t *elm,
                              const void *memb_ptr, const void *st);
/* Whether the group has such a component. */
int SEQUENCE_group_needs_outer(const asn_TYPE_member_t *group);
/* After decoding: whether every group of td present in st has all its
 * mandatory components (the decoders record each one they decode). */
int SEQUENCE_groups_complete(const asn_TYPE_descriptor_t *td, const void *st);
/*
 * Whether the value memb_ptr of the member elm of sptr is its DEFAULT, to be
 * left out by a canonical encoder. That of an open type is one only where the
 * component relation selects its type (X.680 25.12, X.682 10.20).
 */
int SEQUENCE_is_default(const asn_TYPE_descriptor_t *td, const void *sptr,
						const asn_TYPE_member_t *elm, const void *memb_ptr);

/*
 * Fill the absent member *memb_ptr2 of st with its DEFAULT; an open type only
 * where the component relation selects the type of the DEFAULT. -1 on failure.
 */
int SEQUENCE_fill_default(const asn_TYPE_descriptor_t *td, const void *st,
						  const asn_TYPE_member_t *elm, void **memb_ptr2);

/*
 * After the decoding of st: the absent open type members with a DEFAULT, in
 * [[ ]] groups too. Only now are all the referenced components known.
 */
int SEQUENCE_fill_open_defaults(const asn_TYPE_descriptor_t *td, void *st);

/*
 * The member memb_ptr of sptr as an encoder is given it: where the DEFAULT of
 * an open type in it is selected by a component of sptr, a copy which refers
 * to sptr, to be freed (*copy). NULL on failure.
 */
const void *SEQUENCE_encoded_member(const asn_TYPE_member_t *elm,
									const void *memb_ptr, const void *sptr,
									void **copy);

/* Whether an open type of td has a DEFAULT which decoders fill in */
#define	SEQUENCE_OPEN_DEFAULTS(td)                        \
	((td)->elements_count                             \
	 && ((td)->elements[0].flags & ATF_OPEN_DEFAULTS))

/* SEQUENCE_fill_open_defaults(), called only where there is something */
#define	SEQUENCE_FILL_OPEN(td, st) \
	(SEQUENCE_OPEN_DEFAULTS(td) && SEQUENCE_fill_open_defaults(td, st))

/*
 * SEQUENCE_encoded_member() for the other holders: memb_ptr itself, or a copy
 * (NULL on failure) to be released with SEQUENCE_OUTER_FREE(). No local whose
 * address is taken: lists call this for every element.
 */
const void *SEQUENCE_outer_member(const asn_TYPE_member_t *elm,
								  const void *memb_ptr, const void *sptr);
#ifdef	__GNUC__	/* only speed: such members are rare */
#define	SEQUENCE_OUTER(elm) \
	__builtin_expect(!!((elm)->flags & (ATF_OUTER_REF | ATF_GROUP_OUTER)), 0)
#define	SEQUENCE_OUTER_FN	__attribute__((noinline))	/* its stack, too */
#define	SEQUENCE_OUTER_TAIL	__inline__ __attribute__((always_inline))
#else
#define	SEQUENCE_OUTER(elm) ((elm)->flags & (ATF_OUTER_REF | ATF_GROUP_OUTER))
#define	SEQUENCE_OUTER_FN
#define	SEQUENCE_OUTER_TAIL
#endif
#define	SEQUENCE_OUTER_MEMBER(elm, memb_ptr, sptr)                    \
	(SEQUENCE_OUTER(elm)                                          \
		 ? SEQUENCE_outer_member(elm, memb_ptr, sptr)         \
		 : (const void *)(memb_ptr))
#define	SEQUENCE_OUTER_FREE(memb) FREEMEM((void *)(uintptr_t)(memb))

/* SEQUENCE_encoded_member(), which only such a member can need */
#define	SEQUENCE_ENCODED(elm, memb_ptr, sptr, copy)                   \
	(((elm)->flags & (ATF_OUTER_REF | ATF_GROUP_OUTER))           \
		 ? SEQUENCE_encoded_member(elm, memb_ptr, sptr, copy) \
		 : (*(copy) = 0, (const void *)(memb_ptr)))

/* SEQUENCE_is_default(), asked only of a member which has a DEFAULT */
#define	SEQUENCE_IS_DEFAULT(td, sptr, elm, memb_ptr) \
	((elm)->default_value_cmp                    \
	 && SEQUENCE_is_default(td, sptr, elm, memb_ptr))

/* Whether the member elm of a SEQUENCE or SET, whose value is memb_ptr (not
 * NULL), is equal to its DEFAULT, or is a [[ ]] group all of whose components
 * are OPTIONAL or DEFAULT and absent or equal to their DEFAULT: such a value
 * is encoded as an absent one (X.696 16.5.3, 31.9, X.691 19.5, 19.9). */
int SEQUENCE_member_is_default(const asn_TYPE_descriptor_t *td,
							   const void *sptr,
							   const asn_TYPE_member_t *elm,
                               const void *memb_ptr);
/* 0 where the absent member elm is equal to memb (X.680 25.12), else -1 */
int SEQUENCE_compare_absent(const asn_TYPE_descriptor_t *td, const void *sptr,
							const asn_TYPE_member_t *elm, const void *memb);
/* The random fill of the members of a SEQUENCE or SET structure; an open
 * type member is filled with the type its id component selects, or left
 * absent when it is OPTIONAL. */
asn_random_fill_result_t SEQUENCE_random_fill_members(
    asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td, void *st,
    size_t max_length);
/* The same when the extension additions are the members [first, end). */
asn_random_fill_result_t SEQUENCE_random_fill_versions(
    asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td, void *st,
    size_t max_length, size_t first, size_t end);
/* Record that component i of the group's structure gptr was decoded. */
void SEQUENCE_group_component_done(const asn_TYPE_member_t *group,
                                   void *gptr, size_t i);
/* XER-encode the components of the group at the level of its holder. */
asn_enc_rval_t SEQUENCE_group_encode_xer(const asn_TYPE_member_t *group,
                                         const void *gptr, const void *st,
                                         int ilevel,
                                         enum xer_encoder_flags_e flags,
                                         asn_app_consume_bytes_f *cb,
                                         void *app_key);

#ifdef __cplusplus
}
#endif

#endif	/* _CONSTR_SEQUENCE_H_ */
