//go:build asn1cgo_oer

/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <OPEN_TYPE.h>
#include <constr_CHOICE.h>
#include <errno.h>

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

static asn_dec_rval_t
open_type_oer_get(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td, void *sptr,
                  const void *selptr, asn_TYPE_member_t *elm, void **slot,
                  const void *ptr, size_t size,
                  const asn_type_selector_result_t *forced) {
    asn_type_selector_result_t selected;
    void *memb_ptr;   /* Pointer to the member */
    void **memb_ptr2; /* Pointer to that pointer */
    void *inner_value = NULL;
    void **inner_ptr2;
    const asn_TYPE_member_t *ielm;
    asn_dec_rval_t rv;
    size_t ot_ret;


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
        ssize_t skipped = oer_open_type_skip(ptr, size);
        if(slot && !*slot) {
            const asn_CHOICE_specifics_t *cspecs =
                (const asn_CHOICE_specifics_t *)elm->type->specifics;
            asn__struct_new(slot, cspecs->struct_size);
            if(!*slot) ASN__DECODE_FAILED;
        }
        if(skipped < 0) ASN__DECODE_FAILED;
        if(skipped == 0) {
            rv.code = RC_WMORE;
            rv.consumed = 0;
            return rv;
        }
        rv.code = RC_OK;
        rv.consumed = (size_t)skipped;
        return rv;
    }
    if(!selected.presence_index) {
        ASN__DECODE_FAILED;
    }

    /* Fetch the pointer to this member (an OPTIONAL member is a pointer,
     * allocated here when absent) */
    if(slot || (elm->flags & ATF_POINTER)) {
        /* A slot: the element of a SET OF / SEQUENCE OF, the caller's pointer */
        memb_ptr2 = slot ? slot : (void **)((char *)sptr + elm->memb_offset);
        if(!*memb_ptr2) {
            const asn_CHOICE_specifics_t *cspecs =
                (const asn_CHOICE_specifics_t *)elm->type->specifics;
            asn__struct_new(memb_ptr2, cspecs->struct_size);
            if(!*memb_ptr2) ASN__DECODE_FAILED;
        }
    } else {
        memb_ptr = (char *)sptr + elm->memb_offset;
        memb_ptr2 = &memb_ptr;
    }
    if(*memb_ptr2 != NULL) {
        /* Make sure we reset the structure first before encoding */
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2, 0) != 0) {
            ASN__DECODE_FAILED;
        }
    }

    /* An alternative that is a pointer (the type refers back to its holder):
     * the decoder gets the pointer member and allocates the value. */
    ielm = &elm->type->elements[selected.presence_index - 1];
    if(ielm->flags & ATF_POINTER) {
        inner_ptr2 = (void **)((char *)*memb_ptr2 + ielm->memb_offset);
    } else {
        inner_value = (char *)*memb_ptr2 + ielm->memb_offset;
        inner_ptr2 = &inner_value;
    }

    ot_ret = oer_open_type_get(
        opt_codec_ctx, selected.type_descriptor,
        elm->type->elements[selected.presence_index - 1]
            .encoding_constraints.oer_constraints,
        inner_ptr2, ptr, size);
    switch(ot_ret) {
    default:
        if(CHOICE_variant_set_presence(elm->type, *memb_ptr2,
                                       selected.presence_index)
           == 0) {
            rv.code = RC_OK;
            rv.consumed = ot_ret;
            return rv;
        } else {
            /* Oh, now a full-blown failure failure */
        }
        /* Fall through */
    case -1:
        rv.code = RC_FAIL;
        rv.consumed = 0;
        break;
    case 0:
        rv.code = RC_WMORE;
        rv.consumed = 0;
        break;
    }

    if(*memb_ptr2) {
        if(ielm->flags & ATF_POINTER) {
            if(*inner_ptr2) {
                ASN_STRUCT_FREE(*selected.type_descriptor, *inner_ptr2);
                *inner_ptr2 = NULL;
            }
        } else {
            ASN_STRUCT_FREE_CONTENTS_ONLY(*selected.type_descriptor,
                                          inner_value);
        }
        if(slot || (elm->flags & ATF_POINTER)) {
            FREEMEM(*memb_ptr2);
            *memb_ptr2 = NULL;
        } else {
            const asn_CHOICE_specifics_t *specs =
                (const asn_CHOICE_specifics_t *)elm->type->specifics;
            memset(*memb_ptr2, 0, specs->struct_size);
        }
    }
    return rv;
}

/* The arguments of one decoding, for OPEN_TYPE_try_rows() */
struct open_type_oer_args {
    const asn_codec_ctx_t *ctx;
    const asn_TYPE_descriptor_t *td;
    void *sptr;
    const void *selptr;
    asn_TYPE_member_t *elm;
    void **slot;
    const void *ptr;
    size_t size;
};

static asn_dec_rval_t
open_type_oer_try(void *args, const asn_type_selector_result_t *selected,
                  int strict) {
    struct open_type_oer_args *a = args;
    (void)strict;
    return open_type_oer_get(a->ctx, a->td, a->sptr, a->selptr, a->elm,
                             a->slot, a->ptr, a->size, selected);
}

static asn_dec_rval_t
open_type_oer_rows(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void *sptr,
                   const void *selptr, asn_TYPE_member_t *elm, void **slot,
                   const void *ptr, size_t size) {
    struct open_type_oer_args a;
    a.ctx = opt_codec_ctx;
    a.td = td;
    a.sptr = sptr;
    a.selptr = selptr;
    a.elm = elm;
    a.slot = slot;
    a.ptr = ptr;
    a.size = size;
    return OPEN_TYPE_try_rows(opt_codec_ctx, td, sptr, selptr, elm, slot, 0,
                              open_type_oer_try, &a);
}

asn_dec_rval_t
OPEN_TYPE_oer_get(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td, void *sptr,
                  asn_TYPE_member_t *elm, const void *ptr, size_t size) {
    return open_type_oer_rows(opt_codec_ctx, td, sptr, sptr, elm, NULL, ptr,
                              size);
}

asn_dec_rval_t
OPEN_TYPE_oer_get_elem(const asn_codec_ctx_t *opt_codec_ctx,
                       const asn_TYPE_descriptor_t *td, const void *outer,
                       asn_TYPE_member_t *elm, void **elem, const void *ptr,
                       size_t size) {
    return open_type_oer_rows(opt_codec_ctx, td, NULL, outer, elm, elem, ptr,
                              size);
}

#if !defined(ASN_DISABLE_OER_SUPPORT)
/*
 * X.696 #30: an open type is the encoding of the selected alternative's
 * value, wrapped in a length determinant (the decoder above expects exactly
 * that); a CHOICE tag is not written.
 */
asn_enc_rval_t
OPEN_TYPE_encode_oer(const asn_TYPE_descriptor_t *td,
                     const asn_oer_constraints_t *constraints, const void *sptr,
                     asn_app_consume_bytes_f *cb, void *app_key) {
    const asn_TYPE_member_t *elm;
    const void *memb_ptr;
    unsigned present;
    ssize_t encoded;
    asn_enc_rval_t er = {0, 0, 0};

    (void)constraints;

    if(!sptr) ASN__ENCODE_FAILED;

    present = CHOICE_variant_get_presence(td, sptr);
    if(present == 0 || present > td->elements_count) {
        ASN__ENCODE_FAILED;
    }

    elm = &td->elements[present - 1];
    if(elm->flags & ATF_POINTER) {
        memb_ptr =
            *(const void *const *)((const char *)sptr + elm->memb_offset);
        if(!memb_ptr) ASN__ENCODE_FAILED;
    } else {
        memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
    }

    encoded = oer_open_type_put(elm->type,
                                elm->encoding_constraints.oer_constraints,
                                memb_ptr, cb, app_key);
    if(encoded < 0) ASN__ENCODE_FAILED;

    er.encoded = encoded;
    ASN__ENCODED_OK(er);
}
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
