/*-
 * See DATE.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <DATE.h>

#ifndef ASN_DISABLE_OER_SUPPORT
static asn_dec_rval_t
DATE_decode_oer(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *ct, void **sptr,
                  const void *buf, size_t size) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_oer(ASN_TIME_DATE, sptr, buf, size);
}

static asn_enc_rval_t
DATE_encode_oer(const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *ct, const void *sptr,
                  asn_app_consume_bytes_f *cb, void *key) {
    (void)ct;
    return asn_time_encode_oer(ASN_TIME_DATE, td, sptr, cb, key);
}
#endif

#ifndef ASN_DISABLE_PER_SUPPORT
static asn_dec_rval_t
DATE_decode_uper(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, void **sptr,
                   asn_per_data_t *pd) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_per(ASN_TIME_DATE, 0, sptr, pd);
}

static asn_enc_rval_t
DATE_encode_uper(const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, const void *sptr,
                   asn_per_outp_t *po) {
    (void)ct;
    return asn_time_encode_per(ASN_TIME_DATE, 0, td, sptr, po);
}

static asn_dec_rval_t
DATE_decode_aper(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, void **sptr,
                   asn_per_data_t *pd) {
    (void)ctx;
    (void)td;
    (void)ct;
    return asn_time_decode_per(ASN_TIME_DATE, 1, sptr, pd);
}

static asn_enc_rval_t
DATE_encode_aper(const asn_TYPE_descriptor_t *td,
                   const asn_per_constraints_t *ct, const void *sptr,
                   asn_per_outp_t *po) {
    (void)ct;
    return asn_time_encode_per(ASN_TIME_DATE, 1, td, sptr, po);
}
#endif

static const ber_tlv_tag_t asn_DEF_DATE_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (31 << 2))
};

int
DATE_compare(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {
    return asn_time_compare(ASN_TIME_DATE, td, a, b);
}

int
DATE_default_cmp(const DATE_t *st, const uint8_t *defv, size_t deflen) {
    return asn_time_default_cmp(ASN_TIME_DATE, st, defv, deflen);
}

int
DATE_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    return asn_time_constraint(ASN_TIME_DATE, td, sptr, ctfailcb, app_key);
}

asn_dec_rval_t
DATE_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **sptr,
               const void *buf_ptr, size_t size, int tag_mode) {
    return asn_time_decode_ber(ASN_TIME_DATE, opt_codec_ctx, td, sptr, buf_ptr,
                               size, tag_mode);
}

asn_enc_rval_t
DATE_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
               int tag_mode, ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb,
               void *app_key) {
    return asn_time_encode_der(ASN_TIME_DATE, td, sptr, tag_mode, tag, cb, app_key);
}

asn_dec_rval_t
DATE_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **sptr,
               const char *opt_mname, const void *buf_ptr, size_t size) {
    return asn_time_decode_xer(ASN_TIME_DATE, opt_codec_ctx, td, sptr, opt_mname,
                               buf_ptr, size);
}

asn_enc_rval_t
DATE_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
               enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
               void *app_key) {
    return asn_time_encode_xer(ASN_TIME_DATE, td, sptr, ilevel, flags, cb, app_key);
}

asn_random_fill_result_t
DATE_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                const asn_encoding_constraints_t *constraints,
                size_t max_length) {
    return asn_time_random_fill(ASN_TIME_DATE, td, sptr, constraints, max_length);
}

static int
DATE_ioc_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                const void *bptr) {
    const DATE_t *v = (const DATE_t *)aptr;
    const DATE_t *r = (const DATE_t *)bptr;

    (void)td;
    if(!v && !r) return 0;
    if(!v || !r) return 1;
    return DATE_default_cmp(v, r->buf, r->size);
}

asn_TYPE_operation_t asn_OP_DATE = {
	OCTET_STRING_free,
	OCTET_STRING_print_utf8,
	DATE_compare,
	DATE_decode_ber,
	DATE_encode_der,
	DATE_decode_xer,
	DATE_encode_xer,
#ifndef ASN_DISABLE_OER_SUPPORT
    DATE_decode_oer,
    DATE_encode_oer,
#else
    0,
    0,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    DATE_decode_uper,
    DATE_encode_uper,
    DATE_decode_aper,
    DATE_encode_aper,
#else
    0,
    0,
    0,
    0,
#endif
	DATE_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	DATE_decode_jer,
	DATE_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	DATE_ioc_compare
};

asn_TYPE_descriptor_t asn_DEF_DATE = {
	"DATE",
	"DATE",	/* X.680 12.36, the XML tag */
	&asn_OP_DATE,
	asn_DEF_DATE_tags,
	sizeof(asn_DEF_DATE_tags) / sizeof(asn_DEF_DATE_tags[0]),
	asn_DEF_DATE_tags,
	sizeof(asn_DEF_DATE_tags) / sizeof(asn_DEF_DATE_tags[0]),
	{ 0, 0, DATE_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

static asn_TYPE_operation_t asn_OP_DATE_ioc = {
	OCTET_STRING_free,
	OCTET_STRING_print_utf8,
	DATE_ioc_compare,
	DATE_decode_ber,
	DATE_encode_der,
	DATE_decode_xer,
	DATE_encode_xer,
#ifndef ASN_DISABLE_OER_SUPPORT
    DATE_decode_oer,
    DATE_encode_oer,
#else
    0,
    0,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    DATE_decode_uper,
    DATE_encode_uper,
    DATE_decode_aper,
    DATE_encode_aper,
#else
    0,
    0,
    0,
    0,
#endif
	DATE_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	DATE_decode_jer,
	DATE_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	DATE_ioc_compare
};

asn_TYPE_descriptor_t asn_DEF_DATE_ioc = {
	"DATE",
	"DATE",	/* X.680 12.36, the XML tag */
	&asn_OP_DATE_ioc,
	asn_DEF_DATE_tags,
	sizeof(asn_DEF_DATE_tags) / sizeof(asn_DEF_DATE_tags[0]),
	asn_DEF_DATE_tags,
	sizeof(asn_DEF_DATE_tags) / sizeof(asn_DEF_DATE_tags[0]),
	{ 0, 0, DATE_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};
