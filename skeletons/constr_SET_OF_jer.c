/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <constr_SET_OF.h>
#include <constr_SEQUENCE.h>    /* SEQUENCE_outer_ref_set() */

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <asn_SET_OF.h>
#include <OPEN_TYPE.h>
#include <jer_decoder.h>
#include <jer_encoder.h>

/*
 * X.697 SET OF (and SEQUENCE OF): a JSON array, the elements in the order
 * they are stored. The SIZE constraint is checked by asn_check_constraints().
 */

/*
 * X.697 17, 30.3: a SET OF SEQUENCE { key, value } with the final OBJECT
 * instruction is a JSON object with one member for each item: the name is the
 * JER encoding of the key (a JSON string), the value that of the value. The
 * names are not required to differ (30.3 says nothing of it): each member is
 * one item.
 */
static const void *
SET_OF__jer_memb(const void *sptr, const asn_TYPE_member_t *elm) {
    if(elm->flags & ATF_POINTER)
        return *(const void *const *)((const char *)sptr + elm->memb_offset);
    return (const void *)((const char *)sptr + elm->memb_offset);
}

static asn_enc_rval_t
SET_OF__encode_jer_object_value(const asn_TYPE_descriptor_t *td,
                                const asn_TYPE_member_t *value,
                                const void *sptr, const void *item, int ilevel,
                                enum jer_encoder_flags_e flags,
                                asn_app_consume_bytes_f *cb, void *app_key) {
    const asn_TYPE_member_t *element = td->elements;
    asn_enc_rval_t er;
    void *pair_copy = NULL, *value_copy = NULL;
    const void *ptr = SET_OF__jer_memb(item, value);
    int used_copy;

    if(element->flags & ATF_OUTER_REF) {
        pair_copy = SEQUENCE_outer_ref_copy(element, item, sptr);
        if(!pair_copy) ASN__ENCODE_FAILED;
        item = pair_copy;
    }
    if(value->flags & ATF_OPEN_TYPE) {
        er = OPEN_TYPE_jer_put(element->type, item, value, ilevel, flags, cb,
                               app_key);
    } else {
        if(value->flags & ATF_OUTER_REF) {
            value_copy = SEQUENCE_outer_ref_copy(value, ptr, item);
            ptr = value_copy;
        }
        if(ptr) {
            er = value->type->op->jer_encoder(
                value->type, value->encoding_constraints.jer_constraints,
                ptr, ilevel, flags, cb, app_key);
        } else {
            FREEMEM(pair_copy);
            ASN__ENCODE_FAILED;
        }
    }
    used_copy = pair_copy || value_copy;
    FREEMEM(value_copy);
    FREEMEM(pair_copy);
    /* An encoder failure may point into a temporary copy. */
    if(er.encoded == -1 && used_copy) ASN__ENCODE_FAILED;
    return er;
}

static asn_enc_rval_t
SET_OF__encode_jer_object(const asn_TYPE_descriptor_t *td, const void *sptr,
                          int ilevel, enum jer_encoder_flags_e flags,
                          asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};
    const asn_TYPE_member_t *elm = td->elements;
    const asn_anonymous_set_ *list = _A_CSET_FROM_VOID(sptr);
    const asn_TYPE_descriptor_t *pair;
    const asn_TYPE_member_t *key_elm, *val_elm;
    int jmin = (flags & JER_F_MINIFIED);
    int i, any = 0;

    if(!sptr || !elm) ASN__ENCODE_FAILED;
    pair = elm->type;
    if(!pair->elements || pair->elements_count != 2) ASN__ENCODE_FAILED;
    key_elm = &pair->elements[0];
    val_elm = &pair->elements[1];
    if(!key_elm->type->op->jer_encoder
       || (key_elm->flags & (ATF_OPEN_TYPE | ATF_OUTER_REF))
       || (!(val_elm->flags & ATF_OPEN_TYPE) && !val_elm->type->op->jer_encoder))
        ASN__ENCODE_FAILED;

    ASN__CALLBACK("{", 1);
    for(i = 0; i < list->count; i++) {
        asn_enc_rval_t tmper;
        const void *item = list->array[i];
        const void *key_ptr, *val_ptr;
        if(!item) continue;
        key_ptr = SET_OF__jer_memb(item, key_elm);
        val_ptr = SET_OF__jer_memb(item, val_elm);
        if(!key_ptr || !val_ptr) ASN__ENCODE_FAILED;

        if(any) ASN__CALLBACK(",", 1);
        any = 1;
        if(!jmin) ASN__TEXT_INDENT(1, ilevel + 1);
        tmper = key_elm->type->op->jer_encoder(
            key_elm->type, key_elm->encoding_constraints.jer_constraints,
            key_ptr, ilevel + 1, flags, cb, app_key);
        if(tmper.encoded == -1) return tmper;
        er.encoded += tmper.encoded;
        ASN__CALLBACK(": ", jmin ? 1 : 2);
        tmper = SET_OF__encode_jer_object_value(td, val_elm, sptr, item,
                                                ilevel + 1, flags, cb, app_key);
        if(tmper.encoded == -1) return tmper;
        er.encoded += tmper.encoded;
    }
    if(any && !jmin) ASN__TEXT_INDENT(1, ilevel);
    ASN__CALLBACK("}", 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

/* The decoder reads each member as the item written as an array (X.697 27.2) */
static asn_dec_rval_t
SET_OF__decode_jer_object(const asn_codec_ctx_t *opt_codec_ctx,
                          const asn_TYPE_descriptor_t *td, void **sptr,
                          const void *buf_ptr, size_t size) {
    static const asn_jer_constraints_t as_array = {-1, 0, ASN_JER_ARRAY, 0, 0};
    const asn_SET_OF_specifics_t *specs =
        (const asn_SET_OF_specifics_t *)td->specifics;
    const asn_TYPE_member_t *element = td->elements;
    asn_dec_rval_t rval = {RC_OK, 0};
    jer_cursor_t cur;
    const char *key, *val;
    size_t key_size, val_size, vs, ve;
    asn_anonymous_set_ *list;
    void *st;
    int ret;

    ret = jer_value_span(buf_ptr, size, &vs, &ve);
    if(ret == 0) ASN__DECODE_STARVED;
    if(ret < 0 || jer_object_open(&cur, buf_ptr, size)) ASN__DECODE_FAILED;
    if(!element || !element->type->op->jer_decoder) ASN__DECODE_FAILED;

    if(*sptr == 0) {
        asn__struct_new(sptr, specs->struct_size);
        if(*sptr == 0) ASN__DECODE_FAILED;
    }
    st = *sptr;
    list = _A_SET_FROM_VOID(st);

    while((ret = jer_object_next(&cur, &key, &key_size, &val, &val_size)) == 1) {
        asn_dec_rval_t tmprval;
        void *item = 0;
        char *pair;
        size_t pair_size;

        if(key_size >= (size_t)RSSIZE_MAX / 2 || val_size >= (size_t)RSSIZE_MAX / 2)
            ASN__DECODE_FAILED;
        pair_size = key_size + val_size + 6;
        pair = (char *)MALLOC(pair_size);
        if(!pair) ASN__DECODE_FAILED;
        pair[0] = '[';
        pair[1] = '"';
        memcpy(pair + 2, key, key_size);
        pair[2 + key_size] = '"';
        pair[3 + key_size] = ',';
        memcpy(pair + 4 + key_size, val, val_size);
        pair[4 + key_size + val_size] = ']';
        if(SEQUENCE_outer_ref_set(element, &item, st)) {
            FREEMEM(pair);
            ASN__DECODE_FAILED;
        }
        tmprval = element->type->op->jer_decoder(
            opt_codec_ctx, element->type, &as_array, &item, pair,
            pair_size - 1);
        FREEMEM(pair);
        if(tmprval.code != RC_OK) {
            if(item) ASN_STRUCT_FREE(*element->type, item);
            ASN__DECODE_FAILED;
        }
        if(ASN_SET_ADD(list, item) != 0) {
            ASN_STRUCT_FREE(*element->type, item);
            ASN__DECODE_FAILED;
        }
    }
    if(ret < 0) ASN__DECODE_FAILED;

    rval.consumed = ve + jer_whitespace_span((const char *)buf_ptr + ve,
                                             size - ve);
    return rval;
}

asn_enc_rval_t
SET_OF_encode_jer(const asn_TYPE_descriptor_t *td,
                  const asn_jer_constraints_t *constraints, const void *sptr,
                  int ilevel, enum jer_encoder_flags_e flags,
                  asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};
    const asn_TYPE_member_t *elm = td->elements;
    const asn_anonymous_set_ *list = _A_CSET_FROM_VOID(sptr);
    int jmin = (flags & JER_F_MINIFIED);
    int i;

    const asn_jer_constraints_t *cts = jer_effective_constraints(td, constraints);

    if(cts && (cts->flags & ASN_JER_OBJECT))
        return SET_OF__encode_jer_object(td, sptr, ilevel, flags, cb, app_key);
    if(!sptr || !elm || !elm->type->op->jer_encoder) ASN__ENCODE_FAILED;

    ASN__CALLBACK("[", 1);
    for(i = 0; i < list->count; i++) {
        asn_enc_rval_t tmper;
        void *memb_ptr = list->array[i];
        if(!memb_ptr) continue;

        if(i) ASN__CALLBACK(",", 1);
        if(!jmin) ASN__TEXT_INDENT(1, ilevel + 1);
        if(elm->flags & ATF_OPEN_TYPE) {
            /* The value must be the one the component of the enclosing
             * SEQUENCE selects (when the SEQUENCE told us which it is). */
            if(OPEN_TYPE_jer_check_elem(td, SET_OF_outer(td, sptr), elm,
                                        memb_ptr))
                ASN__ENCODE_FAILED;
        }
        if(elm->flags & ATF_OUTER_REF) {
            /* an element with a member typed by a component outside it:
             * encode a copy that has this list */
            void *ccopy = SEQUENCE_outer_ref_copy(elm, memb_ptr, sptr);
            if(!ccopy) ASN__ENCODE_FAILED;
            tmper = elm->type->op->jer_encoder(
                elm->type, elm->encoding_constraints.jer_constraints, ccopy,
                ilevel + 1, flags, cb, app_key);
            FREEMEM(ccopy);
            /* an encoder failure may point into the temporary copy */
            if(tmper.encoded == -1) ASN__ENCODE_FAILED;
        } else {
            tmper = elm->type->op->jer_encoder(
                elm->type, elm->encoding_constraints.jer_constraints,
                memb_ptr, ilevel + 1, flags, cb, app_key);
        }
        if(tmper.encoded == -1) return tmper;
        er.encoded += tmper.encoded;
    }
    if(list->count && !jmin) ASN__TEXT_INDENT(1, ilevel);
    ASN__CALLBACK("]", 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

asn_dec_rval_t
SET_OF_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td,
                  const asn_jer_constraints_t *constraints, void **sptr,
                  const void *buf_ptr, size_t size) {
    const asn_SET_OF_specifics_t *specs =
        (const asn_SET_OF_specifics_t *)td->specifics;
    const asn_TYPE_member_t *element = td->elements;
    asn_dec_rval_t rval = {RC_OK, 0};
    jer_cursor_t cur;
    const char *val;
    size_t val_size, vs, ve;
    asn_anonymous_set_ *list;
    void *st;
    int ret;
    const asn_jer_constraints_t *cts = jer_effective_constraints(td, constraints);

    if(cts && (cts->flags & ASN_JER_OBJECT))
        return SET_OF__decode_jer_object(opt_codec_ctx, td, sptr, buf_ptr, size);
    ret = jer_value_span(buf_ptr, size, &vs, &ve);
    if(ret == 0) ASN__DECODE_STARVED;
    if(ret < 0 || jer_array_open(&cur, buf_ptr, size)) ASN__DECODE_FAILED;
    if(!element) ASN__DECODE_FAILED;
    /* An open type element is decoded by OPEN_TYPE_jer_get_elem() */
    if(!(element->flags & ATF_OPEN_TYPE) && !element->type->op->jer_decoder)
        ASN__DECODE_FAILED;

    if(*sptr == 0) {
        asn__struct_new(sptr, specs->struct_size);
        if(*sptr == 0) ASN__DECODE_FAILED;
    }
    st = *sptr;
    list = _A_SET_FROM_VOID(st);

    while((ret = jer_array_next(&cur, &val, &val_size)) == 1) {
        asn_dec_rval_t tmprval;
        void *item = 0;

        if(element->flags & ATF_OPEN_TYPE) {
            const void *outer = SET_OF_outer(td, st);
            if(!outer) ASN__DECODE_FAILED;
            tmprval = OPEN_TYPE_jer_get_elem(opt_codec_ctx, td, outer, element,
                                             &item, val, val_size);
        } else {
            if(SEQUENCE_outer_ref_set(element, &item, st))
                ASN__DECODE_FAILED;
            tmprval = element->type->op->jer_decoder(
                opt_codec_ctx, element->type,
                element->encoding_constraints.jer_constraints, &item, val,
                val_size);
        }
        if(tmprval.code != RC_OK) {
            if(item) ASN_STRUCT_FREE(*element->type, item);
            ASN__DECODE_FAILED;
        }
        if(ASN_SET_ADD(list, item) != 0) {
            ASN_STRUCT_FREE(*element->type, item);
            ASN__DECODE_FAILED;
        }
    }
    if(ret < 0) ASN__DECODE_FAILED;

    rval.consumed = ve + jer_whitespace_span((const char *)buf_ptr + ve,
                                             size - ve);
    return rval;
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
