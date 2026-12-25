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
    const asn_jer_constraints_t *cts;
    ssize_t name_size;
    unsigned present;
    int jmin = (flags & JER_F_MINIFIED);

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

    cts = jer_effective_constraints(td, constraints);
    if(cts && (cts->flags & ASN_JER_UNWRAPPED)) {
        /* X.697 31.2: the encoding of the chosen alternative alone. An open
         * type alternative is not allowed (X.697 19.2.4). */
        void *ucopy = NULL;
        if(elm->flags & ATF_OPEN_TYPE) ASN__ENCODE_FAILED;
        if(elm->flags & ATF_OUTER_REF) {
            ucopy = SEQUENCE_outer_ref_copy(elm, memb_ptr, sptr);
            if(!ucopy) ASN__ENCODE_FAILED;
            memb_ptr = ucopy;
        }
        tmper = elm->type->op->jer_encoder(
            elm->type, elm->encoding_constraints.jer_constraints, memb_ptr,
            ilevel, flags, cb, app_key);
        if(ucopy) {
            FREEMEM(ucopy);
            /* an encoder failure may point into the temporary copy */
            if(tmper.encoded == -1) ASN__ENCODE_FAILED;
        }
        return tmper;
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
        if(ccopy) {
            FREEMEM(ccopy);
            /* an encoder failure may point into the temporary copy */
            if(tmper.encoded == -1) ASN__ENCODE_FAILED;
        }
    }
    if(tmper.encoded == -1) return tmper;
    er.encoded += tmper.encoded;
    if(!jmin) ASN__TEXT_INDENT(1, ilevel);
    ASN__CALLBACK("}", 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

/*
 * X.697 19.2.3: whether the JSON object holds the members of the SEQUENCE or
 * SET type mtd: every name is one of its components, every component that is
 * neither OPTIONAL nor DEFAULT is there.
 */
static int
CHOICE__jer_object_fits(const asn_TYPE_descriptor_t *mtd, const char *buf,
                        size_t size) {
    jer_cursor_t cur;
    const char *key, *val;
    size_t key_size, val_size, i;
    int ret, fits = 1;
    unsigned char *seen;

    if(!mtd->elements || !mtd->elements_count) return 0;
    seen = (unsigned char *)CALLOC(mtd->elements_count, 1);
    if(!seen) return 0;
    if(jer_object_open(&cur, buf, size)) {
        FREEMEM(seen);
        return 0;
    }
    while((ret = jer_object_next(&cur, &key, &key_size, &val, &val_size)) == 1) {
        for(i = 0; i < mtd->elements_count; i++)
            if(jer_key_equals(key, key_size, jer_member_name(&mtd->elements[i])))
                break;
        if(i == mtd->elements_count) {
            fits = 0;
            break;
        }
        seen[i] = 1;
    }
    if(ret < 0) fits = 0;
    for(i = 0; fits && i < mtd->elements_count; i++) {
        const asn_TYPE_member_t *elm = &mtd->elements[i];
        if(!seen[i] && !elm->optional && !elm->default_value_set) fits = 0;
    }
    FREEMEM(seen);
    return fits;
}

/*
 * X.697 31.2: the alternative of an UNWRAPPED choice is found from the kind of
 * the JSON value (19.2.2: one alternative per kind), and for a JSON object
 * from the member names (19.2.3). Returns the index of the alternative among
 * the known ones, or (size_t)-1.
 */
static size_t
CHOICE__jer_unwrapped_pick(const asn_TYPE_descriptor_t *td,
                           const asn_jer_constraints_t *cts, size_t known,
                           const char *value, size_t value_size) {
    unsigned bit;
    size_t edx, found = (size_t)-1, candidates = 0;

    if(!cts->alt_kinds || !value_size) return (size_t)-1;
    switch(value[0]) {
    case 'n': bit = ASN_JER_K_NULL; break;
    case 'f': bit = ASN_JER_K_FALSE; break;
    case 't': bit = ASN_JER_K_TRUE; break;
    case '"': bit = ASN_JER_K_STRING; break;
    case '[': bit = ASN_JER_K_ARRAY; break;
    case '{': bit = ASN_JER_K_OBJECT; break;
    default:
        if(value[0] == '-' || (value[0] >= '0' && value[0] <= '9')) {
            bit = ASN_JER_K_NUMBER;
            break;
        }
        return (size_t)-1;
    }
    for(edx = 0; edx < known; edx++) {
        if(!(cts->alt_kinds[edx] & bit)) continue;
        if(!candidates++) found = edx;
    }
    if(candidates <= 1) return found;
    /* Several alternatives produce an object: by the names */
    for(edx = 0; edx < known; edx++) {
        if(!(cts->alt_kinds[edx] & bit)) continue;
        if(CHOICE__jer_object_fits(td->elements[edx].type, value, value_size))
            return edx;
    }
    return (size_t)-1;
}

/*
 * The value of an UNWRAPPED choice may be a number or a literal (true, false,
 * null) that ends the buffer: as for the primitive types, that is complete
 * (jer_value_span() would wait for a delimiter).
 */
static int
CHOICE__jer_unwrapped_span(const void *buf, size_t size, size_t *vs,
                           size_t *ve) {
    const char *p = (const char *)buf;
    size_t i = size ? jer_whitespace_span(buf, size) : 0;
    int ret = jer_value_span(buf, size, vs, ve);
    if(ret != 0 || i >= size || p[i] == '"' || p[i] == '{' || p[i] == '[')
        return ret;
    for(*vs = i; i < size; i++) {
        unsigned char c = (unsigned char)p[i];
        if(!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z')
             || (c >= 'A' && c <= 'Z') || c == '-' || c == '+' || c == '.'))
            return 0;
    }
    *ve = size;
    return 1;
}

int
CHOICE_jer_takes_null(const asn_TYPE_descriptor_t *td,
                      const asn_jer_constraints_t *constraints) {
    const asn_CHOICE_specifics_t *specs;
    const asn_jer_constraints_t *cts;
    size_t edx, known;

    if(!td || !td->op || td->op->jer_decoder != CHOICE_decode_jer) return 0;
    cts = jer_effective_constraints(td, constraints);
    if(!cts || !(cts->flags & ASN_JER_UNWRAPPED)) return 0;
    specs = (const asn_CHOICE_specifics_t *)td->specifics;
    if(specs && specs->ext_start >= 0) return 1;
    if(!cts->alt_kinds) return 0;
    known = td->elements_count - (CHOICE_has_unknown(td) ? 1 : 0);
    for(edx = 0; edx < known; edx++)
        if(cts->alt_kinds[edx] & ASN_JER_K_NULL) return 1;
    return 0;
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

    const asn_jer_constraints_t *cts = jer_effective_constraints(td, constraints);
    if(cts && (cts->flags & ASN_JER_UNWRAPPED))
        ret = CHOICE__jer_unwrapped_span(buf_ptr, size, &vs, &ve);
    else
        ret = jer_value_span(buf_ptr, size, &vs, &ve);
    if(ret == 0) ASN__DECODE_STARVED;
    if(ret < 0) ASN__DECODE_FAILED;
    if(cts && (cts->flags & ASN_JER_UNWRAPPED)) {
        known = td->elements_count - (CHOICE_has_unknown(td) ? 1 : 0);
        edx = CHOICE__jer_unwrapped_pick(td, cts, known,
                                         (const char *)buf_ptr + vs, ve - vs);
        if(*sptr == 0) {
            asn__struct_new(sptr, specs->struct_size);
            if(*sptr == 0) ASN__DECODE_FAILED;
        }
        st = *sptr;
        val = (const char *)buf_ptr + vs;
        val_size = ve - vs;
        if(edx == (size_t)-1) {
            /* A value that is none of the alternatives: refused in a CHOICE
             * with no extension marker, else an alternative of a later
             * version (X.680 6 b), kept, or skipped. */
            if(specs->ext_start < 0) ASN__DECODE_FAILED;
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
                    val, val_size);
                if(tmprval.code != RC_OK) ASN__DECODE_FAILED;
            }
            rval.consumed = ve + jer_whitespace_span(
                                     (const char *)buf_ptr + ve, size - ve);
            return rval;
        }
        goto alternative;
    }
    if(jer_object_open(&cur, buf_ptr, size)) ASN__DECODE_FAILED;

    if(*sptr == 0) {
        asn__struct_new(sptr, specs->struct_size);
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

alternative:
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
