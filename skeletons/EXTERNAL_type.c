/*-
 * The EXTERNAL type (X.680 37, [UNIVERSAL 8]).
 * Redistribution and modifications are permitted subject to BSD license.
 * See EXTERNAL_type.h.
 */
#include <asn_internal.h>
#include <EXTERNAL_type.h>
#include <limits.h>
#include <errno.h>

int
EXTERNAL__has_reference(const void *sptr) {
    const EXTERNAL_t *st = (const EXTERNAL_t *)sptr;

    return st && (st->direct_reference || st->indirect_reference);
}

int
EXTERNAL_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                    asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    if(sptr && !EXTERNAL__has_reference(sptr)) {
        ASN__CTFAIL(app_key, td, sptr,
                    "%s: neither direct-reference nor indirect-reference "
                    "is present (%s:%d)",
                    td->name, __FILE__, __LINE__);
        return -1;
    }
    return SEQUENCE_constraint(td, sptr, ctfailcb, app_key);
}

/*
 * The decoders: a value without a reference is no value of the type.
 */
static asn_dec_rval_t
EXTERNAL__checked(asn_dec_rval_t rval, void **sptr) {
    if(rval.code == RC_OK && !EXTERNAL__has_reference(*sptr)) {
        rval.code = RC_FAIL;
        rval.consumed = 0;
    }
    return rval;
}

asn_dec_rval_t
EXTERNAL_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td, void **sptr,
                    const void *ptr, size_t size, int tag_mode) {
    return EXTERNAL__checked(
        SEQUENCE_decode_ber(opt_codec_ctx, td, sptr, ptr, size, tag_mode),
        sptr);
}

asn_dec_rval_t
EXTERNAL_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td, void **sptr,
                    const char *opt_mname, const void *ptr, size_t size) {
    return EXTERNAL__checked(
        SEQUENCE_decode_xer(opt_codec_ctx, td, sptr, opt_mname, ptr, size),
        sptr);
}

asn_enc_rval_t
EXTERNAL_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                    int tag_mode, ber_tlv_tag_t tag,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    if(sptr && !EXTERNAL__has_reference(sptr)) ASN__ENCODE_FAILED;
    return SEQUENCE_encode_der(td, sptr, tag_mode, tag, cb, app_key);
}

asn_enc_rval_t
EXTERNAL_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                    int ilevel, enum xer_encoder_flags_e flags,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    if(sptr && !EXTERNAL__has_reference(sptr)) ASN__ENCODE_FAILED;
    return SEQUENCE_encode_xer(td, sptr, ilevel, flags, cb, app_key);
}

#ifndef ASN_DISABLE_OER_SUPPORT

asn_dec_rval_t
EXTERNAL_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td,
                    const asn_oer_constraints_t *constraints, void **sptr,
                    const void *ptr, size_t size) {
    return EXTERNAL__checked(SEQUENCE_decode_oer(opt_codec_ctx, td,
                                                 constraints, sptr, ptr, size),
                             sptr);
}

asn_enc_rval_t
EXTERNAL_encode_oer(const asn_TYPE_descriptor_t *td,
                    const asn_oer_constraints_t *constraints, const void *sptr,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    if(sptr && !EXTERNAL__has_reference(sptr)) ASN__ENCODE_FAILED;
    return SEQUENCE_encode_oer(td, constraints, sptr, cb, app_key);
}

#endif  /* ASN_DISABLE_OER_SUPPORT */

#ifndef ASN_DISABLE_PER_SUPPORT

asn_dec_rval_t
EXTERNAL_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td,
                     const asn_per_constraints_t *constraints, void **sptr,
                     asn_per_data_t *pd) {
    return EXTERNAL__checked(
        SEQUENCE_decode_uper(opt_codec_ctx, td, constraints, sptr, pd), sptr);
}

asn_enc_rval_t
EXTERNAL_encode_uper(const asn_TYPE_descriptor_t *td,
                     const asn_per_constraints_t *constraints,
                     const void *sptr, asn_per_outp_t *po) {
    if(sptr && !EXTERNAL__has_reference(sptr)) ASN__ENCODE_FAILED;
    return SEQUENCE_encode_uper(td, constraints, sptr, po);
}

asn_dec_rval_t
EXTERNAL_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td,
                     const asn_per_constraints_t *constraints, void **sptr,
                     asn_per_data_t *pd) {
    return EXTERNAL__checked(
        SEQUENCE_decode_aper(opt_codec_ctx, td, constraints, sptr, pd), sptr);
}

asn_enc_rval_t
EXTERNAL_encode_aper(const asn_TYPE_descriptor_t *td,
                     const asn_per_constraints_t *constraints,
                     const void *sptr, asn_per_outp_t *po) {
    if(sptr && !EXTERNAL__has_reference(sptr)) ASN__ENCODE_FAILED;
    return SEQUENCE_encode_aper(td, constraints, sptr, po);
}

#endif  /* ASN_DISABLE_PER_SUPPORT */

/*
 * Random values: at least one reference, and the encoding is never
 * single-ASN1-type, whose octets the library cannot make up.
 */
static int
EXTERNAL__fill_member(asn_random_fill_ctx_t *ctx,
                      const asn_TYPE_member_t *elm, void **memb_ptr2,
                      size_t max_length, size_t *length) {
    asn_random_fill_result_t res = asn_random_fill_component(
        ctx, elm->type, memb_ptr2, &elm->encoding_constraints, max_length, 1,
        0);
    if(res.code != ARFILL_OK) return -1;
    *length += res.length;
    return 0;
}

asn_random_fill_result_t
EXTERNAL_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                     const asn_encoding_constraints_t *constr,
                     size_t max_length) {
    asn_random_fill_result_t result_ok = {ARFILL_OK, 1};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    const asn_TYPE_member_t *encoding_elm = &asn_MBR_EXTERNAL[3];
    const asn_TYPE_member_t *alt;
    asn_random_fill_ctx_t *ctx = asn_random_fill_ctx(constr);
    EXTERNAL_t *st = (EXTERNAL_t *)*sptr;
    void *memb_ptr;
    void *ptr;
    int which;
    int alternative;
    int failed = 0;

    if(!ctx) return asn_random_fill_start(td, sptr, constr, max_length);
    if(asn_random_fill_enter(ctx, td, ASN_RFILL_SEQUENCE, max_length))
        return result_skipped;

    if(!st) {
        st = (EXTERNAL_t *)CALLOC(1, sizeof(*st));
        if(!st) {
            asn_random_fill_leave(ctx);
            return result_failed;
        }
    }

    /* 0: direct-reference, 1: indirect-reference, 2: both */
    which = (int)asn_random_between(0, 2);
    if(which != 1) {
        ptr = st->direct_reference;
        failed |= EXTERNAL__fill_member(ctx, &asn_MBR_EXTERNAL[0], &ptr,
                                        max_length, &result_ok.length);
        st->direct_reference = (OBJECT_IDENTIFIER_t *)ptr;
    }
    if(!failed && which != 0) {
        ptr = st->indirect_reference;
        failed |= EXTERNAL__fill_member(ctx, &asn_MBR_EXTERNAL[1], &ptr,
                                        max_length, &result_ok.length);
        st->indirect_reference = (INTEGER_t *)ptr;
    }
    if(!failed && asn_random_between(0, 3) == 1) {
        ptr = st->data_value_descriptor;
        failed |= EXTERNAL__fill_member(ctx, &asn_MBR_EXTERNAL[2], &ptr,
                                        max_length, &result_ok.length);
        st->data_value_descriptor = (ObjectDescriptor_t *)ptr;
    }
    if(!failed) {
        alternative = (int)asn_random_between(1, 2);
        alt = &encoding_elm->type->elements[alternative];
        st->encoding.present = (alternative == 1)
            ? EXTERNAL__encoding_PR_octet_aligned
            : EXTERNAL__encoding_PR_arbitrary;
        memb_ptr = (char *)&st->encoding + alt->memb_offset;
        failed |= EXTERNAL__fill_member(ctx, alt, &memb_ptr, max_length,
                                        &result_ok.length);
    }

    asn_random_fill_leave(ctx);
    if(failed) {
        if(st == *sptr) {
            ASN_STRUCT_RESET(*td, st);
        } else {
            ASN_STRUCT_FREE(*td, st);
        }
        return result_failed;
    }

    *sptr = st;
    return result_ok;
}

/*
 * single-ASN1-type: the octets of the contained value, as ANY holds them.
 * For PER and OER it is an open type (X.691 29.9, X.696 26.2 b).
 */
static asn_enc_rval_t
EXTERNAL_single_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                           int tag_mode, ber_tlv_tag_t tag,
                           asn_app_consume_bytes_f *cb, void *app_key) {
    const ANY_t *st = (const ANY_t *)sptr;

    /* [0] is explicit: it holds one value, which is never empty */
    if(!st || !st->buf || st->size <= 0) ASN__ENCODE_FAILED;
    return OCTET_STRING_encode_der(td, sptr, tag_mode, tag, cb, app_key);
}

static asn_dec_rval_t
EXTERNAL_single_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td, void **sptr,
                           const void *ptr, size_t size, int tag_mode) {
    asn_dec_rval_t rval = OCTET_STRING_decode_ber(opt_codec_ctx, td, sptr,
                                                  ptr, size, tag_mode);

    if(rval.code == RC_OK && ((const ANY_t *)*sptr)->size == 0)
        rval.code = RC_FAIL;
    return rval;
}

/* XER and JER write the typed value, which only the application knows */
static asn_enc_rval_t
EXTERNAL_single_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                           int ilevel, enum xer_encoder_flags_e flags,
                           asn_app_consume_bytes_f *cb, void *app_key) {
    (void)ilevel;
    (void)flags;
    (void)cb;
    (void)app_key;
    ASN__ENCODE_FAILED;
}

static asn_dec_rval_t
EXTERNAL_single_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td, void **sptr,
                           const char *opt_mname, const void *ptr,
                           size_t size) {
    asn_dec_rval_t rval = {RC_FAIL, 0};

    (void)opt_codec_ctx;
    (void)sptr;
    (void)opt_mname;
    (void)ptr;
    (void)size;
    ASN_DEBUG("%s cannot be decoded from XER", td->name);
    (void)td;
    return rval;
}

#ifndef ASN_DISABLE_OER_SUPPORT

static asn_dec_rval_t
EXTERNAL_single_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td,
                           const asn_oer_constraints_t *constraints,
                           void **sptr, const void *ptr, size_t size) {
    asn_dec_rval_t rval = {RC_OK, 0};
    ANY_t *st = (ANY_t *)*sptr;
    size_t len = 0;
    ssize_t len_size;

    (void)opt_codec_ctx;
    (void)td;
    (void)constraints;

    len_size = oer_fetch_length(ptr, size, &len);
    if(len_size < 0) {
        rval.code = RC_FAIL;
        return rval;
    }
    if(len_size == 0 || len > size - (size_t)len_size) {
        rval.code = RC_WMORE;
        return rval;
    }
    if(len > INT_MAX) {
        rval.code = RC_FAIL;
        return rval;
    }
    if(!st) {
        st = (ANY_t *)(*sptr = CALLOC(1, sizeof(*st)));
        if(!st) {
            rval.code = RC_FAIL;
            return rval;
        }
    }
    if(OCTET_STRING_fromBuf((OCTET_STRING_t *)st,
                            (const char *)ptr + len_size, (int)len)) {
        rval.code = RC_FAIL;
        return rval;
    }
    rval.consumed = (size_t)len_size + len;
    return rval;
}

static asn_enc_rval_t
EXTERNAL_single_encode_oer(const asn_TYPE_descriptor_t *td,
                           const asn_oer_constraints_t *constraints,
                           const void *sptr, asn_app_consume_bytes_f *cb,
                           void *app_key) {
    const ANY_t *st = (const ANY_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    ssize_t len_size;

    (void)constraints;

    if(!st || st->size < 0 || (!st->buf && st->size)) ASN__ENCODE_FAILED;
    len_size = oer_serialize_length((size_t)st->size, cb, app_key);
    if(len_size < 0) ASN__ENCODE_FAILED;
    if(st->size && cb(st->buf, (size_t)st->size, app_key) < 0)
        ASN__ENCODE_FAILED;
    er.encoded = len_size + st->size;
    ASN__ENCODED_OK(er);
}

#endif  /* ASN_DISABLE_OER_SUPPORT */

#ifndef ASN_DISABLE_PER_SUPPORT

/* The complete encoding of a value has at least one octet (X.691 11.1) */
static asn_dec_rval_t
EXTERNAL__single_not_empty(asn_dec_rval_t rval, void **sptr) {
    if(rval.code == RC_OK && ((const ANY_t *)*sptr)->size == 0)
        rval.code = RC_FAIL;
    return rval;
}

static asn_dec_rval_t
EXTERNAL_single_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                            const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            void **sptr, asn_per_data_t *pd) {
    return EXTERNAL__single_not_empty(
        ANY_decode_uper(opt_codec_ctx, td, constraints, sptr, pd), sptr);
}

static asn_dec_rval_t
EXTERNAL_single_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                            const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            void **sptr, asn_per_data_t *pd) {
    asn_dec_rval_t rval = {RC_OK, 0};
    ANY_t *st = (ANY_t *)*sptr;
    size_t size = 0;
    int repeat;

    (void)opt_codec_ctx;
    (void)td;
    (void)constraints;

    if(!st) {
        st = (ANY_t *)(*sptr = CALLOC(1, sizeof(*st)));
        if(!st) ASN__DECODE_FAILED;
    }
    do {
        /* The length determinant is octet-aligned (X.691 11.9) */
        ssize_t n = aper_get_length(pd, -1, -1, &repeat);
        uint8_t *buf;

        if(n < 0) ASN__DECODE_STARVED;
        if((size_t)n > (size_t)INT_MAX - 1 - size) ASN__DECODE_FAILED;
        buf = (uint8_t *)REALLOC(st->buf, size + (size_t)n + 1);
        if(!buf) ASN__DECODE_FAILED;
        st->buf = buf;
        if(per_get_many_bits(pd, buf + size, 0, (int)n * 8))
            ASN__DECODE_STARVED;
        size += (size_t)n;
        st->size = (int)size;
        rval.consumed += (size_t)n * 8;
    } while(repeat);
    st->buf[size] = 0;
    return EXTERNAL__single_not_empty(rval, sptr);
}

static asn_enc_rval_t
EXTERNAL_single_encode_uper(const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            const void *sptr, asn_per_outp_t *po) {
    const ANY_t *st = (const ANY_t *)sptr;

    if(!st || !st->buf || st->size <= 0) ASN__ENCODE_FAILED;
    return ANY_encode_uper(td, constraints, sptr, po);
}

/* The ALIGNED variant: the length determinant is octet-aligned */
static asn_enc_rval_t
EXTERNAL_single_encode_aper(const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            const void *sptr, asn_per_outp_t *po) {
    const ANY_t *st = (const ANY_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    const uint8_t *buf;
    size_t size;

    (void)constraints;

    if(!st || !st->buf || st->size <= 0) ASN__ENCODE_FAILED;
    buf = st->buf;
    size = (size_t)st->size;
    do {
        ssize_t may_save = aper_put_length(po, -1, size);
        if(may_save < 0) ASN__ENCODE_FAILED;
        if(per_put_many_bits(po, buf, (int)may_save * 8)) ASN__ENCODE_FAILED;
        buf += may_save;
        size -= (size_t)may_save;
        /* A fragment of 16K or more is followed by another determinant */
        if(!size && may_save >= 16384 && aper_put_length(po, -1, 0) < 0)
            ASN__ENCODE_FAILED;
    } while(size);

    ASN__ENCODED_OK(er);
}

#endif  /* ASN_DISABLE_PER_SUPPORT */

static asn_TYPE_operation_t asn_OP_EXTERNAL_single = {
    OCTET_STRING_free,
    OCTET_STRING_print,
    OCTET_STRING_compare,
    EXTERNAL_single_decode_ber,
    EXTERNAL_single_encode_der,
    EXTERNAL_single_decode_xer,
    EXTERNAL_single_encode_xer,
#ifdef ASN_DISABLE_OER_SUPPORT
    0,
    0,
#else
    EXTERNAL_single_decode_oer,
    EXTERNAL_single_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef ASN_DISABLE_PER_SUPPORT
    0, 0, 0, 0,
#else
    EXTERNAL_single_decode_uper,
    EXTERNAL_single_encode_uper,
    EXTERNAL_single_decode_aper,
    EXTERNAL_single_encode_aper,
#endif  /* ASN_DISABLE_PER_SUPPORT */
    0,  /* Random fill cannot make up the octets */
    0,  /* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
    EXTERNAL_single_decode_jer,
    EXTERNAL_single_encode_jer
#else
    0,
    0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};

static asn_TYPE_descriptor_t asn_DEF_EXTERNAL_single = {
    "single-ASN1-type",
    "single-ASN1-type",
    &asn_OP_EXTERNAL_single,
    0, 0, 0, 0, /* No tags, as ANY */
    { 0, 0, asn_generic_no_constraint, 0, 0, 0 },
    0, 0,       /* No members */
    &asn_SPC_ANY_specs,
};

#ifndef ASN_DISABLE_OER_SUPPORT
static asn_oer_constraints_t asn_OER_EXTERNAL_encoding_constr CC_NOTUSED = {
    { 0, 0 },
    -1};
#define EXTERNAL__OER_ENCODING &asn_OER_EXTERNAL_encoding_constr
#else
#define EXTERNAL__OER_ENCODING 0
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
static asn_per_constraints_t asn_PER_EXTERNAL_encoding_constr CC_NOTUSED = {
    { APC_CONSTRAINED,   2,  2,  0,  2 }    /* (0..2) */,
    { APC_UNCONSTRAINED, -1, -1,  0,  0 },
    0, 0    /* No PER value map */
};
#define EXTERNAL__PER_ENCODING &asn_PER_EXTERNAL_encoding_constr
#else
#define EXTERNAL__PER_ENCODING 0
#endif

static asn_TYPE_member_t asn_MBR_EXTERNAL_encoding[] = {
    { ATF_NOFLAGS, 0, offsetof(struct EXTERNAL__encoding, choice.single_ASN1_type),
        (ASN_TAG_CLASS_CONTEXT | (0 << 2)),
        +1,     /* EXPLICIT tag at current level */
        &asn_DEF_EXTERNAL_single,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0,   /* No default value */
        "single-ASN1-type"
    },
    { ATF_NOFLAGS, 0, offsetof(struct EXTERNAL__encoding, choice.octet_aligned),
        (ASN_TAG_CLASS_CONTEXT | (1 << 2)),
        -1,     /* IMPLICIT tag at current level */
        &asn_DEF_OCTET_STRING,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0,   /* No default value */
        "octet-aligned"
    },
    { ATF_NOFLAGS, 0, offsetof(struct EXTERNAL__encoding, choice.arbitrary),
        (ASN_TAG_CLASS_CONTEXT | (2 << 2)),
        -1,     /* IMPLICIT tag at current level */
        &asn_DEF_BIT_STRING,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0,   /* No default value */
        "arbitrary"
    },
};
static const asn_TYPE_tag2member_t asn_MAP_EXTERNAL_encoding_tag2el[] = {
    { (ASN_TAG_CLASS_CONTEXT | (0 << 2)), 0, 0, 0 }, /* single-ASN1-type */
    { (ASN_TAG_CLASS_CONTEXT | (1 << 2)), 1, 0, 0 }, /* octet-aligned */
    { (ASN_TAG_CLASS_CONTEXT | (2 << 2)), 2, 0, 0 }  /* arbitrary */
};
static asn_CHOICE_specifics_t asn_SPC_EXTERNAL_encoding_specs = {
    sizeof(struct EXTERNAL__encoding),
    offsetof(struct EXTERNAL__encoding, _asn_ctx),
    offsetof(struct EXTERNAL__encoding, present),
    sizeof(((struct EXTERNAL__encoding *)0)->present),
    asn_MAP_EXTERNAL_encoding_tag2el,
    3,  /* Count of tags in the map */
    0, 0,
    -1  /* Extensions start */
};
static asn_TYPE_descriptor_t asn_DEF_EXTERNAL_encoding = {
    "encoding",
    "encoding",
    &asn_OP_CHOICE,
    0,  /* No effective tags (pointer) */
    0,  /* No effective tags (count) */
    0,  /* No tags (pointer) */
    0,  /* No tags (count) */
    { EXTERNAL__OER_ENCODING, EXTERNAL__PER_ENCODING, CHOICE_constraint,
      0, 0, 0 },
    asn_MBR_EXTERNAL_encoding,
    3,  /* Elements count */
    &asn_SPC_EXTERNAL_encoding_specs
};

asn_TYPE_member_t asn_MBR_EXTERNAL[4] = {
    { ATF_POINTER, 3, offsetof(struct EXTERNAL, direct_reference),
        (ASN_TAG_CLASS_UNIVERSAL | (6 << 2)),
        0,
        &asn_DEF_OBJECT_IDENTIFIER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0,   /* No default value */
        "direct-reference"
    },
    { ATF_POINTER, 2, offsetof(struct EXTERNAL, indirect_reference),
        (ASN_TAG_CLASS_UNIVERSAL | (2 << 2)),
        0,
        &asn_DEF_INTEGER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0,   /* No default value */
        "indirect-reference"
    },
    { ATF_POINTER, 1, offsetof(struct EXTERNAL, data_value_descriptor),
        (ASN_TAG_CLASS_UNIVERSAL | (7 << 2)),
        0,
        &asn_DEF_ObjectDescriptor,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0,   /* No default value */
        "data-value-descriptor"
    },
    { ATF_NOFLAGS, 0, offsetof(struct EXTERNAL, encoding),
        -1,     /* Ambiguous tag (CHOICE) */
        0,
        &asn_DEF_EXTERNAL_encoding,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0,   /* No default value */
        "encoding"
    },
};
static const int asn_MAP_EXTERNAL_oms[] = { 0, 1, 2 };
static const ber_tlv_tag_t asn_DEF_EXTERNAL_tags[] = {
    (ASN_TAG_CLASS_UNIVERSAL | (8 << 2))
};
static const asn_TYPE_tag2member_t asn_MAP_EXTERNAL_tag2el[] = {
    { (ASN_TAG_CLASS_UNIVERSAL | (2 << 2)), 1, 0, 0 }, /* indirect-reference */
    { (ASN_TAG_CLASS_UNIVERSAL | (6 << 2)), 0, 0, 0 }, /* direct-reference */
    { (ASN_TAG_CLASS_UNIVERSAL | (7 << 2)), 2, 0, 0 }, /* data-value-descriptor */
    { (ASN_TAG_CLASS_CONTEXT | (0 << 2)), 3, 0, 0 },   /* single-ASN1-type */
    { (ASN_TAG_CLASS_CONTEXT | (1 << 2)), 3, 0, 0 },   /* octet-aligned */
    { (ASN_TAG_CLASS_CONTEXT | (2 << 2)), 3, 0, 0 }    /* arbitrary */
};
asn_SEQUENCE_specifics_t asn_SPC_EXTERNAL_specs = {
    sizeof(struct EXTERNAL),
    offsetof(struct EXTERNAL, _asn_ctx),
    asn_MAP_EXTERNAL_tag2el,
    6,      /* Count of tags in the map */
    asn_MAP_EXTERNAL_oms,   /* Optional members */
    3, 0,   /* Root/Additions */
    -1,     /* First extension addition */
};

asn_TYPE_operation_t asn_OP_EXTERNAL = {
    SEQUENCE_free,
    SEQUENCE_print,
    SEQUENCE_compare,
    EXTERNAL_decode_ber,
    EXTERNAL_encode_der,
    EXTERNAL_decode_xer,
    EXTERNAL_encode_xer,
#ifdef ASN_DISABLE_OER_SUPPORT
    0,
    0,
#else
    EXTERNAL_decode_oer,
    EXTERNAL_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef ASN_DISABLE_PER_SUPPORT
    0, 0, 0, 0,
#else
    EXTERNAL_decode_uper,
    EXTERNAL_encode_uper,
    EXTERNAL_decode_aper,
    EXTERNAL_encode_aper,
#endif  /* ASN_DISABLE_PER_SUPPORT */
    EXTERNAL_random_fill,
    0,  /* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
    EXTERNAL_decode_jer,
    EXTERNAL_encode_jer
#else
    0,
    0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};

/* The XML tag of an EXTERNAL without a name is SEQUENCE (X.680 12.36) */
asn_TYPE_descriptor_t asn_DEF_EXTERNAL = {
    "EXTERNAL",
    "SEQUENCE",
    &asn_OP_EXTERNAL,
    asn_DEF_EXTERNAL_tags,
    1,
    asn_DEF_EXTERNAL_tags,
    1,
    { 0, 0, EXTERNAL_constraint, 0, 0, 0 },
    asn_MBR_EXTERNAL,
    4,  /* Elements count */
    &asn_SPC_EXTERNAL_specs
};
