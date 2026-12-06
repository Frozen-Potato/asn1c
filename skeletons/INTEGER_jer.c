/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <INTEGER.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

/*
 * X.697 20: INTEGER is a JSON number without fraction or exponent.
 * The value is converted to and from decimal text of any length (the
 * INTEGER_t is a big-endian two's complement byte string), so values wider
 * than intmax_t are not an error.
 */

static enum jer_pbd_rval
INTEGER__jer_body_decode(const asn_TYPE_descriptor_t *td, void *sptr,
                         const void *chunk_buf, size_t chunk_size) {
    const char *p = (const char *)chunk_buf;
    const char *end = p + chunk_size;
    const char *digits;
    int negative = 0;

    (void)td;

    p += jer_whitespace_span(p, chunk_size);
    if(p < end && *p == '-') {
        negative = 1;
        p++;
    }
    digits = p;
    while(p < end && *p >= '0' && *p <= '9') p++;
    if(p == digits) return JPBD_BROKEN_ENCODING;  /* No digits */
    /* JSON forbids leading zeroes; fractions and exponents are not INTEGERs. */
    if(digits[0] == '0' && p - digits > 1) return JPBD_BROKEN_ENCODING;
    if(jer_whitespace_span(p, (size_t)(end - p)) != (size_t)(end - p))
        return JPBD_BROKEN_ENCODING;

    return INTEGER__set_decimal((INTEGER_t *)sptr, digits, (size_t)(p - digits),
                                negative)
               ? JPBD_SYSTEM_FAILURE
               : JPBD_BODY_CONSUMED;
}

asn_dec_rval_t
INTEGER_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td,
                   const asn_jer_constraints_t *constraints, void **sptr,
                   const void *buf_ptr, size_t size) {
    (void)constraints;
    return jer_decode_primitive(opt_codec_ctx, td, sptr, sizeof(INTEGER_t),
                                buf_ptr, size, INTEGER__jer_body_decode);
}

asn_enc_rval_t
INTEGER_encode_jer(const asn_TYPE_descriptor_t *td,
                   const asn_jer_constraints_t *constraints, const void *sptr,
                   int ilevel, enum jer_encoder_flags_e flags,
                   asn_app_consume_bytes_f *cb, void *app_key) {
    const INTEGER_t *st = (const INTEGER_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    intmax_t value;

    (void)td;
    (void)constraints;
    (void)ilevel;
    (void)flags;

    if(!st || !st->buf || !st->size) ASN__ENCODE_FAILED;

    if(asn_INTEGER2imax(st, &value) == 0) {
        er.encoded = asn__format_to_callback(cb, app_key, "%" ASN_PRIdMAX,
                                             value);
        if(er.encoded < 0) ASN__ENCODE_FAILED;
        ASN__ENCODED_OK(er);
    }

    /* Wider than intmax_t: decimal text of any length. */
    er.encoded = INTEGER__print_decimal(st, cb, app_key);
    if(er.encoded < 0) ASN__ENCODE_FAILED;
    ASN__ENCODED_OK(er);
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
