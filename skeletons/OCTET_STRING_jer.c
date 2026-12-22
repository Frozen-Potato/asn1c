/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <OCTET_STRING.h>
#include <asn_codecs_prim.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

/*
 * X.697 22: OCTET STRING is a JSON string of upper-case hexadecimal digits.
 * The character string types derived from OCTET STRING are JSON strings
 * with the JSON escapes (the _utf8 pair: the octets are UTF-8 text; the
 * _latin1 pair: each octet is one character U+0000..U+00FF).
 *
 * Decoding keeps no state between calls: the tokenizer hands a string
 * over only when it is complete (see jer_decode_primitive()), the result is
 * assembled in a private buffer and swapped into the structure at the very
 * end. A call that returns RC_WMORE or RC_FAIL leaves the octets untouched.
 */

/*
 * Replace the contents of the string with a freshly allocated buffer.
 */
static void
OCTET_STRING__jer_store(OCTET_STRING_t *st, uint8_t *buf, size_t size) {
    if(st->buf) FREEMEM(st->buf);
    st->buf = buf;
    st->size = size;
}

static const char base64_alphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static asn_enc_rval_t
OCTET_STRING__encode_jer_base64(const asn_TYPE_descriptor_t *td,
                              const void *sptr,
                              asn_app_consume_bytes_f *cb, void *app_key) {
    const OCTET_STRING_t *st = sptr;
    asn_enc_rval_t er = {0, 0, 0};
    char scratch[64];
    size_t i = 0, n = 0;

    if(st->size > ((size_t)RSSIZE_MAX - 2) / 4 * 3) ASN__ENCODE_FAILED;
    ASN__CALLBACK("\"", 1);
    while(i < st->size) {
        unsigned a = st->buf[i++];
        int have_b = i < st->size;
        unsigned b = have_b ? st->buf[i++] : 0;
        int have_c = i < st->size;
        unsigned c = have_c ? st->buf[i++] : 0;
        scratch[n++] = base64_alphabet[a >> 2];
        scratch[n++] = base64_alphabet[((a & 3) << 4) | (b >> 4)];
        scratch[n++] = have_b ? base64_alphabet[((b & 15) << 2) | (c >> 6)] : '=';
        scratch[n++] = have_c ? base64_alphabet[c & 63] : '=';
        if(n == sizeof(scratch)) {
            ASN__CALLBACK(scratch, n);
            n = 0;
        }
    }
    if(n) {
        ASN__CALLBACK(scratch, n);
    }
    ASN__CALLBACK("\"", 1);
    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

asn_enc_rval_t
OCTET_STRING_encode_jer(const asn_TYPE_descriptor_t *td,
                        const asn_jer_constraints_t *constraints,
                        const void *sptr, int ilevel,
                        enum jer_encoder_flags_e flags,
                        asn_app_consume_bytes_f *cb, void *app_key) {
    static const char h2c[] = "0123456789ABCDEF";
    const OCTET_STRING_t *st = (const OCTET_STRING_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    char scratch[64];
    size_t i, n = 0;

    (void)ilevel;
    (void)flags;

    if(!st || (!st->buf && st->size)) ASN__ENCODE_FAILED;
    if(!constraints) constraints = td->encoding_constraints.jer_constraints;
    if(constraints && (constraints->flags & ASN_JER_BASE64))
        return OCTET_STRING__encode_jer_base64(td, st, cb, app_key);

    ASN__CALLBACK("\"", 1);
    for(i = 0; i < st->size; i++) {
        if(n + 2 > sizeof(scratch)) {
            ASN__CALLBACK(scratch, n);
            n = 0;
        }
        scratch[n++] = h2c[(st->buf[i] >> 4) & 0x0F];
        scratch[n++] = h2c[st->buf[i] & 0x0F];
    }
    if(n) {
        ASN__CALLBACK(scratch, n);
    }
    ASN__CALLBACK("\"", 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

/*
 * Common encoder of the string types. With latin1 each octet is a
 * character (escaped to UTF-8 above 0x7F); otherwise the octets are
 * UTF-8 text and only the characters JSON requires are escaped.
 */
static asn_enc_rval_t
OCTET_STRING__encode_jer_text(const asn_TYPE_descriptor_t *td,
                              const void *sptr, int latin1,
                              asn_app_consume_bytes_f *cb, void *app_key) {
    const OCTET_STRING_t *st = (const OCTET_STRING_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    const uint8_t *buf, *end, *ss;

    if(!st || (!st->buf && st->size)) ASN__ENCODE_FAILED;

    buf = st->buf;
    end = buf ? buf + st->size : buf;    /* empty value: no NULL + 0 */
    ASN__CALLBACK("\"", 1);
    for(ss = buf; buf < end; buf++) {
        unsigned ch = *buf;
        if(ch >= 0x20 && ch != '"' && ch != '\\' && (ch < 0x80 || !latin1))
            continue;  /* Verbatim */
        if(buf > ss) {
            ASN__CALLBACK(ss, buf - ss);
        }
        {
            ssize_t w = jer_write_escaped_codepoint(ch, cb, app_key);
            if(w < 0) goto cb_failed;
            er.encoded += w;
        }
        ss = buf + 1;
    }
    if(buf > ss) {
        ASN__CALLBACK(ss, buf - ss);
    }
    ASN__CALLBACK("\"", 1);
    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

asn_enc_rval_t
OCTET_STRING_encode_jer_utf8(const asn_TYPE_descriptor_t *td,
                             const asn_jer_constraints_t *constraints,
                             const void *sptr, int ilevel,
                             enum jer_encoder_flags_e flags,
                             asn_app_consume_bytes_f *cb, void *app_key) {
    (void)constraints;
    (void)ilevel;
    (void)flags;
    return OCTET_STRING__encode_jer_text(td, sptr, 0, cb, app_key);
}

asn_enc_rval_t
OCTET_STRING_encode_jer_latin1(const asn_TYPE_descriptor_t *td,
                               const asn_jer_constraints_t *constraints,
                               const void *sptr, int ilevel,
                               enum jer_encoder_flags_e flags,
                               asn_app_consume_bytes_f *cb, void *app_key) {
    (void)constraints;
    (void)ilevel;
    (void)flags;
    return OCTET_STRING__encode_jer_text(td, sptr, 1, cb, app_key);
}

static int
OCTET_STRING__hexval(int ch) {
    if(ch >= '0' && ch <= '9') return ch - '0';
    if(ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    if(ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    return -1;
}

/* Hexadecimal digits only; an odd digit count is an error. */
static enum jer_pbd_rval
OCTET_STRING__jer_body_hex(const asn_TYPE_descriptor_t *td, void *sptr,
                           const void *chunk_buf, size_t chunk_size) {
    const char *span;
    size_t spn, n, i;
    uint8_t *content, *buf;

    (void)td;
    if(jer_string_span(chunk_buf, chunk_size, &span, &spn))
        return JPBD_BROKEN_ENCODING;
    /* X.697 25.3 NOTE: escapes are allowed in every JSON string. */
    if(jer_unescape(span, spn, JER_UNESC_UTF8, &content, &n))
        return JPBD_BROKEN_ENCODING;
    if(n & 1) {
        FREEMEM(content);
        return JPBD_BROKEN_ENCODING;
    }
    buf = (uint8_t *)MALLOC(n / 2 + 1);
    if(!buf) {
        FREEMEM(content);
        return JPBD_SYSTEM_FAILURE;
    }
    for(i = 0; i < n; i += 2) {
        int hi = OCTET_STRING__hexval(content[i]);
        int lo = OCTET_STRING__hexval(content[i + 1]);
        if(hi < 0 || lo < 0) {
            FREEMEM(content);
            FREEMEM(buf);
            return JPBD_BROKEN_ENCODING;
        }
        buf[i / 2] = (uint8_t)((hi << 4) | lo);
    }
    FREEMEM(content);
    buf[n / 2] = 0;  /* Courtesy termination */
    OCTET_STRING__jer_store((OCTET_STRING_t *)sptr, buf, n / 2);
    return JPBD_BODY_CONSUMED;
}

static enum jer_pbd_rval
OCTET_STRING__jer_body_base64(const asn_TYPE_descriptor_t *td, void *sptr,
                             const void *chunk_buf, size_t chunk_size) {
    const char *span;
    size_t span_size, size, i, written = 0;
    uint8_t *content;
    unsigned q[4], used = 0;
    int padded = 0;

    (void)td;
    if(jer_string_span(chunk_buf, chunk_size, &span, &span_size)
       || jer_unescape(span, span_size, JER_UNESC_UTF8, &content, &size))
        return JPBD_BROKEN_ENCODING;

    for(i = 0; i < size; i++) {
        unsigned ch = content[i];
        const char *digit = ch && ch < 128 ? strchr(base64_alphabet, ch) : NULL;
        if(!digit && ch != '=') goto malformed;
        if(padded) goto malformed;
        q[used++] = digit ? (unsigned)(digit - base64_alphabet) : 64;
        if(used != 4) continue;
        if(q[0] == 64 || q[1] == 64
           || (q[2] == 64 && (q[3] != 64 || (q[1] & 15)))
           || (q[2] != 64 && q[3] == 64 && (q[2] & 3)))
            goto malformed;
        content[written++] = (uint8_t)((q[0] << 2) | (q[1] >> 4));
        if(q[2] != 64)
            content[written++] = (uint8_t)((q[1] << 4) | (q[2] >> 2));
        if(q[3] != 64)
            content[written++] = (uint8_t)((q[2] << 6) | q[3]);
        padded = q[3] == 64;
        used = 0;
    }
    if(used) goto malformed;
    content[written] = 0;
    OCTET_STRING__jer_store((OCTET_STRING_t *)sptr, content, written);
    return JPBD_BODY_CONSUMED;

malformed:
    FREEMEM(content);
    return JPBD_BROKEN_ENCODING;
}

static enum jer_pbd_rval
OCTET_STRING__jer_body_text(void *sptr, const void *chunk_buf,
                            size_t chunk_size,
                            enum jer_unescape_mode_e mode) {
    const char *content;
    size_t n, out_size;
    uint8_t *buf;

    if(jer_string_span(chunk_buf, chunk_size, &content, &n))
        return JPBD_BROKEN_ENCODING;
    if(jer_unescape(content, n, mode, &buf, &out_size))
        return JPBD_BROKEN_ENCODING;
    OCTET_STRING__jer_store((OCTET_STRING_t *)sptr, buf, out_size);
    return JPBD_BODY_CONSUMED;
}

static enum jer_pbd_rval
OCTET_STRING__jer_body_utf8(const asn_TYPE_descriptor_t *td, void *sptr,
                            const void *chunk_buf, size_t chunk_size) {
    (void)td;
    return OCTET_STRING__jer_body_text(sptr, chunk_buf, chunk_size,
                                       JER_UNESC_UTF8);
}

static enum jer_pbd_rval
OCTET_STRING__jer_body_latin1(const asn_TYPE_descriptor_t *td, void *sptr,
                              const void *chunk_buf, size_t chunk_size) {
    (void)td;
    return OCTET_STRING__jer_body_text(sptr, chunk_buf, chunk_size,
                                       JER_UNESC_LATIN1);
}

static asn_dec_rval_t
OCTET_STRING__decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td, void **sptr,
                         const void *buf_ptr, size_t size,
                         jer_primitive_body_decoder_f *body) {
    const asn_OCTET_STRING_specifics_t *specs =
        td->specifics ? (const asn_OCTET_STRING_specifics_t *)td->specifics
                      : &asn_SPC_OCTET_STRING_specs;
    return jer_decode_primitive(opt_codec_ctx, td, sptr, specs->struct_size,
                                buf_ptr, size, body);
}

asn_dec_rval_t
OCTET_STRING_decode_jer_hex(const asn_codec_ctx_t *opt_codec_ctx,
                            const asn_TYPE_descriptor_t *td,
                            const asn_jer_constraints_t *constraints,
                            void **sptr, const void *buf_ptr, size_t size) {
    const asn_jer_constraints_t *cts = constraints;
    const char *input = (const char *)buf_ptr;
    size_t ws;

    if(!sptr || (!input && size) || (ssize_t)size < 0) ASN__DECODE_FAILED;
    if(!cts) cts = td->encoding_constraints.jer_constraints;
    if(cts && (cts->flags & ASN_JER_BASE64))
        return OCTET_STRING__decode_jer(opt_codec_ctx, td, sptr, buf_ptr,
                                        size, OCTET_STRING__jer_body_base64);
    ws = size ? jer_whitespace_span(input, size) : 0;
    if(ws == size && cts && (cts->flags & ASN_JER_CONTAINING)) {
        asn_dec_rval_t result = {RC_WMORE, 0};
        return result;
    }
    if(ws < size && input[ws] == '{') {
        const asn_OCTET_STRING_specifics_t *specs = td->specifics
            ? (const asn_OCTET_STRING_specifics_t *)td->specifics
            : &asn_SPC_OCTET_STRING_specs;
        const char *value;
        size_t length, consumed;
        OCTET_STRING_t *st;
        uint8_t *bytes;
        int r;
        asn_dec_rval_t result = {RC_FAIL, 0};

        if(!cts || !(cts->flags & ASN_JER_CONTAINING)) return result;
        r = jer_containing_span(input, size, &value, &length, &consumed);
        if(r == 0) result.code = RC_WMORE;
        if(r != 1) return result;
        bytes = (uint8_t *)MALLOC(length + 1);
        if(!bytes) return result;
        st = (OCTET_STRING_t *)*sptr;
        if(!st) {
            st = (OCTET_STRING_t *)CALLOC(1, specs->struct_size);
            if(!st) {
                FREEMEM(bytes);
                return result;
            }
            *sptr = st;
        }
        memcpy(bytes, value, length);
        bytes[length] = 0;
        OCTET_STRING__jer_store(st, bytes, length);
        result.code = RC_OK;
        result.consumed = consumed;
        return result;
    }
    return OCTET_STRING__decode_jer(opt_codec_ctx, td, sptr, buf_ptr, size,
                                    OCTET_STRING__jer_body_hex);
}

asn_dec_rval_t
OCTET_STRING_decode_jer_utf8(const asn_codec_ctx_t *opt_codec_ctx,
                             const asn_TYPE_descriptor_t *td,
                             const asn_jer_constraints_t *constraints,
                             void **sptr, const void *buf_ptr, size_t size) {
    (void)constraints;
    return OCTET_STRING__decode_jer(opt_codec_ctx, td, sptr, buf_ptr, size,
                                    OCTET_STRING__jer_body_utf8);
}

asn_dec_rval_t
OCTET_STRING_decode_jer_latin1(const asn_codec_ctx_t *opt_codec_ctx,
                               const asn_TYPE_descriptor_t *td,
                               const asn_jer_constraints_t *constraints,
                               void **sptr, const void *buf_ptr,
                               size_t size) {
    (void)constraints;
    return OCTET_STRING__decode_jer(opt_codec_ctx, td, sptr, buf_ptr, size,
                                    OCTET_STRING__jer_body_latin1);
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
