/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_DISABLE_OER_SUPPORT

#include <asn_internal.h>
#include <constr_CHOICE.h>
#include <constr_SEQUENCE.h>    /* SEQUENCE_outer_ref_set() */
#include <OPEN_TYPE.h>
#include <errno.h>

/*
 * Return a standardized complex structure.
 */
#undef  RETURN
#define RETURN(_code)                    \
    do {                                 \
        asn_dec_rval_t rval;             \
        rval.code = _code;               \
        rval.consumed = consumed_myself; \
        return rval;                     \
    } while(0)

#undef  ADVANCE
#define ADVANCE(num_bytes)               \
    do {                                 \
        size_t num = num_bytes;          \
        ptr = ((const char *)ptr) + num; \
        size -= num;                     \
        consumed_myself += num;          \
    } while(0)

/*
 * Switch to the next phase of parsing.
 */
#undef  NEXT_PHASE
#define NEXT_PHASE(ctx) \
    do {                \
        ctx->phase++;   \
        ctx->step = 0;  \
    } while(0)
#undef  SET_PHASE
#define SET_PHASE(ctx, value) \
    do {                      \
        ctx->phase = value;   \
        ctx->step = 0;        \
    } while(0)

/*
 * Tags are canonically sorted in the tag to member table.
 */
static int
_search4tag(const void *ap, const void *bp) {
    const asn_TYPE_tag2member_t *a = (const asn_TYPE_tag2member_t *)ap;
    const asn_TYPE_tag2member_t *b = (const asn_TYPE_tag2member_t *)bp;

    int a_class = BER_TAG_CLASS(a->el_tag);
    int b_class = BER_TAG_CLASS(b->el_tag);

    if(a_class == b_class) {
        ber_tlv_tag_t a_value = BER_TAG_VALUE(a->el_tag);
        ber_tlv_tag_t b_value = BER_TAG_VALUE(b->el_tag);

        if(a_value == b_value)
            return 0;
        else if(a_value < b_value)
            return -1;
        else
            return 1;
    } else if(a_class < b_class) {
        return -1;
    } else {
        return 1;
    }
}

/*
 * X.696 (08/2015) #8.7 Encoding of tags
 */
static ssize_t
oer_fetch_tag(const void *ptr, size_t size, ber_tlv_tag_t *tag_r) {
    ber_tlv_tag_t val;
    ber_tlv_tag_t tclass;
    size_t skipped;

    if(size == 0)
        return 0;

    val = *(const uint8_t *)ptr;
    tclass = (val >> 6);
    if((val & 0x3F) != 0x3F) {
        /* #8.7.1 */
        *tag_r = ((val & 0x3F) << 2) | tclass;
        return 1;
    }

    /*
     * Each octet contains 7 bits of useful information.
     * The MSB is 0 if it is the last octet of the tag.
     */
    for(val = 0, ptr = ((const char *)ptr) + 1, skipped = 2; skipped <= size;
        ptr = ((const char *)ptr) + 1, skipped++) {
        unsigned int oct = *(const uint8_t *)ptr;
        if(oct & 0x80) {
            val = (val << 7) | (oct & 0x7F);
            /*
             * Make sure there are at least 9 bits spare
             * at the MS side of a value.
             */
            if(val >> ((8 * sizeof(val)) - 9)) {
                /*
                 * We would not be able to accomodate
                 * any more tag bits.
                 */
                return -1;
            }
        } else {
            val = (val << 7) | oct;
            *tag_r = (val << 2) | tclass;
            return skipped;
        }
    }

    return 0; /* Want more */
}

/*
 * An open type alternative that is an extension addition is encoded as the
 * value of an open type field (X.696 20.2) whose value is itself an open type
 * field (X.696 16.5.1): two length determinants. oer_open_type_get() takes the
 * outer one with a descriptor of this kind, whose decoder reads the inner one
 * and chooses the type with the identifier.
 */
typedef struct {
    const asn_TYPE_descriptor_t *td;    /* The CHOICE */
    void *st;                           /* Its structure */
    asn_TYPE_member_t *elm;             /* The open type alternative */
} CHOICE__ext_open_t;

static asn_dec_rval_t
CHOICE__ext_open_oer(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *std,
                     const asn_oer_constraints_t *constraints, void **sptr,
                     const void *ptr, size_t size) {
    CHOICE__ext_open_t *c = (CHOICE__ext_open_t *)*sptr;
    (void)std;
    (void)constraints;
    return OPEN_TYPE_oer_get(opt_codec_ctx, c->td, c->st, c->elm, ptr, size);
}

static void
CHOICE__ext_open_free(const asn_TYPE_descriptor_t *std, void *sptr,
                      enum asn_struct_free_method method) {
    (void)std;
    (void)sptr;
    (void)method;
}

/* Decode the extension addition elm, an open type, from ptr (at its outer
 * length determinant); as oer_open_type_get(). */
static ssize_t
CHOICE__ext_open_get_oer(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td, void *st,
                         asn_TYPE_member_t *elm, const void *ptr,
                         size_t size) {
    asn_TYPE_descriptor_t std;
    asn_TYPE_operation_t sop;
    CHOICE__ext_open_t c;
    void *cp = &c;

    memset(&std, 0, sizeof(std));
    memset(&sop, 0, sizeof(sop));
    std.name = td->name;
    std.xml_tag = td->xml_tag;
    std.op = &sop;
    sop.oer_decoder = CHOICE__ext_open_oer;
    sop.free_struct = CHOICE__ext_open_free;
    c.td = td;
    c.st = st;
    c.elm = elm;
    return oer_open_type_get(opt_codec_ctx, &std, 0, &cp, ptr, size);
}

asn_dec_rval_t
CHOICE_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *constraints, void **struct_ptr,
                  const void *ptr, size_t size) {
    /*
     * Bring closer parts of structure description.
     */
    const asn_CHOICE_specifics_t *specs =
        (const asn_CHOICE_specifics_t *)td->specifics;
    asn_TYPE_member_t *elements = td->elements;

    /*
     * Parts of the structure being constructed.
     */
    void *st = *struct_ptr; /* Target structure. */
    asn_struct_ctx_t *ctx;  /* Decoder context */

    ssize_t consumed_myself = 0; /* Consumed bytes from ptr */

    (void)constraints;

    ASN_DEBUG("Decoding %s as CHOICE", td->name);

    if(ASN__STACK_OVERFLOW_CHECK(opt_codec_ctx))
        ASN__DECODE_FAILED;

    /*
     * Create the target structure if it is not present already.
     */
    if(st == 0) {
        st = asn__struct_new(struct_ptr, specs->struct_size);
        if(st == 0) {
            RETURN(RC_FAIL);
        }
    }

    /*
     * Restore parsing context.
     */
    ctx = (asn_struct_ctx_t *)((char *)st + specs->ctx_offset);
    asn__oer_budget_enter(opt_codec_ctx, struct_ptr, ctx);
    switch(ctx->phase) {
    case 0: {
        /*
         * Discover the tag.
         */
        ber_tlv_tag_t tlv_tag; /* T from TLV */
        ssize_t tag_len;       /* Length of TLV's T */

        tag_len = oer_fetch_tag(ptr, size, &tlv_tag);
        switch(tag_len) {
        case 0:
            ASN__DECODE_STARVED;
        case -1:
            ASN__DECODE_FAILED;
        }

        do {
            const asn_TYPE_tag2member_t *t2m;
            asn_TYPE_tag2member_t key = {0, 0, 0, 0};
            key.el_tag = tlv_tag;

            t2m = (const asn_TYPE_tag2member_t *)bsearch(
                &key, specs->tag2el, specs->tag2el_count,
                sizeof(specs->tag2el[0]), _search4tag);
            if(t2m) {
                /*
                 * Found the element corresponding to the tag.
                 */
                NEXT_PHASE(ctx);
                ctx->step = t2m->el_no;
                break;
            } else if(specs->ext_start == -1) {
                ASN_DEBUG(
                    "Unexpected tag %s "
                    "in non-extensible CHOICE %s",
                    ber_tlv_tag_string(tlv_tag), td->name);
                RETURN(RC_FAIL);
            } else {
                /*
                 * An extension addition of a later version (X.680 6 b),
                 * encoded as an open type (X.696 20.2): the tag, the
                 * length determinant and the contents are kept or skipped.
                 */
                ssize_t olen = oer_open_type_skip(
                    (const char *)ptr + tag_len, size - tag_len);
                if(olen < 0) ASN__DECODE_FAILED;
                if(olen == 0) ASN__DECODE_STARVED;
                if(CHOICE_has_unknown(td)) {
                    asn_TYPE_member_t *elm =
                        &elements[td->elements_count - 1];
                    void *memb_ptr = (char *)st + elm->memb_offset;
                    void **memb_ptr2 = &memb_ptr;
                    asn_dec_rval_t rval;

                    (void)CHOICE_variant_set_presence(
                        td, st, td->elements_count);
                    /* tag, length and contents, as received */
                    if(!elm->type->op->oer_decoder) ASN__DECODE_FAILED;
                    rval = elm->type->op->oer_decoder(
                        opt_codec_ctx, elm->type,
                        elm->encoding_constraints.oer_constraints, memb_ptr2,
                        ptr, tag_len + olen);
                    if(rval.code != RC_OK) {
                        SET_PHASE(ctx, 3);
                        ASN__DECODE_FAILED;
                    }
                }
                ADVANCE(tag_len + olen);
                SET_PHASE(ctx, 2);
                RETURN(RC_OK);
            }
        } while(0);


        ADVANCE(tag_len);
    }
        /* Fall through */
    case 1: {
        asn_TYPE_member_t *elm = &elements[ctx->step]; /* CHOICE's element */
        void *memb_ptr;         /* Pointer to the member */
        void **memb_ptr2;       /* Pointer to that pointer */
        asn_dec_rval_t rval = {0,0};

        /*
         * Compute the position of the member inside a structure,
         * and also a type of containment (it may be contained
         * as pointer or using inline inclusion).
         */
        if(elm->flags & ATF_POINTER) {
            /* Member is a pointer to another structure */
            memb_ptr2 = (void **)((char *)st + elm->memb_offset);
        } else {
            /*
             * A pointer to a pointer
             * holding the start of the structure
             */
            memb_ptr = (char *)st + elm->memb_offset;
            memb_ptr2 = &memb_ptr;
        }

        /* Set presence to be able to free it properly at any time */
        (void)CHOICE_variant_set_presence(td, st, ctx->step + 1);

        if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) ASN__DECODE_FAILED;
        if(elm->flags & ATF_OPEN_TYPE) {
            /* An open type: its type is selected by a component outside this
             * CHOICE (X.682 10.9, 10.14); an extension addition is an open
             * type field of an open type field */
            if(specs->ext_start >= 0 && specs->ext_start <= ctx->step) {
                ssize_t got = CHOICE__ext_open_get_oer(opt_codec_ctx, td, st,
                                                       elm, ptr, size);
                if(got < 0) ASN__DECODE_FAILED;
                if(got == 0) RETURN(RC_WMORE); /* the tag has been read */
                rval.code = RC_OK;
                rval.consumed = got;
            } else {
                rval = OPEN_TYPE_oer_get(opt_codec_ctx, td, st, elm, ptr,
                                         size);
            }
        } else if(specs->ext_start >= 0 && specs->ext_start <= ctx->step) {
            void *shell = 0;    /* the member's structure before the call */
            ssize_t got;
            if(elm->flags & ATF_POINTER) shell = *memb_ptr2;
            got = oer_open_type_get(opt_codec_ctx, elm->type,
                                    elm->encoding_constraints.oer_constraints,
                                    memb_ptr2, ptr, size);
            if(got < 0) {
                /* If its decoder ran, it emptied the structure and dropped
                 * the pointer: the block is left to us. Otherwise the member
                 * keeps it, to be freed with its holder. */
                if(!*memb_ptr2) {
                    FREEMEM(shell);
                    shell = 0;
                }
                ASN__DECODE_FAILED;
            }
            if(got == 0) RETURN(RC_WMORE); /* the tag has been read */
            rval.code = RC_OK;
            rval.consumed = got;
        } else {
            if(!elm->type->op->oer_decoder) ASN__DECODE_FAILED;
            rval = elm->type->op->oer_decoder(
                opt_codec_ctx, elm->type,
                elm->encoding_constraints.oer_constraints, memb_ptr2, ptr,
                size);
        }
        rval.consumed += consumed_myself;
        switch(rval.code) {
        case RC_OK:
            NEXT_PHASE(ctx);
        case RC_WMORE:
            break;
        case RC_FAIL:
            SET_PHASE(ctx, 3);  /* => 3 */
        }
        return rval;
    }
    case 2:
        /* Already decoded everything */
        RETURN(RC_OK);
    case 3:
        /* Failed to decode, after all */
        RETURN(RC_FAIL);
    }

    RETURN(RC_FAIL);
}

/*
 * X.696 (08/2015) #8.7 Encoding of tags
 */
static ssize_t
oer_put_tag(ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb, void *app_key) {
    uint8_t tclass = BER_TAG_CLASS(tag);
    ber_tlv_tag_t tval = BER_TAG_VALUE(tag);

    if(tval < 0x3F) {
        uint8_t b = (uint8_t)((tclass << 6) | tval);
        if(cb(&b, 1, app_key) < 0) {
            return -1;
        }
        return 1;
    } else {
        uint8_t buf[1 + 2 * sizeof(tval)];
        uint8_t *b = &buf[sizeof(buf)-1]; /* Last addressable */
        size_t encoded;
        /* X.696 8.7.2: the last octet has the MSB 0, the others 1 */
        int last = 1;
        for(; ; tval >>= 7) {
            uint8_t digit = (uint8_t)(tval & 0x7f);
            *b-- = last ? digit : (uint8_t)(0x80 | digit);
            last = 0;
            if(!(tval >> 7)) break;
        }
        *b = (uint8_t)((tclass << 6) | 0x3F);
        encoded = sizeof(buf) - (b - buf);
        if(cb(b, encoded, app_key) < 0) {
            return -1;
        }
        return encoded;
    }

}

/*
 * Encode as Canonical OER.
 */
asn_enc_rval_t
CHOICE_encode_oer(const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *constraints, const void *sptr,
                  asn_app_consume_bytes_f *cb, void *app_key) {
    const asn_CHOICE_specifics_t *specs =
        (const asn_CHOICE_specifics_t *)td->specifics;
    asn_TYPE_member_t *elm; /* CHOICE element */
    unsigned present;
    const void *memb_ptr;
    ber_tlv_tag_t tag;
    ssize_t tag_len;
    asn_enc_rval_t er = {0, 0, 0};

    (void)constraints;

    const void *copy = 0; /* of the alternative, if one is needed */

    if(!sptr) ASN__ENCODE_FAILED;

    ASN_DEBUG("OER %s encoding as CHOICE", td->name);

    present = CHOICE_variant_get_presence(td, sptr);
    if(present == 0 || present > td->elements_count) {
        ASN_DEBUG("CHOICE %s member is not selected", td->name);
        ASN__ENCODE_FAILED;
    }

    elm = &td->elements[present-1];
    if(elm->flags & ATF_POINTER) {
        memb_ptr =
            *(const void *const *)((const char *)sptr + elm->memb_offset);
        if(memb_ptr == 0) {
            /* Mandatory element absent */
            ASN__ENCODE_FAILED;
        }
    } else {
        memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
    }

    if(present == td->elements_count && CHOICE_has_unknown(td)) {
        /* The alternative of a later version: tag, length, contents */
        if(!elm->type->op->oer_encoder) ASN__ENCODE_FAILED;
        return elm->type->op->oer_encoder(
            elm->type, elm->encoding_constraints.oer_constraints, memb_ptr, cb,
            app_key);
    }

    if(SEQUENCE_OUTER(elm)) {
        const void *memb = SEQUENCE_outer_member(elm, memb_ptr, sptr);
        if(!memb) ASN__ENCODE_FAILED;
        if(memb != memb_ptr) memb_ptr = copy = memb;
    }

    tag = asn_TYPE_outmost_tag(elm->type, memb_ptr, elm->tag_mode, elm->tag);
    if(tag == 0) {
        goto fail;
    }

    tag_len = oer_put_tag(tag, cb, app_key);
    if(tag_len < 0) {
        goto fail;
    }

    if(specs->ext_start >= 0 && (unsigned)specs->ext_start <= (present-1)) {
        ssize_t encoded = oer_open_type_put(elm->type,
                               elm->encoding_constraints.oer_constraints,
                               memb_ptr, cb, app_key);
        if(encoded < 0) goto fail;
        er.encoded = tag_len + encoded;
    } else {
        if(!elm->type->op->oer_encoder) goto fail;
        er = elm->type->op->oer_encoder(
            elm->type, elm->encoding_constraints.oer_constraints, memb_ptr, cb,
            app_key);
        if(er.encoded >= 0) er.encoded += tag_len;
    }

    if(copy) SEQUENCE_OUTER_FREE(copy);
    /* a failure may point into the temporary copy */
    if(er.encoded < 0 && copy) ASN__ENCODE_FAILED;
    return er;
fail:
    if(copy) SEQUENCE_OUTER_FREE(copy);
    ASN__ENCODE_FAILED;
}

#endif  /* ASN_DISABLE_OER_SUPPORT */
