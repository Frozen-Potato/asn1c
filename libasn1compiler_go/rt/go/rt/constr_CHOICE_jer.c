/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <constr_CHOICE.h>
#include <constr_SEQUENCE.h>    /* SEQUENCE_outer_ref_set() */
#include <OPEN_TYPE.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

/*
 * X.697 CHOICE: a JSON object with exactly one member, the key is the
 * identifier of the alternative.
 */

asn_enc_rval_t
CHOICE_encode_jer(const asn_TYPE_descriptor_t *td,
                  const asn_jer_constraints_t *constraints, const void *sptr,
                  int ilevel, enum jer_encoder_flags_e flags,
                  asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};
    asn_enc_rval_t tmper;
    const asn_TYPE_member_t *elm;
    const void *memb_ptr;
    const char *mname;
    ssize_t name_size;
    unsigned present;
    int jmin = (flags & JER_F_MINIFIED);

    (void)constraints;
    if(!sptr) ASN__ENCODE_FAILED;

    present = CHOICE_variant_get_presence(td, sptr);
    if(present == 0 || present > td->elements_count) ASN__ENCODE_FAILED;
    elm = &td->elements[present - 1];
    if(!elm->type->op->jer_encoder) ASN__ENCODE_FAILED;

    if(elm->flags & ATF_POINTER) {
        memb_ptr = *(const void *const *)((const char *)sptr + elm->memb_offset);
        if(!memb_ptr) ASN__ENCODE_FAILED;
    } else {
        memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
    }

    if(present == td->elements_count && CHOICE_has_unknown(td)) {
        /* The object of a later version, as it was received */
        return elm->type->op->jer_encoder(
            elm->type, elm->encoding_constraints.jer_constraints, memb_ptr,
            ilevel, flags, cb, app_key);
    }

    ASN__CALLBACK("{", 1);
    if(!jmin) ASN__TEXT_INDENT(1, ilevel + 1);
    mname = jer_member_name(elm);
    name_size = jer_write_string(mname, strlen(mname), cb, app_key);
    if(name_size < 0) goto cb_failed;
    er.encoded += name_size;
    ASN__CALLBACK(": ", jmin ? 1 : 2);
    {
        /* An alternative with a member typed by a component outside it
         * (X.682 10.10): encode a copy that has this CHOICE */
        void *ccopy = NULL;
        if(elm->flags & ATF_OPEN_TYPE) {
            /* An open type: the value of the type its identifier selects,
             * which is a component outside this CHOICE (X.682 10.9, 10.14) */
            tmper = OPEN_TYPE_jer_put(td, sptr, elm, ilevel + 1, flags, cb,
                                      app_key);
            if(tmper.encoded == -1) return tmper;
            er.encoded += tmper.encoded;
            if(!jmin) ASN__TEXT_INDENT(1, ilevel);
            ASN__CALLBACK("}", 1);
            ASN__ENCODED_OK(er);
        }
        if(elm->flags & ATF_OUTER_REF) {
            ccopy = SEQUENCE_outer_ref_copy(elm, memb_ptr, sptr);
            if(!ccopy) ASN__ENCODE_FAILED;
            memb_ptr = ccopy;
        }
        tmper = elm->type->op->jer_encoder(
            elm->type, elm->encoding_constraints.jer_constraints, memb_ptr,
            ilevel + 1, flags, cb, app_key);
        if(ccopy) FREEMEM(ccopy);
    }
    if(tmper.encoded == -1) return tmper;
    er.encoded += tmper.encoded;
    if(!jmin) ASN__TEXT_INDENT(1, ilevel);
    ASN__CALLBACK("}", 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

asn_dec_rval_t
CHOICE_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td,
                  const asn_jer_constraints_t *constraints, void **sptr,
                  const void *buf_ptr, size_t size) {
    const asn_CHOICE_specifics_t *specs =
        (const asn_CHOICE_specifics_t *)td->specifics;
    asn_dec_rval_t rval = {RC_OK, 0};
    asn_dec_rval_t tmprval;
    jer_cursor_t cur;
    const asn_TYPE_member_t *elm;
    const char *key, *val;
    size_t key_size, val_size;
    size_t vs, ve, edx, known;
    void *st;
    void *memb_ptr;
    void **memb_ptr2;
    int ret;

    (void)constraints;
    ret = jer_value_span(buf_ptr, size, &vs, &ve);
    if(ret == 0) ASN__DECODE_STARVED;
    if(ret < 0 || jer_object_open(&cur, buf_ptr, size)) ASN__DECODE_FAILED;

    if(*sptr == 0) {
        *sptr = CALLOC(1, specs->struct_size);
        if(*sptr == 0) ASN__DECODE_FAILED;
    }
    st = *sptr;

    /* Exactly one member. */
    if(jer_object_next(&cur, &key, &key_size, &val, &val_size) != 1)
        ASN__DECODE_FAILED;
    known = td->elements_count - (CHOICE_has_unknown(td) ? 1 : 0);
    for(edx = 0; edx < known; edx++)
        if(jer_key_equals(key, key_size, jer_member_name(&td->elements[edx]))) break;
    /* A key that is none of the alternatives: refused in a CHOICE with no
     * extension marker */
    if(edx >= known && specs->ext_start < 0) ASN__DECODE_FAILED;
    {
        const char *key2, *val2;
        size_t key2_size, val2_size;
        if(jer_object_next(&cur, &key2, &key2_size, &val2, &val2_size) != 0)
            ASN__DECODE_FAILED;
    }

    if(edx >= known) {
        /*
         * An alternative of a later version (X.680 6 b): the whole object
         * is kept, or skipped.
         */
        if(CHOICE_has_unknown(td)) {
            elm = &td->elements[td->elements_count - 1];
            if(!elm->type->op->jer_decoder) ASN__DECODE_FAILED;
            if(CHOICE_variant_set_presence(td, st, td->elements_count))
                ASN__DECODE_FAILED;
            memb_ptr = (char *)st + elm->memb_offset;
            memb_ptr2 = &memb_ptr;
            tmprval = elm->type->op->jer_decoder(
                opt_codec_ctx, elm->type,
                elm->encoding_constraints.jer_constraints, memb_ptr2,
                (const char *)buf_ptr + vs, ve - vs);
            if(tmprval.code != RC_OK) ASN__DECODE_FAILED;
        }
        rval.consumed = ve + jer_whitespace_span((const char *)buf_ptr + ve,
                                                 size - ve);
        return rval;
    }

    elm = &td->elements[edx];
    if(!elm->type->op->jer_decoder && !(elm->flags & ATF_OPEN_TYPE))
        ASN__DECODE_FAILED;

    /* Set the presence first, to be able to free it properly at any time. */
    if(CHOICE_variant_set_presence(td, st, (unsigned)(edx + 1)))
        ASN__DECODE_FAILED;

    if(elm->flags & ATF_POINTER) {
        memb_ptr2 = (void **)((char *)st + elm->memb_offset);
    } else {
        memb_ptr = (char *)st + elm->memb_offset;
        memb_ptr2 = &memb_ptr;
    }
    if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) ASN__DECODE_FAILED;
    if(elm->flags & ATF_OPEN_TYPE)
        /* An open type: its type is selected by a component outside this
         * CHOICE (X.682 10.9, 10.14), which JSON may put after it: the
         * SEQUENCE decodes this CHOICE when its identifiers are in */
        tmprval = OPEN_TYPE_jer_get(opt_codec_ctx, td, st, elm, val,
                                    val_size);
    else
    tmprval = elm->type->op->jer_decoder(
        opt_codec_ctx, elm->type, elm->encoding_constraints.jer_constraints,
        memb_ptr2, val, val_size);
    if(tmprval.code != RC_OK) ASN__DECODE_FAILED;

    rval.consumed = ve + jer_whitespace_span((const char *)buf_ptr + ve,
                                             size - ve);
    return rval;
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
