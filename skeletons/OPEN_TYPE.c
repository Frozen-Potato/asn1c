/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <OPEN_TYPE.h>
#include <asn_ioc.h>
#include <constr_CHOICE.h>
#include <constr_SEQUENCE.h>
#include <per_opentype.h>
#include <asn_random_fill.h>
#include <errno.h>
#include <xer_decoder.h>

asn_TYPE_operation_t asn_OP_OPEN_TYPE = {
	OPEN_TYPE_free,
	OPEN_TYPE_print,
	OPEN_TYPE_compare,
	OPEN_TYPE_decode_ber,
	OPEN_TYPE_encode_der,
	OPEN_TYPE_decode_xer,
	OPEN_TYPE_encode_xer,
#ifdef ASN_DISABLE_OER_SUPPORT
 	0, 0,	/* No OER support, use "-gen-OER" to enable */
#else
	OPEN_TYPE_decode_oer,
	OPEN_TYPE_encode_oer,
#endif
#ifdef ASN_DISABLE_PER_SUPPORT
	0, 0, 0, 0,
#else
	OPEN_TYPE_decode_uper,
	OPEN_TYPE_encode_uper,
	OPEN_TYPE_decode_aper,
	OPEN_TYPE_encode_aper,
#endif
	0,  /* Random fill is not supported for open type */
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	OPEN_TYPE_decode_jer,
	OPEN_TYPE_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	0,	/* default_cmp */
	0,	/* jer_produces_null */
	OPEN_TYPE_encode_der
};

const char OPEN_TYPE_outer_late = 0;

int
OPEN_TYPE_has_unknown(const asn_TYPE_descriptor_t *td) {
	const asn_TYPE_member_t *last;
	if(!td || !td->elements_count) return 0;
	last = &td->elements[td->elements_count - 1];
	/* by name: OPEN_TYPE.c does not depend on OPEN_TYPE_raw.c */
	return last->type && last->type->name
	       && strcmp(last->type->name, "OPEN_TYPE_raw") == 0;
}

int
OPEN_TYPE_takes_any_tag(const asn_TYPE_member_t *elm) {
	int depth;
	for(depth = 0; depth < 100; depth++) {
		if(elm->tag != (ber_tlv_tag_t)-1 || elm->tag_mode) return 0;
		if(elm->flags & ATF_OPEN_TYPE) return 1;
		if(!elm->type || elm->type->op != &asn_OP_CHOICE
		   || elm->type->elements_count != 1)
			return 0;
		elm = &elm->type->elements[0];
	}
	return 0;
}

#undef  ADVANCE
#define ADVANCE(num_bytes)               \
    do {                                 \
        size_t num = num_bytes;          \
        ptr = ((const char *)ptr) + num; \
        size -= num;                     \
        consumed_myself += num;          \
    } while(0)

/*
 * The member holding the open type value: inline, or (OPTIONAL) a pointer to
 * it, allocated when absent. NULL if the allocation failed.
 */
static void **
open_type_member(const asn_TYPE_member_t *elm, void *sptr, void **memb_ptr,
                 void **slot) {
    if(slot) {
        /* The element of a SET OF / SEQUENCE OF: the caller's pointer */
        if(!*slot) {
            const asn_CHOICE_specifics_t *specs =
                (const asn_CHOICE_specifics_t *)elm->type->specifics;
            asn__struct_new(slot, specs->struct_size);
            if(!*slot) return NULL;
        }
        return slot;
    }
    if(elm->flags & ATF_POINTER) {
        void **pp = (void **)((char *)sptr + elm->memb_offset);
        if(!*pp) {
            const asn_CHOICE_specifics_t *specs =
                (const asn_CHOICE_specifics_t *)elm->type->specifics;
            asn__struct_new(pp, specs->struct_size);
            if(!*pp) return NULL;
        }
        return pp;
    }
    *memb_ptr = (char *)sptr + elm->memb_offset;
    return memb_ptr;
}

/*
 * Where the decoder of the selected alternative stores its value: the
 * alternative of the generated CHOICE is embedded (the decoder gets the
 * address of its storage) or, ATF_POINTER, a pointer to the value, which the
 * decoder allocates (the address of the pointer member). As constr_CHOICE.c
 * does it with memb_ptr and memb_ptr2.
 */
static void **
open_type_inner(const asn_TYPE_member_t *ielm, void *choice, void **tmp) {
    if(ielm->flags & ATF_POINTER) {
        return (void **)((char *)choice + ielm->memb_offset);
    }
    *tmp = (char *)choice + ielm->memb_offset;
    return tmp;
}

/* The value of a failed decoding of an alternative is dropped: an embedded
 * one is emptied, the one that a pointer holds is freed. */
static void
open_type_reset_inner(const asn_TYPE_member_t *ielm,
                      const asn_TYPE_descriptor_t *inner_td,
                      void **inner_ptr2) {
    if(!*inner_ptr2) return;
    if(ielm->flags & ATF_POINTER) {
        ASN_STRUCT_FREE(*inner_td, *inner_ptr2);
        *inner_ptr2 = NULL;
    } else {
        ASN_STRUCT_RESET(*inner_td, *inner_ptr2);
    }
}

/* A failed decoding: the inner value is dropped, and the structure of a
 * pointer member with it. */
static void
open_type_discard(const asn_TYPE_member_t *elm, const asn_TYPE_member_t *ielm,
                  void **memb_ptr2, const asn_TYPE_descriptor_t *inner_td,
                  void **inner_ptr2, int is_slot) {
    if(!*memb_ptr2) return;
    open_type_reset_inner(ielm, inner_td, inner_ptr2);
    if(is_slot || (elm->flags & ATF_POINTER)) {
        FREEMEM(*memb_ptr2);
        *memb_ptr2 = NULL;
    }
}

/*
 * The type the identifier selects. selptr is the structure with the
 * identifier, or OPEN_TYPE_outer_late: the element of a list that its holder
 * decodes the first time (ATF_OUTER_LATE), whose identifier may follow.
 */
static asn_type_selector_result_t
open_type_select(const asn_TYPE_member_t *elm,
                 const asn_TYPE_descriptor_t *td, const void *selptr) {
    asn_type_selector_result_t r = {0, 0, 0, 0, 0, 0};
    if(selptr == (const void *)&OPEN_TYPE_outer_late) {
        r.late = 1;
        return r;
    }
    return elm->type_selector(td, selptr);
}

asn_type_rows_f *
OPEN_TYPE_rows(const asn_ioc_key_t *key) {
    if(!key || key->set || key->column != 1) return 0;
    return ((const asn_type_rows_key_t *)(const void *)key)->rows;
}

int
OPEN_TYPE_row_selected(const asn_TYPE_descriptor_t *td, const void *holder,
                       const asn_TYPE_member_t *elm,
                       asn_type_selector_result_t selected, unsigned present) {
    asn_type_rows_f *rows =
        OPEN_TYPE_rows(elm->encoding_constraints.ioc_key);
    size_t row = 0;

    if(present == selected.presence_index) return 1;
    if(!rows || !present) return 0;
    for(;;) {
        selected = rows(td, holder, &row);
        if(!selected.presence_index) return 0;
        if(selected.presence_index == present) return 1;
    }
}

/* Free what a decoding left in the member */
static void
open_type_drop(const asn_TYPE_member_t *elm, void *sptr, void **slot) {
    void **pp = slot;

    if(!pp && (elm->flags & ATF_POINTER))
        pp = (void **)((char *)sptr + elm->memb_offset);
    if(!pp) {
        ASN_STRUCT_RESET(*elm->type, (char *)sptr + elm->memb_offset);
    } else if(*pp) {
        ASN_STRUCT_FREE(*elm->type, *pp);
        *pp = NULL;
    }
}

/* Whether a row before the one `row` follows has the alternative too */
static int
open_type_tried(asn_type_rows_f *rows, const asn_TYPE_descriptor_t *td,
                const void *holder, unsigned presence, size_t row) {
    size_t next = 0;

    for(;;) {
        unsigned p = rows(td, holder, &next).presence_index;
        if(!p || next >= row) return 0;
        if(p == presence) return 1;
    }
}

static int
open_type_row_keeps(const asn_table_check_t *tc, const asn_TYPE_descriptor_t *td,
                    const void *holder, const asn_TYPE_member_t *elm,
                    asn_type_selector_result_t first, unsigned row) {
    unsigned alternatives = tc->alternatives & ~ASN_TABLE_OTHER;
    unsigned alt;

    if(!row || row > tc->rows) return 1;
    if(tc->allowed[alternatives * tc->rows + row - 1]) return 1;
    /* a listed type which the identifier does not select */
    for(alt = 1; alt <= alternatives; alt++)
        if(tc->allowed[(alt - 1) * tc->rows + row - 1]
           && !OPEN_TYPE_row_selected(td, holder, elm, first, alt))
            return 1;
    return 0;
}

/*
 * Whether the further table constraint may permit the <T>_PR_unknown value of
 * a known identifier: it has a type which none of the listed types selected by
 * the identifier is (the value itself cannot be compared). An unknown
 * identifier, and what is not known here, limit nothing.
 */
static int
open_type_keeps(const asn_table_check_t *tc, const asn_TYPE_descriptor_t *td,
                const void *holder, const asn_TYPE_member_t *elm) {
    asn_type_selector_result_t first, selected = {0, 0, 0, 0, 0, 0};
    unsigned row = 1;

    if(!(tc->alternatives & ASN_TABLE_OTHER) || !holder || !elm->type_selector
       || !OPEN_TYPE_has_unknown(elm->type))
        return 1;
    first = elm->type_selector(td, holder);
    if(!first.presence_index
       || first.presence_index >= elm->type->elements_count)
        return 1;
    if(tc->selector) {
        selected = tc->selector(td, holder);
        if(selected.id_absent || selected.late
           || selected.value_cmp == asn_any_permitted_value)
            return 1;
        if(selected.value_cmp == asn_no_permitted_value) return 0;
        row = selected.presence_index;
    }
    if(open_type_row_keeps(tc, td, holder, elm, first, row)) return 1;
    if(tc->selector && OPEN_TYPE_rows(tc->key)) {
        asn_type_rows_f *rows = OPEN_TYPE_rows(tc->key);
        size_t next = 0;
        while((row = rows(td, holder, &next).presence_index))
            if(open_type_row_keeps(tc, td, holder, elm, first, row)) return 1;
    }
    return 0;
}

/* Whether the further table constraints may permit a value kept as received */
static int
open_type_may_keep(const asn_TYPE_descriptor_t *td, const void *holder,
                   const asn_TYPE_member_t *elm) {
    const asn_table_check_t *tc =
        asn_table_checks(elm->encoding_constraints.ioc_key);

    for(; tc && (tc->selector || tc->allowed); tc++)
        if(!open_type_keeps(tc, td, holder, elm)) return 0;
    return 1;
}

/* Whether the decoded value satisfies what can be checked of it here */
static int
open_type_fits(const asn_TYPE_descriptor_t *td, const void *sptr,
               const void *holder, const asn_TYPE_member_t *elm,
               void *const *slot) {
    const void *value = slot ? *slot : (const char *)sptr + elm->memb_offset;

    if(!slot && (elm->flags & ATF_POINTER))
        value = *(void *const *)value;
    if(elm->type->encoding_constraints.general_constraints
       && elm->type->encoding_constraints.general_constraints(elm->type, value,
                                                             0, 0))
        return 0;
    return !OPEN_TYPE_check_tables(td, holder, elm, value, 0, 0);
}

asn_dec_rval_t
OPEN_TYPE_try_rows(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const void *holder, const asn_TYPE_member_t *elm,
                   void **slot, struct asn_bit_data_s *pd,
                   asn_open_type_try_f *try_f, void *args) {
    asn_type_rows_f *rows =
        OPEN_TYPE_rows(elm->encoding_constraints.ioc_key);
    asn_type_selector_result_t first, selected;
    asn_type_selector_result_t decoded = {0, 0, 0, 0, 0, 0};
    asn_type_selector_result_t unlisted = {0, 0, 0, 0, 0, 0};
    asn_dec_rval_t rv, failed = {RC_FAIL, 0};
#ifndef ASN_DISABLE_PER_SUPPORT
    asn_per_data_t start;
    asn_dec_diag_t diag;
#endif
    size_t row;
    unsigned tried = 0;
    int strict;

    if(!rows || !(elm->flags & ATF_OPEN_TYPE) || !elm->type_selector
       || holder == (const void *)&OPEN_TYPE_outer_late)
        return try_f(args, NULL, 0);
    first = elm->type_selector(td, holder);
    if(!first.presence_index || first.late) return try_f(args, NULL, 0);

#ifndef ASN_DISABLE_PER_SUPPORT
    if(pd) start = *pd;
    if(opt_codec_ctx && opt_codec_ctx->diag) diag = *opt_codec_ctx->diag;
#else
    (void)opt_codec_ctx;
#endif

    /* PER: rows which use the padding bits come after all the others */
    for(strict = pd != 0; ; strict = 0) {
        selected = first;
        row = 0;
        for(;;) {
#ifndef ASN_DISABLE_PER_SUPPORT
            if(pd) *pd = start;
#endif
            rv = try_f(args, &selected, strict);
            if(rv.code == RC_OK) {
                if(open_type_fits(td, sptr, holder, elm, slot)) goto accept;
                if(!decoded.presence_index) decoded = selected;
            } else if(rv.code == RC_WMORE) {
                /* No row is decided before there is more: nothing is kept
                 * and all of the value is read again */
                open_type_drop(elm, sptr, slot);
                return rv;
            } else if(!tried) {
                failed = rv;
            }
            open_type_drop(elm, sptr, slot);
            tried = 1;
            /* the next alternative which was not tried */
            do {
                selected = rows(td, holder, &row);
                /* <T>_PR_unknown (an extensible linked set, X.681 12.5,
                 * 12.9) is only for a value no listed type decodes */
                if(selected.presence_index == elm->type->elements_count
                   && !selected.type_descriptor->tags_count
                   && OPEN_TYPE_has_unknown(elm->type)) {
                    unlisted = selected;
                    selected.presence_index = 0;
                    break;
                }
            } while(selected.presence_index
                    && (selected.presence_index == first.presence_index
                        || open_type_tried(rows, td, holder,
                                           selected.presence_index, row)));
            if(!selected.presence_index) break;
        }
        if(decoded.presence_index || !strict) break;
    }

    if(!decoded.presence_index) {
        /* nor for one which a further table constraint excludes */
        if(!unlisted.presence_index || !open_type_may_keep(td, holder, elm))
            return failed;
#ifndef ASN_DISABLE_PER_SUPPORT
        if(pd) *pd = start;
#endif
        rv = try_f(args, &unlisted, 0);
        if(rv.code == RC_OK) goto accept;
        open_type_drop(elm, sptr, slot);
        return rv.code == RC_WMORE ? rv : failed;
    }
#ifndef ASN_DISABLE_PER_SUPPORT
    if(pd) *pd = start;
#endif
    rv = try_f(args, &decoded, pd != 0 && strict);
accept:
#ifndef ASN_DISABLE_PER_SUPPORT
    /* what an alternative that was not taken recorded is no failure */
    if(tried && rv.code == RC_OK && opt_codec_ctx && opt_codec_ctx->diag)
        *opt_codec_ctx->diag = diag;
#endif
    return rv;
}

/*
 * Decode the value of the selected alternative. An alternative whose type is
 * written with a tag in the object (TYPE [5] INTEGER) has that tag in the
 * member of the table (tag, tag_mode), not in its type descriptor, and the
 * decoder of the type does not compare it: do that here. The open type itself
 * may have tags too, always explicit ones (X.680 31.2.7 c): the outermost is
 * in the member (elm), any others in the descriptor of the open type. Take
 * them off first (n of them are off already), as a decoder can be told of one
 * tag only.
 */
static asn_dec_rval_t
open_type_ber_value(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_member_t *elm, const asn_TYPE_member_t *ielm,
                    const asn_TYPE_descriptor_t *type, void **inner_ptr2,
                    const void *ptr, size_t size, unsigned n) {
    asn_dec_rval_t rv = {RC_FAIL, 0};
    ber_tlv_tag_t tlv_tag;
    ber_tlv_len_t tlv_len = 0;
    ssize_t tag_len, len_len = 0;
    size_t outer = 0;    /* Octets of the tag and length taken off here */
    int limited = 0;     /* size is the length told by the outer TLV */
    unsigned tags = elm->tag_mode
        ? 1 + (unsigned)elm->type->tags_count : 0;

    if(ielm->tag_mode == 0 && tags <= 1)
        return type->op->ber_decoder(opt_codec_ctx, type, inner_ptr2, ptr,
                                     size, elm->tag_mode);

    if(n < tags) {
        ber_tlv_tag_t tag = n ? elm->type->tags[n - 1] : elm->tag;
        tag_len = ber_fetch_tag(ptr, size, &tlv_tag);
        if(tag_len > 0) {
            if(tlv_tag != tag || !BER_TLV_CONSTRUCTED(ptr)) return rv;
            len_len = ber_fetch_length(1, (const char *)ptr + tag_len,
                                       size - (size_t)tag_len, &tlv_len);
        }
        if(tag_len < 0 || len_len < 0) return rv;
        if(tag_len == 0 || len_len == 0) {
            rv.code = RC_WMORE;
            return rv;
        }
        outer = (size_t)(tag_len + len_len);
        ptr = (const char *)ptr + outer;
        size -= outer;
        if(tlv_len >= 0 && (size_t)tlv_len <= size) {
            size = (size_t)tlv_len;
            limited = 1;
        }
        rv = open_type_ber_value(opt_codec_ctx, elm, ielm, type, inner_ptr2,
                                 ptr, size, n + 1);
    } else if(ielm->tag_mode == 0) {
        return type->op->ber_decoder(opt_codec_ctx, type, inner_ptr2, ptr,
                                     size, 0);
    } else {
        tag_len = ber_fetch_tag(ptr, size, &tlv_tag);
        if(tag_len > 0 && tlv_tag != ielm->tag) return rv;
        if(tag_len < 0) return rv;
        if(tag_len == 0) {
            rv.code = RC_WMORE;
            return rv;
        }
        return type->op->ber_decoder(opt_codec_ctx, type, inner_ptr2, ptr,
                                     size, ielm->tag_mode);
    }

    if(rv.code == RC_WMORE && limited) rv.code = RC_FAIL;
    if(rv.code != RC_OK) {
        rv.consumed = 0;
        return rv;
    }
    if(tlv_len >= 0) {
        /* The value fills the TLV of the tag */
        if(rv.consumed != (size_t)tlv_len) rv.code = RC_FAIL;
    } else {
        ssize_t eoc_len = ber_skip_eocs((const char *)ptr + rv.consumed,
                                        size - rv.consumed, 1);
        if(eoc_len < 0) rv.code = RC_FAIL;
        else if(eoc_len == 0) rv.code = RC_WMORE;
        else rv.consumed += (size_t)eoc_len;
    }
    rv.consumed = rv.code == RC_OK ? outer + rv.consumed : 0;
    return rv;
}

static asn_dec_rval_t
open_type_ber_get(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td, void *sptr,
                  const void *selptr, const asn_TYPE_member_t *elm,
                  void **slot, const void *ptr, size_t size,
                  const asn_type_selector_result_t *forced) {
    size_t consumed_myself = 0;
    asn_type_selector_result_t selected;
    void *memb_ptr;   /* Pointer to the member */
    void **memb_ptr2; /* Pointer to that pointer */
    void *inner_value = NULL;
    void **inner_ptr2;
    const asn_TYPE_member_t *ielm;
    asn_dec_rval_t rv;

    if(!(elm->flags & ATF_OPEN_TYPE)) {
        ASN__DECODE_FAILED;
    }

    if(!elm->type_selector) {
        ASN_DEBUG("Type selector is not defined for Open Type %s->%s->%s",
                  td->name, elm->name, elm->type->name);
        ASN__DECODE_FAILED;
    }

    selected = forced ? *forced : open_type_select(elm, td, selptr);
    if(selected.late) {
        /* The id may follow: skip the value, it is decoded again later */
        ssize_t tag_len, skip;
        ber_tlv_tag_t tlv_tag;
        if(slot && !open_type_member(elm, sptr, &memb_ptr, slot)) {
            ASN__DECODE_FAILED;
        }
        tag_len = ber_fetch_tag(ptr, size, &tlv_tag);
        if(tag_len == 0) {
            ASN__DECODE_STARVED;
        } else if(tag_len < 0) {
            ASN__DECODE_FAILED;
        }
        skip = ber_skip_length(opt_codec_ctx, BER_TLV_CONSTRUCTED(ptr),
                               (const char *)ptr + tag_len,
                               size - (size_t)tag_len);
        if(skip == 0) {
            ASN__DECODE_STARVED;
        } else if(skip < 0) {
            ASN__DECODE_FAILED;
        }
        rv.code = RC_OK;
        rv.consumed = (size_t)(tag_len + skip);
        return rv;
    }
    if(!selected.presence_index) {
        ASN__DECODE_FAILED;
    }

    /* Fetch the pointer to this member (an OPTIONAL member is a pointer,
     * allocated here when absent) */
    memb_ptr2 = open_type_member(elm, sptr, &memb_ptr, slot);
    if(!memb_ptr2) {
        ASN__DECODE_FAILED;
    }
    if(*memb_ptr2 != NULL) {
        /* Make sure we reset the structure first before encoding */
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2, 0) != 0) {
            ASN__DECODE_FAILED;
        }
    }

    ielm = &elm->type->elements[selected.presence_index - 1];
    inner_ptr2 = open_type_inner(ielm, *memb_ptr2, &inner_value);

    ASN_DEBUG("presence %d\n", selected.presence_index);

    rv = open_type_ber_value(opt_codec_ctx, elm, ielm, selected.type_descriptor,
                             inner_ptr2, ptr, size, 0);
    ADVANCE(rv.consumed);
    rv.consumed = 0;
    switch(rv.code) {
    case RC_OK:
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2,
                                       selected.presence_index)
           == 0) {
            rv.code = RC_OK;
            rv.consumed = consumed_myself;
            return rv;
        } else {
            /* Oh, now a full-blown failure failure */
        }
        /* Fall through */
    case RC_FAIL:
        rv.consumed = consumed_myself;
        /* Fall through */
    case RC_WMORE:
        break;
    }

    open_type_discard(elm, ielm, memb_ptr2, selected.type_descriptor,
                      inner_ptr2, slot != NULL);
    return rv;
}

static asn_dec_rval_t
open_type_xer_get(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td, void *sptr,
                  const void *selptr, const asn_TYPE_member_t *elm,
                  void **slot, const char *wname, const void *ptr,
                  size_t size,
                  const asn_type_selector_result_t *forced) {
    size_t consumed_myself = 0;
    asn_type_selector_result_t selected;
    void *memb_ptr;   /* Pointer to the member */
    void **memb_ptr2; /* Pointer to that pointer */
    void *inner_value = NULL;
    void **inner_ptr2;
    const asn_TYPE_member_t *ielm;
    asn_dec_rval_t rv;

    int xer_context = 0;
    ssize_t ch_size;
    pxer_chunk_type_e ch_type;

    if(!(elm->flags & ATF_OPEN_TYPE)) {
        ASN__DECODE_FAILED;
    }

    if(!elm->type_selector) {
        ASN_DEBUG("Type selector is not defined for Open Type %s->%s->%s",
                  td->name, elm->name, elm->type->name);
        ASN__DECODE_FAILED;
    }

    selected = forced ? *forced : open_type_select(elm, td, selptr);
    if(selected.late) {
        /* The id may follow: skip the element, it is decoded again later */
        ssize_t span;
        if(slot && !open_type_member(elm, sptr, &memb_ptr, slot)) {
            ASN__DECODE_FAILED;
        }
        span = SEQUENCE_xer_span(ptr, size, &xer_context);
        if(span < 0) {
            ASN__DECODE_FAILED;
        } else if(span == 0) {
            ASN__DECODE_STARVED;
        }
        rv.code = RC_OK;
        rv.consumed = (size_t)span;
        return rv;
    }
    if(!selected.presence_index) {
        ASN__DECODE_FAILED;
    }

    /* Fetch the pointer to this member (an OPTIONAL member is a pointer,
     * allocated here when absent) */
    memb_ptr2 = open_type_member(elm, sptr, &memb_ptr, slot);
    if(!memb_ptr2) {
        ASN__DECODE_FAILED;
    }
    if(*memb_ptr2 != NULL) {
        /* Make sure we reset the structure first before encoding */
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2, 0)
           != 0) {
            ASN__DECODE_FAILED;
        }
    }

    /*
     * Confirm wrapper.
     */
    for(;;) {
        ch_size = xer_next_token(&xer_context, ptr, size, &ch_type);
        if(ch_size < 0) {
            ASN__DECODE_FAILED;
        } else {
            switch(ch_type) {
            case PXER_WMORE:
                ASN__DECODE_STARVED;
            case PXER_COMMENT:
            case PXER_TEXT:
                ADVANCE(ch_size);
                continue;
            case PXER_TAG:
                break;
            }
            break;
        }
    }

    /*
     * Wrapper value confirmed.
     */
    switch(xer_check_tag(ptr, ch_size, wname)) {
    case XCT_OPENING:
        ADVANCE(ch_size);
        break;
    case XCT_BROKEN:
    default:
        ASN__DECODE_FAILED;
    }

    ielm = &elm->type->elements[selected.presence_index - 1];
    inner_ptr2 = open_type_inner(ielm, *memb_ptr2, &inner_value);

    {
        const asn_TYPE_member_t *melm =
            &elm->type->elements[selected.presence_index - 1];
        rv = selected.type_descriptor->op->xer_decoder(
            opt_codec_ctx, selected.type_descriptor, inner_ptr2, NULL, ptr,
            size);
        if(rv.code == RC_FAIL && melm->name
           && (!selected.type_descriptor->xml_tag
               || strcmp(melm->name, selected.type_descriptor->xml_tag) != 0)) {
            open_type_reset_inner(ielm, selected.type_descriptor,
                                  inner_ptr2);
            rv = selected.type_descriptor->op->xer_decoder(
                opt_codec_ctx, selected.type_descriptor, inner_ptr2,
                melm->name, ptr, size);
        }
    }
    ADVANCE(rv.consumed);
    rv.consumed = 0;
    switch(rv.code) {
    case RC_OK:
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2,
                                       selected.presence_index)
           == 0) {
            break;
        } else {
            rv.code = RC_FAIL;
        }
        /* Fall through */
    case RC_FAIL:
        /* Point to a best position where failure occurred */
        rv.consumed = consumed_myself;
        /* Fall through */
    case RC_WMORE:
        /* Wrt. rv.consumed==0:
         * In case a genuine RC_WMORE, the whole Open Type decoding
         * will have to be restarted.
         */
        open_type_discard(elm, ielm, memb_ptr2, selected.type_descriptor,
                      inner_ptr2, slot != NULL);
        return rv;
    }

    /*
     * Finalize wrapper.
     */
    for(;;) {
        ch_size = xer_next_token(&xer_context, ptr, size, &ch_type);
        if(ch_size < 0) {
            ASN__DECODE_FAILED;
        } else {
            switch(ch_type) {
            case PXER_WMORE:
                ASN__DECODE_STARVED;
            case PXER_COMMENT:
            case PXER_TEXT:
                ADVANCE(ch_size);
                continue;
            case PXER_TAG:
                break;
            }
            break;
        }
    }

    /*
     * Wrapper value confirmed.
     */
    switch(xer_check_tag(ptr, ch_size, wname)) {
    case XCT_CLOSING:
        ADVANCE(ch_size);
        break;
    case XCT_BROKEN:
    default:
        ASN__DECODE_FAILED;
    }

    rv.consumed += consumed_myself;

    return rv;
}


asn_enc_rval_t
OPEN_TYPE_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                     int ilevel, enum xer_encoder_flags_e flags,
                     asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};
    asn_enc_rval_t tmper;
    const asn_TYPE_member_t *elm;
    const void *memb_ptr;
    const char *name;
    unsigned present;

    if(!sptr) ASN__ENCODE_FAILED;
    present = CHOICE_variant_get_presence(td, sptr);
    if(present == 0 || present > td->elements_count) ASN__ENCODE_FAILED;
    elm = &td->elements[present - 1];
    /* The element of an unknown value is written as it was received */
    if(present == td->elements_count
       && strcmp(elm->type->name, "OPEN_TYPE_raw") == 0)
        return CHOICE_encode_xer(td, sptr, ilevel, flags, cb, app_key);
    if(elm->flags & ATF_POINTER) {
        memb_ptr =
            *(const void *const *)((const char *)sptr + elm->memb_offset);
        if(!memb_ptr) ASN__ENCODE_FAILED;
    } else {
        memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
    }

    /* The XML element of an open type value is named after its type (X.681
     * 14.12), which is the XML tag of its descriptor: the member's name may
     * have been made unique for C (S_2) */
    name = elm->type->xml_tag && *elm->type->xml_tag ? elm->type->xml_tag
                                                     : elm->name;
    if(!(flags & XER_F_CANONICAL)) ASN__TEXT_INDENT(1, ilevel);
    tmper = xer_encode_element(td, sptr, name, elm->type, memb_ptr,
                               ilevel + 1, flags, cb, app_key);
    if(tmper.encoded == -1) return tmper;
    er.encoded += tmper.encoded;
    if(!(flags & XER_F_CANONICAL)) ASN__TEXT_INDENT(1, ilevel - 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

/* The arguments of one decoding, for OPEN_TYPE_try_rows() */
struct open_type_args {
    const asn_codec_ctx_t *ctx;
    const asn_TYPE_descriptor_t *td;
    void *sptr;
    const void *selptr;
    const asn_TYPE_member_t *elm;
    void **slot;
    const char *wname;
    const void *ptr;
    size_t size;
};

static asn_dec_rval_t
open_type_ber_try(void *args, const asn_type_selector_result_t *selected,
                  int strict) {
    struct open_type_args *a = args;
    (void)strict;
    return open_type_ber_get(a->ctx, a->td, a->sptr, a->selptr, a->elm,
                             a->slot, a->ptr, a->size, selected);
}

static asn_dec_rval_t
open_type_xer_try(void *args, const asn_type_selector_result_t *selected,
                  int strict) {
    struct open_type_args *a = args;
    (void)strict;
    return open_type_xer_get(a->ctx, a->td, a->sptr, a->selptr, a->elm,
                             a->slot, a->wname, a->ptr, a->size, selected);
}

static asn_dec_rval_t
open_type_ber_rows(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const void *selptr, const asn_TYPE_member_t *elm,
                   void **slot, const void *ptr, size_t size) {
    struct open_type_args a = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    a.ctx = opt_codec_ctx;
    a.td = td;
    a.sptr = sptr;
    a.selptr = selptr;
    a.elm = elm;
    a.slot = slot;
    a.ptr = ptr;
    a.size = size;
    return OPEN_TYPE_try_rows(opt_codec_ctx, td, sptr, selptr, elm, slot, 0,
                              open_type_ber_try, &a);
}

static asn_dec_rval_t
open_type_xer_rows(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const void *selptr, const asn_TYPE_member_t *elm,
                   void **slot, const char *wname, const void *ptr,
                   size_t size) {
    struct open_type_args a = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    a.ctx = opt_codec_ctx;
    a.td = td;
    a.sptr = sptr;
    a.selptr = selptr;
    a.elm = elm;
    a.slot = slot;
    a.wname = wname;
    a.ptr = ptr;
    a.size = size;
    return OPEN_TYPE_try_rows(opt_codec_ctx, td, sptr, selptr, elm, slot, 0,
                              open_type_xer_try, &a);
}

asn_dec_rval_t
OPEN_TYPE_ber_get(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td, void *sptr,
                  const asn_TYPE_member_t *elm, const void *ptr, size_t size) {
    return open_type_ber_rows(opt_codec_ctx, td, sptr, sptr, elm, NULL, ptr,
                              size);
}

asn_dec_rval_t
OPEN_TYPE_ber_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                       const asn_TYPE_descriptor_t *td, const void *outer,
                       const asn_TYPE_member_t *elm, void **elem,
                       const void *ptr, size_t size) {
    return open_type_ber_rows(opt_codec_ctx, td, NULL, outer, elm, elem, ptr,
                              size);
}

asn_dec_rval_t
OPEN_TYPE_xer_get(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td, void *sptr,
                  const asn_TYPE_member_t *elm, const void *ptr, size_t size) {
    return open_type_xer_rows(opt_codec_ctx, td, sptr, sptr, elm, NULL,
                              elm->name, ptr, size);
}

asn_dec_rval_t
OPEN_TYPE_xer_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                       const asn_TYPE_descriptor_t *td, const void *outer,
                       const asn_TYPE_member_t *elm, void **elem,
                       const char *wrapper, const void *ptr, size_t size) {
    if(!wrapper) {
        asn_dec_rval_t rv = {RC_FAIL, 0};
        return rv;
    }
    return open_type_xer_rows(opt_codec_ctx, td, NULL, outer, elm, elem,
                              wrapper, ptr, size);
}

/* Whether the row of the further table constraint allows the alternative */
static int
OPEN_TYPE_row_allows(const asn_table_check_t *tc, const asn_TYPE_member_t *elm,
                     const void *memb_ptr, unsigned alt, unsigned row) {
    const asn_TYPE_member_t *m;
    const void *v;

    if(!tc->allowed[(alt - 1) * tc->rows + row - 1]) return 0;
    if(!tc->is || alt > elm->type->elements_count) return 1;
    m = &elm->type->elements[alt - 1];
    v = (const char *)memb_ptr + m->memb_offset;
    if(m->flags & ATF_POINTER) v = *(const void *const *)v;
    return !v || tc->is(alt, row, m->type, v);
}

int
OPEN_TYPE_check_tables(const asn_TYPE_descriptor_t *td, const void *holder,
                       const asn_TYPE_member_t *elm, const void *memb_ptr,
                       asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    const asn_table_check_t *tc =
        asn_table_checks(elm->encoding_constraints.ioc_key);

    if(!tc) return 0;
    for(; tc->selector || tc->allowed; tc++) {
        asn_type_selector_result_t selected;
        const asn_TYPE_descriptor_t *vtd;
        unsigned alt = tc->allowed
                           ? CHOICE_variant_get_presence(elm->type, memb_ptr)
                           : 0;
        unsigned alternatives = tc->alternatives & ~ASN_TABLE_OTHER;
        unsigned row = 0;

        if(tc->selector) {
            if(!holder) continue;
            selected = tc->selector(td, holder);
            if(selected.id_absent) {
                /* X.682 10.18 */
                ASN__CTFAIL(app_key, td, memb_ptr,
                    "%s: component relation constraint failed, %s is present "
                    "and the component it refers to is absent (%s:%d)",
                    td->name, elm->name, __FILE__, __LINE__);
                return -1;
            }
            row = selected.presence_index;
            if(selected.value_cmp == asn_no_permitted_value) {
                ASN__CTFAIL(app_key, td, memb_ptr,
                    "%s: component relation constraint failed, %s is present "
                    "and the object set permits no value of it for the "
                    "referenced components (%s:%d)",
                    td->name, elm->name, __FILE__, __LINE__);
                return -1;
            }
        }
        if(tc->selector && selected.value_cmp == asn_any_permitted_value)
            continue;
        if(tc->allowed) {
            /* what is not known (no row, the unknown alternative) cannot
             * be compared */
            if(!tc->selector) row = 1;
            if(alt > alternatives
               && !open_type_keeps(tc, td, holder, elm)) {
                /* refused below */
            } else if(!alt || alt > alternatives || !row || row > tc->rows
               || OPEN_TYPE_row_allows(tc, elm, memb_ptr, alt, row))
                continue;
            /* another selected row may allow it (X.682 10.19, 10.20) */
            if(alt <= alternatives && tc->selector
               && OPEN_TYPE_rows(tc->key)) {
                asn_type_rows_f *rows = OPEN_TYPE_rows(tc->key);
                size_t next = 0;
                do {
                    row = rows(td, holder, &next).presence_index;
                } while(row && (row > tc->rows
                                || !OPEN_TYPE_row_allows(tc, elm, memb_ptr,
                                                         alt, row)));
                if(row) continue;
            }
        } else {
            vtd = selected.type_descriptor;
            if(!vtd || !selected.value_sptr)
                continue;
            if(selected.value_cmp) {
                if(selected.value_cmp(vtd, memb_ptr, selected.value_sptr) == 0)
                    continue;
            } else if(!vtd->op->compare_struct
                      || vtd->op->compare_struct(vtd, memb_ptr,
                                                 selected.value_sptr) == 0) {
                continue;
            }
        }
        ASN__CTFAIL(app_key, td, memb_ptr,
            "%s: table constraint failed, %s does not satisfy all the table "
            "constraints of the component (%s:%d)",
            td->name, elm->name, __FILE__, __LINE__);
        return -1;
    }
    return 0;
}

/*
 * Whether the open type passes: its alternative (with the constraints of the
 * CHOICE member), the member and the further table constraints
 */
static int
OPEN_TYPE_fits(const asn_TYPE_descriptor_t *td, const void *holder,
               const asn_TYPE_member_t *elm, const void *base) {
    asn_constr_check_f *check = elm->encoding_constraints.general_constraints;

    return !OPEN_TYPE_check_tables(td, holder, elm, base, 0, 0)
           && !elm->type->encoding_constraints.general_constraints(elm->type,
                                                                   base, 0, 0)
           && (!check || !check(elm->type, base, 0, 0));
}

/*
 * The XER text of the value number i which OPEN_TYPE_fit_row_value() tries:
 * small numbers, those around powers of 2 and of 10, then "0" repeated (the
 * sizes of strings).
 */
#define OPEN_TYPE_CANDIDATES 307
static size_t
OPEN_TYPE_candidate(unsigned i, char *buf, size_t size) {
    long n;
    int len;
    size_t k = 0;

    if(i < 80) {
        n = i < 64 ? (long)i : 63 - (long)i;    /* 0..63, -1..-16 */
    } else if(i < 250) {
        unsigned j = i - 80;    /* 2^6..2^30 and 10^2..10^9, 5 each */
        unsigned e = j / 5;
        if(e < 25) {
            n = 1L << (6 + e);
        } else {
            unsigned t;
            for(n = 100, t = 25; t < e && t < 32; t++) n *= 10;
        }
        n += (long)(j % 5) - 1;
        if(e >= 33) n = -n;
    } else {
        unsigned zeros = i - 250;    /* 0..56 */
        len = snprintf(buf, size, "<d>");
        for(k = len; zeros && k + 5 < size; zeros--) buf[k++] = '0';
        memcpy(buf + k, "</d>", 5);
        return k + 4;
    }
    len = snprintf(buf, size, "<d>%ld</d>", n);
    return len;
}

/*
 * Random filling: a value of an open type which the constraints of the types
 * in a further table constraint refuse (X.682 10.20) is replaced by one which
 * passes, when one is found. Returns -1 when none is: the value is gone then,
 * and is filled once more.
 */
int
OPEN_TYPE_fit_row_value(asn_random_fill_ctx_t *ctx,
                        const asn_TYPE_descriptor_t *td, const void *holder,
                        const asn_TYPE_member_t *elm, void *base) {
    const asn_table_check_t *tc =
        asn_table_checks(elm->encoding_constraints.ioc_key);
    const asn_TYPE_member_t *m;
    const asn_TYPE_descriptor_t *vtd;
    void *value;
    unsigned alt, row, i, first;
    char xer[80];

    for(; tc && (tc->selector || tc->allowed) && !tc->is; tc++);
    if(!tc || !tc->is) return 0;
    if(!OPEN_TYPE_check_tables(td, holder, elm, base, 0, 0)) return 0;
    alt = CHOICE_variant_get_presence(elm->type, base);
    if(!alt || alt > elm->type->elements_count) return 0;
    m = &elm->type->elements[alt - 1];
    vtd = m->type;
    if(!vtd->op->xer_decoder) return 0;
    value = (char *)base + m->memb_offset;
    if(m->flags & ATF_POINTER) value = *(void **)value;
    if(!value) return 0;
    /* the search is the same each time: once is enough where it fails */
    row = tc->selector ? tc->selector(td, holder).presence_index : 0;
    if(asn_random_fill_unfit(ctx, tc, alt, row, 0)) return 0;

    /*
     * A constructed type or an ENUMERATED: drawn again, of several lengths,
     * and given what the check of the row can draw itself.
     */
    if(ctx) {
        size_t before = asn_random_fill_fit_begin(ctx);
        int found = 0;
        for(i = 0; !found && i < 256; i++) {
            int drawn;
            ASN_STRUCT_RESET(*vtd, value);
            drawn = asn_random_fill_fit_draw(ctx, vtd, &value, 1 + i % 16);
            if(drawn < 0) break;
            if(drawn) continue;
            (void)tc->is(alt | ASN_TABLE_FILL, row ? row : 1, vtd, value);
            found = OPEN_TYPE_fits(td, holder, elm, base);
        }
        asn_random_fill_fit_end(ctx, before, found);
        if(found) return 0;
    }
    /* (a constructed value stays: the holder does not fill it again, which
     * would repeat the searches inside, level by level) */
    if(vtd->elements_count) {
        asn_random_fill_unfit(ctx, tc, alt, row, 1);
        if(ctx) {
            ASN_STRUCT_RESET(*vtd, value);
            (void)asn_random_fill_fit_draw(ctx, vtd, &value, 0);
        }
        return 0;
    }

    first = asn_random_between(0, OPEN_TYPE_CANDIDATES - 1);
    for(i = 0; i < OPEN_TYPE_CANDIDATES; i++) {
        size_t len = OPEN_TYPE_candidate((first + i) % OPEN_TYPE_CANDIDATES,
                                         xer, sizeof(xer));
        asn_dec_rval_t rv;
        ASN_STRUCT_RESET(*vtd, value);
        rv = vtd->op->xer_decoder(0, vtd, &value, "d", xer, len);
        if(rv.code == RC_OK
           && OPEN_TYPE_fits(td, holder, elm, base))
            return 0;
    }
    ASN_STRUCT_RESET(*vtd, value);
    asn_random_fill_unfit(ctx, tc, alt, row, 1);
    return -1;
}

int
OPEN_TYPE_check_elem(const asn_TYPE_descriptor_t *td, const void *outer,
                     const asn_TYPE_member_t *elm, const void *elem,
                     asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    asn_type_selector_result_t selected;

    if(OPEN_TYPE_check_tables(td, outer, elm, elem, ctfailcb, app_key))
        return -1;
    if(!outer || !elm->type_selector || !(elm->flags & ATF_OPEN_TYPE))
        return 0;
    selected = elm->type_selector(td, outer);
    if(selected.id_absent) {
        /* X.682 10.18: the component the relation names is absent */
        ASN__CTFAIL(app_key, td, elem,
            "%s: component relation constraint failed, an element is present "
            "and the component it refers to is absent (%s:%d)",
            td->name, __FILE__, __LINE__);
        return -1;
    }
    if(selected.value_cmp == asn_no_permitted_value) {
        ASN__CTFAIL(app_key, td, elem,
            "%s: component relation constraint failed, an element is present "
            "and the object set permits none for the referenced "
            "components (%s:%d)",
            td->name, __FILE__, __LINE__);
        return -1;
    }
    /* An id that selects nothing cannot be compared (see
     * SEQUENCE_check_relation()). */
#ifdef ASN1CGO_OPEN_KEY_STRICT
    if(!selected.presence_index && !CHOICE_has_unknown(elm->type)) {
        ASN__CTFAIL(app_key, td, elem,
            "%s: unknown IE id, no row of the object set gives the type of "
            "an element (%s:%d)", td->name, __FILE__, __LINE__);
        return -1;
    }
#endif
    if(selected.value_cmp == asn_xer_value_differs
       && selected.presence_index
              == CHOICE_variant_get_presence(elm->type, elem)) {
        const asn_TYPE_descriptor_t *atd = 0;
        const void *value = asn_open_type_value(elm, elem, selected, &atd);
        if(value && asn_xer_value_differs(atd, value, selected.value_sptr)) {
            ASN__CTFAIL(app_key, td, elem,
                "%s: component relation constraint failed, an element is not "
                "the value of the object selected by the referenced component "
                "(%s:%d)", td->name, __FILE__, __LINE__);
            return -1;
        }
    }
#ifndef ASN1CGO_OPEN_KEY_STRICT
    /* E.2 permits another type too; the Go runtime could not decode it */
    if(selected.value_cmp == asn_any_permitted_value) return 0;
#endif
    if(!selected.presence_index
       || OPEN_TYPE_row_selected(td, outer, elm, selected,
                                 CHOICE_variant_get_presence(elm->type, elem)))
        return 0;
    ASN__CTFAIL(app_key, td, elem,
        "%s: open type constraint failed, an element is not the alternative "
        "the referenced component selects (%s:%d)",
        td->name, __FILE__, __LINE__);
    return -1;
}

#ifndef  ASN_DISABLE_PER_SUPPORT

static asn_dec_rval_t
open_type_uper_get(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const void *selptr, const asn_TYPE_member_t *elm,
                   void **slot, asn_per_data_t *pd,
                   const asn_type_selector_result_t *forced, int strict) {
    asn_type_selector_result_t selected;
    void *memb_ptr;   /* Pointer to the member */
    void **memb_ptr2; /* Pointer to that pointer */
    void *inner_value = NULL;
    void **inner_ptr2;
    const asn_TYPE_member_t *ielm;
    asn_dec_rval_t rv;

    if(!(elm->flags & ATF_OPEN_TYPE)) {
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_EXTENSION, td, pd);
    }

    if(!elm->type_selector) {
        ASN_DEBUG("Type selector is not defined for Open Type %s->%s->%s",
                  td->name, elm->name, elm->type->name);
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_EXTENSION, td, pd);
    }

    selected = forced ? *forced : open_type_select(elm, td, selptr);
    if(selected.late) {
        /* The id may follow: skip the value, it is decoded again later */
        if(slot && !open_type_member(elm, sptr, &memb_ptr, slot)) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
        }
        ASN__PER_SKIP_CHECK(uper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
        rv.code = RC_OK;
        rv.consumed = 0;
        return rv;
    }
    if(!selected.presence_index) {
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_EXTENSION, td, pd);
    }

    /* Fetch the pointer to this member (an OPTIONAL member is a pointer,
     * allocated here when absent) */
    memb_ptr2 = open_type_member(elm, sptr, &memb_ptr, slot);
    if(!memb_ptr2) {
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
    }
    if(*memb_ptr2 != NULL) {
        /* Make sure we reset the structure first before encoding */
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2, 0)
           != 0) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
        }
    }

    ielm = &elm->type->elements[selected.presence_index - 1];
    inner_ptr2 = open_type_inner(ielm, *memb_ptr2, &inner_value);

    /* the selected alternative's own constraints (a constrained type
     * written in the object, TYPE INTEGER (0..7)); NULL for a named type,
     * which then uses its own */
    rv = (strict ? uper_open_type_get_strict : uper_open_type_get)(
        opt_codec_ctx, selected.type_descriptor,
        elm->type->elements[selected.presence_index - 1]
            .encoding_constraints.per_constraints,
                            inner_ptr2, pd);
    switch(rv.code) {
    case RC_OK:
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2,
                                       selected.presence_index)
           == 0) {
            break;
        } else {
            ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
            rv.code = RC_FAIL;
        }
        /* Fall through */
    case RC_WMORE:
    case RC_FAIL:
        open_type_discard(elm, ielm, memb_ptr2, selected.type_descriptor,
                      inner_ptr2, slot != NULL);
    }
    return rv;
}

asn_enc_rval_t
OPEN_TYPE_encode_uper(const asn_TYPE_descriptor_t *td,
                      const asn_per_constraints_t *constraints,
                      const void *sptr, asn_per_outp_t *po) {
    const void *memb_ptr;   /* Pointer to the member */
    asn_TYPE_member_t *elm; /* CHOICE's element */
    asn_enc_rval_t er = {0,0,0};
    unsigned present;

    (void)constraints;

    present = CHOICE_variant_get_presence(td, sptr);
    if(present == 0 || present > td->elements_count) {
        ASN__ENCODE_FAILED;
    } else {
        present--;
    }

    ASN_DEBUG("Encoding %s OPEN TYPE element %d", td->name, present);

    elm = &td->elements[present];
    if(elm->flags & ATF_POINTER) {
        /* Member is a pointer to another structure */
        memb_ptr =
            *(const void *const *)((const char *)sptr + elm->memb_offset);
        if(!memb_ptr) ASN__ENCODE_FAILED;
    } else {
        memb_ptr = (const char *)sptr + elm->memb_offset;
    }

    if(uper_open_type_put(elm->type, elm->encoding_constraints.per_constraints,
                          memb_ptr, po) < 0) {
        ASN__ENCODE_FAILED;
    }

    er.encoded = 0;
    ASN__ENCODED_OK(er);
}

static asn_dec_rval_t
open_type_aper_get(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const void *selptr, const asn_TYPE_member_t *elm,
                   void **slot, asn_per_data_t *pd,
                   const asn_type_selector_result_t *forced, int strict) {
    asn_type_selector_result_t selected;
    void *memb_ptr;   /* Pointer to the member */
    void **memb_ptr2; /* Pointer to that pointer */
    void *inner_value = NULL;
    void **inner_ptr2;
    const asn_TYPE_member_t *ielm;
    asn_dec_rval_t rv;

    if(!(elm->flags & ATF_OPEN_TYPE)) {
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_EXTENSION, td, pd);
    }

    if(!elm->type_selector) {
        ASN_DEBUG("Type selector is not defined for Open Type %s->%s->%s",
                  td->name, elm->name, elm->type->name);
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_EXTENSION, td, pd);
    }

    selected = forced ? *forced : open_type_select(elm, td, selptr);
    if(selected.late) {
        /* The id may follow: skip the value, it is decoded again later */
        if(slot && !open_type_member(elm, sptr, &memb_ptr, slot)) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
        }
        ASN__PER_SKIP_CHECK(aper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
        rv.code = RC_OK;
        rv.consumed = 0;
        return rv;
    }
    if(!selected.presence_index) {
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_EXTENSION, td, pd);
    }

    /* Fetch the pointer to this member (an OPTIONAL member is a pointer,
     * allocated here when absent) */
    memb_ptr2 = open_type_member(elm, sptr, &memb_ptr, slot);
    if(!memb_ptr2) {
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
    }
    if(*memb_ptr2 != NULL) {
        /* Make sure we reset the structure first before encoding */
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2, 0)
           != 0) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
        }
    }

    ielm = &elm->type->elements[selected.presence_index - 1];
    inner_ptr2 = open_type_inner(ielm, *memb_ptr2, &inner_value);

    /* the selected alternative's own constraints (a constrained type
     * written in the object, TYPE INTEGER (0..7)); NULL for a named type,
     * which then uses its own */
    rv = (strict ? aper_open_type_get_strict : aper_open_type_get)(
        opt_codec_ctx, selected.type_descriptor,
        elm->type->elements[selected.presence_index - 1]
            .encoding_constraints.per_constraints,
                            inner_ptr2, pd);
    switch(rv.code) {
    case RC_OK:
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2,
                                       selected.presence_index)
           == 0) {
            break;
        } else {
            ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
            rv.code = RC_FAIL;
        }
        /* Fall through */
    case RC_WMORE:
    case RC_FAIL:
        open_type_discard(elm, ielm, memb_ptr2, selected.type_descriptor,
                      inner_ptr2, slot != NULL);
    }
    return rv;
}

asn_enc_rval_t
OPEN_TYPE_encode_aper(const asn_TYPE_descriptor_t *td,
                      const asn_per_constraints_t *constraints,
                      const void *sptr, asn_per_outp_t *po) {
    const void *memb_ptr;   /* Pointer to the member */
    asn_TYPE_member_t *elm; /* CHOICE's element */
    asn_enc_rval_t er = {0,0,0};
    unsigned present;

    (void)constraints;

    present = CHOICE_variant_get_presence(td, sptr);
    if(present == 0 || present > td->elements_count) {
        ASN__ENCODE_FAILED;
    } else {
        present--;
    }

    ASN_DEBUG("Encoding %s OPEN TYPE element %d", td->name, present);

    elm = &td->elements[present];
    if(elm->flags & ATF_POINTER) {
        /* Member is a pointer to another structure */
        memb_ptr =
            *(const void *const *)((const char *)sptr + elm->memb_offset);
        if(!memb_ptr) ASN__ENCODE_FAILED;
    } else {
        memb_ptr = (const char *)sptr + elm->memb_offset;
    }

    if(aper_open_type_put(elm->type, elm->encoding_constraints.per_constraints,
                          memb_ptr, po) < 0) {
        ASN__ENCODE_FAILED;
    }

    er.encoded = 0;
    ASN__ENCODED_OK(er);
}

struct open_type_per_args {
    const asn_codec_ctx_t *ctx;
    const asn_TYPE_descriptor_t *td;
    void *sptr;
    const void *selptr;
    const asn_TYPE_member_t *elm;
    void **slot;
    asn_per_data_t *pd;
};

static asn_dec_rval_t
open_type_uper_try(void *args, const asn_type_selector_result_t *selected,
                  int strict) {
    struct open_type_per_args *a = args;
    return open_type_uper_get(a->ctx, a->td, a->sptr, a->selptr, a->elm,
                              a->slot, a->pd, selected, strict);
}

static asn_dec_rval_t
open_type_aper_try(void *args, const asn_type_selector_result_t *selected,
                  int strict) {
    struct open_type_per_args *a = args;
    return open_type_aper_get(a->ctx, a->td, a->sptr, a->selptr, a->elm,
                              a->slot, a->pd, selected, strict);
}

static asn_dec_rval_t
open_type_per_rows(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const void *selptr, const asn_TYPE_member_t *elm,
                   void **slot, asn_per_data_t *pd,
                   asn_open_type_try_f *try_f) {
    struct open_type_per_args a;
    a.ctx = opt_codec_ctx;
    a.td = td;
    a.sptr = sptr;
    a.selptr = selptr;
    a.elm = elm;
    a.slot = slot;
    a.pd = pd;
    return OPEN_TYPE_try_rows(opt_codec_ctx, td, sptr, selptr, elm, slot, pd,
                              try_f, &a);
}

asn_dec_rval_t
OPEN_TYPE_uper_get(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const asn_TYPE_member_t *elm, asn_per_data_t *pd) {
    return open_type_per_rows(opt_codec_ctx, td, sptr, sptr, elm, NULL, pd,
                              open_type_uper_try);
}

asn_dec_rval_t
OPEN_TYPE_uper_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                        const asn_TYPE_descriptor_t *td, const void *outer,
                        const asn_TYPE_member_t *elm, void **elem,
                        asn_per_data_t *pd) {
    return open_type_per_rows(opt_codec_ctx, td, NULL, outer, elm, elem, pd,
                              open_type_uper_try);
}

asn_dec_rval_t
OPEN_TYPE_aper_get(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const asn_TYPE_member_t *elm, asn_per_data_t *pd) {
    return open_type_per_rows(opt_codec_ctx, td, sptr, sptr, elm, NULL, pd,
                              open_type_aper_try);
}

asn_dec_rval_t
OPEN_TYPE_aper_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                        const asn_TYPE_descriptor_t *td, const void *outer,
                        const asn_TYPE_member_t *elm, void **elem,
                        asn_per_data_t *pd) {
    return open_type_per_rows(opt_codec_ctx, td, NULL, outer, elm, elem, pd,
                              open_type_aper_try);
}

#endif  /* ASN_DISABLE_PER_SUPPORT */

/* The entry of the DEFAULT for the alternative `present`, or 0 */
static const asn_open_type_default_t *
open_type_default_entry(const asn_open_type_default_t *dflt, size_t count,
                        unsigned present) {
    size_t i;
    for(i = 0; i < count; i++)
        if(dflt[i].present == present) return &dflt[i];
    return 0;
}

int
OPEN_TYPE_default_set(const asn_TYPE_descriptor_t *td, void **sptr,
                      const asn_open_type_default_t *dflt, size_t count) {
    const asn_CHOICE_specifics_t *specs =
        (const asn_CHOICE_specifics_t *)td->specifics;
    const asn_open_type_default_t *entry = dflt;
    const asn_TYPE_member_t *alt;
    asn_codec_ctx_t ctx;
    asn_dec_rval_t rv;
    void *st = *sptr;
    void *value;
    void **pp;

    if(st) {
        entry = open_type_default_entry(dflt, count,
                                        CHOICE_variant_get_presence(td, st));
        if(!entry) return 1;
    } else {
        st = CALLOC(1, specs->struct_size);
        if(!st || CHOICE_variant_set_presence(td, st, entry->present)) {
            FREEMEM(st);
            return -1;
        }
    }
    alt = &td->elements[entry->present - 1];
    value = (char *)st + alt->memb_offset;
    if(alt->flags & ATF_POINTER) {
        pp = (void **)value;
    } else {
        pp = &value;
    }
    memset(&ctx, 0, sizeof(ctx));
    rv = alt->type->op->xer_decoder(
        (entry->flags & 1) ? &asn_xer_mark_base_ctx : &ctx, alt->type, pp, "d",
        entry->xml, strlen(entry->xml));
    if(rv.code != RC_OK) {
        if(!*sptr) ASN_STRUCT_FREE(*td, st);
        return -1;
    }
    *sptr = st;
    return 0;
}

int
OPEN_TYPE_default_cmp(const asn_TYPE_descriptor_t *td, const void *sptr,
                      const asn_open_type_default_t *dflt, size_t count) {
    const asn_CHOICE_specifics_t *specs =
        (const asn_CHOICE_specifics_t *)td->specifics;
    const asn_open_type_default_t *entry;
    const asn_TYPE_member_t *alt;
    const char *a, *b;
    void *dv;
    int r = 1;

    if(!sptr) return -1; /* No value is not a default value */
    entry = open_type_default_entry(dflt, count,
                                    CHOICE_variant_get_presence(td, sptr));
    if(!entry) return 1;
    dv = CALLOC(1, specs->struct_size);
    if(!dv || CHOICE_variant_set_presence(td, dv, entry->present)
       || OPEN_TYPE_default_set(td, &dv, dflt, count)) {
        ASN_STRUCT_FREE(*td, dv);
        return -1;
    }
    alt = &td->elements[entry->present - 1];
    a = (const char *)sptr + alt->memb_offset;
    b = (const char *)dv + alt->memb_offset;
    if(alt->flags & ATF_POINTER) {
        a = *(const char *const *)a;
        b = *(const char *const *)b;
    }
    if(a && b)
        r = (entry->flags & 2) ? asn_default_cmp(alt->type, a, b)
                               : alt->type->op->compare_struct(alt->type, a, b);
    ASN_STRUCT_FREE(*td, dv);
    return r;
}
