/*-
 * See TIME-OF-DAY.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <TIME-OF-DAY.h>

#ifndef ASN_DISABLE_OER_SUPPORT
static asn_dec_rval_t
TIME_OF_DAY_decode_oer(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *ct, void **sptr,
                  const void *buf, size_t size) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_oer(ASN_TIME_TIME_OF_DAY, sptr, buf, size);
}

static asn_enc_rval_t
TIME_OF_DAY_encode_oer(const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *ct, const void *sptr,
                  asn_app_consume_bytes_f *cb, void *key) {
    (void)ct;
    return asn_time_encode_oer(ASN_TIME_TIME_OF_DAY, td, sptr, cb, key);
}
#endif

#ifndef ASN_DISABLE_PER_SUPPORT
static asn_dec_rval_t
TIME_OF_DAY_decode_uper(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, void **sptr,
                   asn_per_data_t *pd) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_per(ASN_TIME_TIME_OF_DAY, 0, sptr, pd);
}

static asn_enc_rval_t
TIME_OF_DAY_encode_uper(const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, const void *sptr,
                   asn_per_outp_t *po) {
    (void)ct;
    return asn_time_encode_per(ASN_TIME_TIME_OF_DAY, 0, td, sptr, po);
}

static asn_dec_rval_t
TIME_OF_DAY_decode_aper(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, void **sptr,
                   asn_per_data_t *pd) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_per(ASN_TIME_TIME_OF_DAY, 1, sptr, pd);
}

static asn_enc_rval_t
TIME_OF_DAY_encode_aper(const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, const void *sptr,
                   asn_per_outp_t *po) {
    (void)ct;
    return asn_time_encode_per(ASN_TIME_TIME_OF_DAY, 1, td, sptr, po);
}
#endif

static const ber_tlv_tag_t asn_DEF_TIME_OF_DAY_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (32 << 2))
};

int
TIME_OF_DAY_compare(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {
    return asn_time_compare(ASN_TIME_TIME_OF_DAY, td, a, b);
}

int
TIME_OF_DAY_default_cmp(const TIME_OF_DAY_t *st, const uint8_t *defv, size_t deflen) {
    return asn_time_default_cmp(ASN_TIME_TIME_OF_DAY, st, defv, deflen);
}

int
TIME_OF_DAY_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                       asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    return asn_time_constraint(ASN_TIME_TIME_OF_DAY, td, sptr, ctfailcb, app_key);
}

asn_dec_rval_t
TIME_OF_DAY_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **sptr,
               const void *buf_ptr, size_t size, int tag_mode) {
    return asn_time_decode_ber(ASN_TIME_TIME_OF_DAY, opt_codec_ctx, td, sptr, buf_ptr,
                               size, tag_mode);
}

asn_enc_rval_t
TIME_OF_DAY_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
               int tag_mode, ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb,
               void *app_key) {
    return asn_time_encode_der(ASN_TIME_TIME_OF_DAY, td, sptr, tag_mode, tag, cb, app_key);
}

asn_dec_rval_t
TIME_OF_DAY_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **sptr,
               const char *opt_mname, const void *buf_ptr, size_t size) {
    return asn_time_decode_xer(ASN_TIME_TIME_OF_DAY, opt_codec_ctx, td, sptr, opt_mname,
                               buf_ptr, size);
}

asn_enc_rval_t
TIME_OF_DAY_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
               enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
               void *app_key) {
    return asn_time_encode_xer(ASN_TIME_TIME_OF_DAY, td, sptr, ilevel, flags, cb, app_key);
}

asn_random_fill_result_t
TIME_OF_DAY_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                const asn_encoding_constraints_t *constraints,
                size_t max_length) {
    return asn_time_random_fill(ASN_TIME_TIME_OF_DAY, td, sptr, constraints, max_length);
}

static int
TIME_OF_DAY_ioc_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                const void *bptr) {
    const TIME_OF_DAY_t *v = (const TIME_OF_DAY_t *)aptr;
    const TIME_OF_DAY_t *r = (const TIME_OF_DAY_t *)bptr;

    (void)td;
    if(!v && !r) return 0;
    if(!v || !r) return 1;
    return TIME_OF_DAY_default_cmp(v, r->buf, r->size);
}

asn_TYPE_operation_t asn_OP_TIME_OF_DAY = {
	OCTET_STRING_free,
	OCTET_STRING_print_utf8,
	TIME_OF_DAY_compare,
	TIME_OF_DAY_decode_ber,
	TIME_OF_DAY_encode_der,
	TIME_OF_DAY_decode_xer,
	TIME_OF_DAY_encode_xer,
#ifndef ASN_DISABLE_OER_SUPPORT
    TIME_OF_DAY_decode_oer,
    TIME_OF_DAY_encode_oer,
#else
    0,
    0,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    TIME_OF_DAY_decode_uper,
    TIME_OF_DAY_encode_uper,
    TIME_OF_DAY_decode_aper,
    TIME_OF_DAY_encode_aper,
#else
    0,
    0,
    0,
    0,
#endif
	TIME_OF_DAY_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	TIME_OF_DAY_decode_jer,
	TIME_OF_DAY_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	TIME_OF_DAY_ioc_compare
};

asn_TYPE_descriptor_t asn_DEF_TIME_OF_DAY = {
	"TIME-OF-DAY",
	"TIME_OF_DAY",	/* X.680 12.36, the XML tag */
	&asn_OP_TIME_OF_DAY,
	asn_DEF_TIME_OF_DAY_tags,
	sizeof(asn_DEF_TIME_OF_DAY_tags) / sizeof(asn_DEF_TIME_OF_DAY_tags[0]),
	asn_DEF_TIME_OF_DAY_tags,
	sizeof(asn_DEF_TIME_OF_DAY_tags) / sizeof(asn_DEF_TIME_OF_DAY_tags[0]),
	{ 0, 0, TIME_OF_DAY_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

static asn_TYPE_operation_t asn_OP_TIME_OF_DAY_ioc = {
	OCTET_STRING_free,
	OCTET_STRING_print_utf8,
	TIME_OF_DAY_ioc_compare,
	TIME_OF_DAY_decode_ber,
	TIME_OF_DAY_encode_der,
	TIME_OF_DAY_decode_xer,
	TIME_OF_DAY_encode_xer,
#ifndef ASN_DISABLE_OER_SUPPORT
    TIME_OF_DAY_decode_oer,
    TIME_OF_DAY_encode_oer,
#else
    0,
    0,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    TIME_OF_DAY_decode_uper,
    TIME_OF_DAY_encode_uper,
    TIME_OF_DAY_decode_aper,
    TIME_OF_DAY_encode_aper,
#else
    0,
    0,
    0,
    0,
#endif
	TIME_OF_DAY_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	TIME_OF_DAY_decode_jer,
	TIME_OF_DAY_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	TIME_OF_DAY_ioc_compare
};

asn_TYPE_descriptor_t asn_DEF_TIME_OF_DAY_ioc = {
	"TIME-OF-DAY",
	"TIME_OF_DAY",	/* X.680 12.36, the XML tag */
	&asn_OP_TIME_OF_DAY_ioc,
	asn_DEF_TIME_OF_DAY_tags,
	sizeof(asn_DEF_TIME_OF_DAY_tags) / sizeof(asn_DEF_TIME_OF_DAY_tags[0]),
	asn_DEF_TIME_OF_DAY_tags,
	sizeof(asn_DEF_TIME_OF_DAY_tags) / sizeof(asn_DEF_TIME_OF_DAY_tags[0]),
	{ 0, 0, TIME_OF_DAY_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};
