/*-
 * See TIME.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <TIME_type.h>

#ifndef ASN_DISABLE_OER_SUPPORT
static asn_dec_rval_t
TIME_decode_oer(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *ct, void **sptr,
                  const void *buf, size_t size) {
    (void)ctx;
    if(!ct) ct = td->encoding_constraints.oer_constraints;
    return asn_time_any_decode_oer(ct, sptr, buf, size);
}

static asn_enc_rval_t
TIME_encode_oer(const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *ct, const void *sptr,
                  asn_app_consume_bytes_f *cb, void *key) {
    if(!ct) ct = td->encoding_constraints.oer_constraints;
    return asn_time_any_encode_oer(td, ct, sptr, cb, key);
}
#endif

#ifndef ASN_DISABLE_PER_SUPPORT
static asn_dec_rval_t
TIME_decode_uper(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, void **sptr,
                   asn_per_data_t *pd) {
    (void)ctx;
    if(!ct) ct = td->encoding_constraints.per_constraints;
    return asn_time_any_decode_per(0, ct, sptr, pd);
}

static asn_enc_rval_t
TIME_encode_uper(const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, const void *sptr,
                   asn_per_outp_t *po) {
    if(!ct) ct = td->encoding_constraints.per_constraints;
    return asn_time_any_encode_per(0, td, ct, sptr, po);
}

static asn_dec_rval_t
TIME_decode_aper(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, void **sptr,
                   asn_per_data_t *pd) {
    (void)ctx;
    if(!ct) ct = td->encoding_constraints.per_constraints;
    return asn_time_any_decode_per(1, ct, sptr, pd);
}

static asn_enc_rval_t
TIME_encode_aper(const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, const void *sptr,
                   asn_per_outp_t *po) {
    if(!ct) ct = td->encoding_constraints.per_constraints;
    return asn_time_any_encode_per(1, td, ct, sptr, po);
}
#endif

static const ber_tlv_tag_t asn_DEF_TIME_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (14 << 2))
};

int
TIME_compare(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {
    return asn_time_compare(ASN_TIME_ANY, td, a, b);
}

int
TIME_default_cmp(const TIME_t *st, const uint8_t *defv, size_t deflen) {
    return asn_time_default_cmp(ASN_TIME_ANY, st, defv, deflen);
}

int
TIME_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    return asn_time_constraint(ASN_TIME_ANY, td, sptr, ctfailcb, app_key);
}

asn_dec_rval_t
TIME_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **sptr,
               const void *buf_ptr, size_t size, int tag_mode) {
    return asn_time_decode_ber(ASN_TIME_ANY, opt_codec_ctx, td, sptr, buf_ptr,
                               size, tag_mode);
}

asn_enc_rval_t
TIME_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
               int tag_mode, ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb,
               void *app_key) {
    return asn_time_encode_der(ASN_TIME_ANY, td, sptr, tag_mode, tag, cb, app_key);
}

asn_dec_rval_t
TIME_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **sptr,
               const char *opt_mname, const void *buf_ptr, size_t size) {
    return asn_time_decode_xer(ASN_TIME_ANY, opt_codec_ctx, td, sptr, opt_mname,
                               buf_ptr, size);
}

asn_enc_rval_t
TIME_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
               enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
               void *app_key) {
    return asn_time_encode_xer(ASN_TIME_ANY, td, sptr, ilevel, flags, cb, app_key);
}

asn_random_fill_result_t
TIME_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                const asn_encoding_constraints_t *constraints,
                size_t max_length) {
    return asn_time_random_fill(ASN_TIME_ANY, td, sptr, constraints, max_length);
}

static int
TIME_ioc_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                const void *bptr) {
    const TIME_t *v = (const TIME_t *)aptr;
    const TIME_t *r = (const TIME_t *)bptr;

    (void)td;
    if(!v && !r) return 0;
    if(!v || !r) return 1;
    return TIME_default_cmp(v, r->buf, r->size);
}

asn_TYPE_operation_t asn_OP_TIME = {
	OCTET_STRING_free,
	OCTET_STRING_print_utf8,
	TIME_compare,
	TIME_decode_ber,
	TIME_encode_der,
	TIME_decode_xer,
	TIME_encode_xer,
#ifndef ASN_DISABLE_OER_SUPPORT
    TIME_decode_oer,
    TIME_encode_oer,
#else
    0,
    0,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    TIME_decode_uper,
    TIME_encode_uper,
    TIME_decode_aper,
    TIME_encode_aper,
#else
    0,
    0,
    0,
    0,
#endif
	TIME_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	TIME_decode_jer,
	TIME_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	TIME_ioc_compare
};

asn_TYPE_descriptor_t asn_DEF_TIME = {
	"TIME",
	"TIME",	/* X.680 12.36, the XML tag */
	&asn_OP_TIME,
	asn_DEF_TIME_tags,
	sizeof(asn_DEF_TIME_tags) / sizeof(asn_DEF_TIME_tags[0]),
	asn_DEF_TIME_tags,
	sizeof(asn_DEF_TIME_tags) / sizeof(asn_DEF_TIME_tags[0]),
	{ 0, 0, TIME_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

static asn_TYPE_operation_t asn_OP_TIME_ioc = {
	OCTET_STRING_free,
	OCTET_STRING_print_utf8,
	TIME_ioc_compare,
	TIME_decode_ber,
	TIME_encode_der,
	TIME_decode_xer,
	TIME_encode_xer,
#ifndef ASN_DISABLE_OER_SUPPORT
    TIME_decode_oer,
    TIME_encode_oer,
#else
    0,
    0,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    TIME_decode_uper,
    TIME_encode_uper,
    TIME_decode_aper,
    TIME_encode_aper,
#else
    0,
    0,
    0,
    0,
#endif
	TIME_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	TIME_decode_jer,
	TIME_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	TIME_ioc_compare
};

asn_TYPE_descriptor_t asn_DEF_TIME_ioc = {
	"TIME",
	"TIME",	/* X.680 12.36, the XML tag */
	&asn_OP_TIME_ioc,
	asn_DEF_TIME_tags,
	sizeof(asn_DEF_TIME_tags) / sizeof(asn_DEF_TIME_tags[0]),
	asn_DEF_TIME_tags,
	sizeof(asn_DEF_TIME_tags) / sizeof(asn_DEF_TIME_tags[0]),
	{ 0, 0, TIME_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};
