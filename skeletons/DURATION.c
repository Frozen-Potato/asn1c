/*-
 * See DURATION.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <DURATION.h>

#ifndef ASN_DISABLE_OER_SUPPORT
static asn_dec_rval_t
DURATION_decode_oer(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *ct, void **sptr,
                  const void *buf, size_t size) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_oer(ASN_TIME_DURATION, sptr, buf, size);
}

static asn_enc_rval_t
DURATION_encode_oer(const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *ct, const void *sptr,
                  asn_app_consume_bytes_f *cb, void *key) {
    (void)ct;
    return asn_time_encode_oer(ASN_TIME_DURATION, td, sptr, cb, key);
}
#endif

#ifndef ASN_DISABLE_PER_SUPPORT
static asn_dec_rval_t
DURATION_decode_uper(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, void **sptr,
                   asn_per_data_t *pd) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_per(ASN_TIME_DURATION, 0, sptr, pd);
}

static asn_enc_rval_t
DURATION_encode_uper(const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, const void *sptr,
                   asn_per_outp_t *po) {
    (void)ct;
    return asn_time_encode_per(ASN_TIME_DURATION, 0, td, sptr, po);
}

static asn_dec_rval_t
DURATION_decode_aper(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, void **sptr,
                   asn_per_data_t *pd) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_per(ASN_TIME_DURATION, 1, sptr, pd);
}

static asn_enc_rval_t
DURATION_encode_aper(const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, const void *sptr,
                   asn_per_outp_t *po) {
    (void)ct;
    return asn_time_encode_per(ASN_TIME_DURATION, 1, td, sptr, po);
}
#endif

static const ber_tlv_tag_t asn_DEF_DURATION_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (34 << 2))
};

int
DURATION_compare(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {
    return asn_time_compare(ASN_TIME_DURATION, td, a, b);
}

int
DURATION_default_cmp(const DURATION_t *st, const uint8_t *defv, size_t deflen) {
    return asn_time_default_cmp(ASN_TIME_DURATION, st, defv, deflen);
}

int
DURATION_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                    asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    return asn_time_constraint(ASN_TIME_DURATION, td, sptr, ctfailcb, app_key);
}

asn_dec_rval_t
DURATION_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **sptr,
               const void *buf_ptr, size_t size, int tag_mode) {
    return asn_time_decode_ber(ASN_TIME_DURATION, opt_codec_ctx, td, sptr, buf_ptr,
                               size, tag_mode);
}

asn_enc_rval_t
DURATION_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
               int tag_mode, ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb,
               void *app_key) {
    return asn_time_encode_der(ASN_TIME_DURATION, td, sptr, tag_mode, tag, cb, app_key);
}

asn_dec_rval_t
DURATION_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **sptr,
               const char *opt_mname, const void *buf_ptr, size_t size) {
    return asn_time_decode_xer(ASN_TIME_DURATION, opt_codec_ctx, td, sptr, opt_mname,
                               buf_ptr, size);
}

asn_enc_rval_t
DURATION_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
               enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
               void *app_key) {
    return asn_time_encode_xer(ASN_TIME_DURATION, td, sptr, ilevel, flags, cb, app_key);
}

asn_random_fill_result_t
DURATION_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                const asn_encoding_constraints_t *constraints,
                size_t max_length) {
    return asn_time_random_fill(ASN_TIME_DURATION, td, sptr, constraints, max_length);
}

static int
DURATION_ioc_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                const void *bptr) {
    const DURATION_t *v = (const DURATION_t *)aptr;
    const DURATION_t *r = (const DURATION_t *)bptr;

    (void)td;
    if(!v && !r) return 0;
    if(!v || !r) return 1;
    return DURATION_default_cmp(v, r->buf, r->size);
}

asn_TYPE_operation_t asn_OP_DURATION = {
	OCTET_STRING_free,
	OCTET_STRING_print_utf8,
	DURATION_compare,
	DURATION_decode_ber,
	DURATION_encode_der,
	DURATION_decode_xer,
	DURATION_encode_xer,
#ifndef ASN_DISABLE_OER_SUPPORT
    DURATION_decode_oer,
    DURATION_encode_oer,
#else
    0,
    0,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    DURATION_decode_uper,
    DURATION_encode_uper,
    DURATION_decode_aper,
    DURATION_encode_aper,
#else
    0,
    0,
    0,
    0,
#endif
	DURATION_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	DURATION_decode_jer,
	DURATION_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	DURATION_ioc_compare
};

asn_TYPE_descriptor_t asn_DEF_DURATION = {
	"DURATION",
	"DURATION",	/* X.680 12.36, the XML tag */
	&asn_OP_DURATION,
	asn_DEF_DURATION_tags,
	sizeof(asn_DEF_DURATION_tags) / sizeof(asn_DEF_DURATION_tags[0]),
	asn_DEF_DURATION_tags,
	sizeof(asn_DEF_DURATION_tags) / sizeof(asn_DEF_DURATION_tags[0]),
	{ 0, 0, DURATION_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

static asn_TYPE_operation_t asn_OP_DURATION_ioc = {
	OCTET_STRING_free,
	OCTET_STRING_print_utf8,
	DURATION_ioc_compare,
	DURATION_decode_ber,
	DURATION_encode_der,
	DURATION_decode_xer,
	DURATION_encode_xer,
#ifndef ASN_DISABLE_OER_SUPPORT
    DURATION_decode_oer,
    DURATION_encode_oer,
#else
    0,
    0,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    DURATION_decode_uper,
    DURATION_encode_uper,
    DURATION_decode_aper,
    DURATION_encode_aper,
#else
    0,
    0,
    0,
    0,
#endif
	DURATION_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	DURATION_decode_jer,
	DURATION_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	DURATION_ioc_compare
};

asn_TYPE_descriptor_t asn_DEF_DURATION_ioc = {
	"DURATION",
	"DURATION",	/* X.680 12.36, the XML tag */
	&asn_OP_DURATION_ioc,
	asn_DEF_DURATION_tags,
	sizeof(asn_DEF_DURATION_tags) / sizeof(asn_DEF_DURATION_tags[0]),
	asn_DEF_DURATION_tags,
	sizeof(asn_DEF_DURATION_tags) / sizeof(asn_DEF_DURATION_tags[0]),
	{ 0, 0, DURATION_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};
