/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <stdlib.h>	/* for strtod(3) */
#include <math.h>
#include <float.h>
#include <errno.h>
#include <REAL.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

#ifndef	NAN
#define	NAN	(0.0/0.0)
#endif
#ifndef	INFINITY
#define	INFINITY	HUGE_VAL
#endif

/*
 * X.697 23: a finite REAL is a JSON number; the special values are the
 * JSON strings "INF", "-INF", "NaN" and "-0" (minus zero).
 * Private to this file (the XER table in REAL.c has different spellings).
 */
enum jer_srv_e { JSRV_NAN, JSRV_MINUS_INFINITY, JSRV_PLUS_INFINITY, JSRV_MINUS_ZERO };
static const struct jer_special_real_s {
    const char *string;  /* Without the quotes */
    size_t length;
} jer_special_real[] = {
#define	JSRV_SET(foo)	{ foo, sizeof(foo) - 1 }
    JSRV_SET("NaN"),
    JSRV_SET("-INF"),
    JSRV_SET("INF"),
    JSRV_SET("-0"),
#undef	JSRV_SET
};

/*
 * Emit the shortest decimal text that reads back as the same value (as a
 * float if is_float), in the fixed form of REAL__format_shortest(): plain
 * decimal notation for 1e-4 <= |d| < 1e16 (always with a decimal point), and
 * the exponent notation outside it ("1e100", "2.5e-7": lower case e, no plus
 * sign, no leading zeros), whatever the C library prints for %e or %g.
 */
ssize_t
REAL__jer_dump(double d, int is_float, asn_app_consume_bytes_f *cb,
               void *app_key) {
    char buf[64];
    const char *s;
    ssize_t len;

    if(d != d) {
        s = "\"NaN\"";
    } else if(d > DBL_MAX) {
        s = "\"INF\"";
    } else if(d < -DBL_MAX) {
        s = "\"-INF\"";
    } else if(d == 0.0) {
        s = (copysign(1.0, d) < 0.0) ? "\"-0\"" : "0.0";
    } else {
        s = 0;
    }
    if(s) {
        len = (ssize_t)strlen(s);
    } else {
        len = REAL__format_shortest(buf, sizeof(buf), d, is_float,
                                    REAL_FMT_JER);
        if(len < 0) return -1;
        s = buf;
    }
    return (cb(s, (size_t)len, app_key) < 0) ? -1 : len;
}

/*
 * A base-10 value (X.690 8.5.7, 8.5.8: NR1, NR2 or NR3 of ISO 6093) as the
 * JSON number that has the same digits: no plus sign, no leading zeros, a
 * full stop for the decimal mark, no empty fraction. The digits of the
 * mantissa and the exponent are copied, not converted through a double.
 * RETURN VALUES:
 *  length: written to out (room for st->size + 2 bytes is needed).
 *      -1: not a finite nonzero base-10 value (the caller goes the double way)
 */
static ssize_t
REAL__jer_decimal_text(const REAL_t *st, char *out) {
    const uint8_t *p, *end;
    char *o = out;
    int nonzero = 0, neg = 0;
    const uint8_t *ip, *fp, *ep;
    size_t il, fl, el = 0;
    int eneg = 0;

    if(st->size < 2 || (st->buf[0] & 0xC0) || (st->buf[0] & 0x3C)
       || (st->buf[0] & 0x03) == 0)
        return -1;
    p = st->buf + 1;
    end = st->buf + st->size;
    while(p < end && *p == ' ') p++;
    if(p < end && (*p == '+' || *p == '-')) neg = (*p++ == '-');
    ip = p;
    while(p < end && *p >= '0' && *p <= '9') p++;
    il = (size_t)(p - ip);
    fp = p;
    fl = 0;
    if(p < end && (*p == '.' || *p == ',')) {
        fp = ++p;
        while(p < end && *p >= '0' && *p <= '9') p++;
        fl = (size_t)(p - fp);
    }
    if(il + fl == 0) return -1;
    ep = p;
    if(p < end && (*p == 'E' || *p == 'e')) {
        p++;
        if(p < end && (*p == '+' || *p == '-')) eneg = (*p++ == '-');
        ep = p;
        while(p < end && *p >= '0' && *p <= '9') p++;
        el = (size_t)(p - ep);
        if(el == 0) return -1;
    }
    if(p != end) return -1;

    {
        size_t i;
        for(i = 0; i < il; i++) if(ip[i] != '0') nonzero = 1;
        for(i = 0; i < fl; i++) if(fp[i] != '0') nonzero = 1;
    }
    if(!nonzero) return -1;  /* Zero: X.697 23.1.2 and the special -0 */

    if(neg) *o++ = '-';
    while(il > 1 && *ip == '0') { ip++; il--; }
    if(il == 0) {
        *o++ = '0';
    } else {
        memcpy(o, ip, il);
        o += il;
    }
    if(fl) {
        *o++ = '.';
        memcpy(o, fp, fl);
        o += fl;
    }
    if(el) {
        *o++ = 'E';
        if(eneg) *o++ = '-';
        memcpy(o, ep, el);
        o += el;
    }
    return (ssize_t)(o - out);
}

/*
 * Whether the decimal contents are the NR3 form that X.690 11.3.2 requires
 * of CER and DER (mantissa digits, then "." and "E" right after them, as
 * asn_REAL_set_decimal() makes it): its digits are not what a reader of the
 * JSON text expects, so they are formatted, not copied.
 */
static int
REAL__jer_is_canonical_nr3(const REAL_t *st) {
    const uint8_t *p = st->buf + 1, *end = st->buf + st->size;

    if((st->buf[0] & 0x3F) != 0x03) return 0;
    if(p < end && *p == '-') p++;
    if(p >= end || *p < '1' || *p > '9') return 0;
    while(p < end && *p >= '0' && *p <= '9') p++;
    return p + 1 < end && p[0] == '.' && p[1] == 'E';
}

asn_enc_rval_t
REAL_encode_jer(const asn_TYPE_descriptor_t *td,
                const asn_jer_constraints_t *constraints, const void *sptr,
                int ilevel, enum jer_encoder_flags_e flags,
                asn_app_consume_bytes_f *cb, void *app_key) {
    const REAL_t *st = (const REAL_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    double d = 0.0;
    int have_d;
    const asn_jer_constraints_t *cts = constraints;

    if(!st || !st->buf)
        ASN__ENCODE_FAILED;
    /* A base 10 value beyond the range of a double is written by its digits */
    have_d = !asn_REAL2double(st, &d);
    if((!have_d || !REAL__binary_is_double(st)) && st->size > 1
       && (st->buf[0] & 0x80)) {
        /* X.697 23.3: a base 2 value beyond a double, by its exact digits */
        char *num = NULL;
        ssize_t len = REAL__format_binary(st, &num, REAL_FMT_JER);
        if(len < 0) ASN__ENCODE_FAILED;
        if(cb(num, (size_t)len, app_key) < 0) {
            FREEMEM(num);
            ASN__ENCODE_FAILED;
        }
        FREEMEM(num);
        er.encoded = len;
        ASN__ENCODED_OK(er);
    }
    if(!have_d && (st->size < 2 || (st->buf[0] & 0xC0)))
        ASN__ENCODE_FAILED;

    if(!cts && td) cts = td->encoding_constraints.jer_constraints;

    /*
     * X.697 23.1.2, 23.3: a base 2 value and zero are a JSON number; the
     * base 10 value of a type whose base is not 10 only is an object with
     * the single member base10Value (23.1.5, 23.4).
     */
    if(st->size > 1 && !(st->buf[0] & 0xC0)) {
        size_t nsize = st->size + 40;
        char *num = (char *)MALLOC(nsize);
        ssize_t len;
        if(!num) ASN__ENCODE_FAILED;
        /* The digits of the value are written, not a double (X.690 8.5.8) */
        len = REAL__jer_is_canonical_nr3(st)
            ? REAL__format_decimal(st, num, nsize, REAL_FMT_JER)
            : REAL__jer_decimal_text(st, num);
        if(len > 0) {
            int object = !(cts && (cts->flags & ASN_JER_REAL_BASE10_ONLY));
            int jmin = (flags & JER_F_MINIFIED);
            if(object) {
                ASN__CALLBACK("{", 1);
                if(!jmin) ASN__TEXT_INDENT(1, ilevel + 1);
                if(jmin) {
                    ASN__CALLBACK("\"base10Value\":", 14);
                } else {
                    ASN__CALLBACK("\"base10Value\": ", 15);
                }
            }
            ASN__CALLBACK(num, (size_t)len);
            if(object) {
                if(!jmin) ASN__TEXT_INDENT(1, ilevel);
                ASN__CALLBACK("}", 1);
            }
            FREEMEM(num);
            ASN__ENCODED_OK(er);
        cb_failed:
            FREEMEM(num);
            ASN__ENCODE_FAILED;
        }
        FREEMEM(num);
    }

    if(!have_d) ASN__ENCODE_FAILED;
    er.encoded = REAL__jer_dump(d, 0, cb, app_key);
    if(er.encoded < 0) ASN__ENCODE_FAILED;

    ASN__ENCODED_OK(er);
}

/*
 * Check the JSON number grammar:
 *   -? (0 | [1-9][0-9]*) ( . [0-9]+ )? ( [eE] [+-]? [0-9]+ )?
 * Returns the length of the number, or 0.
 */
static size_t
REAL__jer_scan_number(const char *p, const char *end) {
    const char *s = p;
    const char *digits;

    if(s < end && *s == '-') s++;
    digits = s;
    while(s < end && *s >= '0' && *s <= '9') s++;
    if(s == digits) return 0;
    if(digits[0] == '0' && s - digits > 1) return 0;  /* Leading zero */
    if(s < end && *s == '.') {
        const char *f = ++s;
        while(s < end && *s >= '0' && *s <= '9') s++;
        if(s == f) return 0;
    }
    if(s < end && (*s == 'e' || *s == 'E')) {
        const char *e;
        s++;
        if(s < end && (*s == '+' || *s == '-')) s++;
        e = s;
        while(s < end && *s >= '0' && *s <= '9') s++;
        if(s == e) return 0;
    }
    return (size_t)(s - p);
}

/*
 * Convert a checked JSON number to a double; 0 or the jer_pbd_rval to return.
 */
static int
REAL__jer_check_number(const char *p, size_t n, double *out, int decimal) {
    char *b;
    double value;

    b = (char *)MALLOC(n + 1);
    if(!b) return JPBD_SYSTEM_FAILURE;
    memcpy(b, p, n);
    b[n] = 0;
    errno = 0;
    value = strtod(b, 0);
    FREEMEM(b);
    if(value > DBL_MAX || value < -DBL_MAX) {
        if(decimal) { *out = value; return 0; }  /* A base 10 value: digits */
        return JPBD_DECODER_LIMIT;  /* Does not fit a double */
    }
    if(value == 0.0) {
        /* X.680 21: a nonzero number that underflows to zero is lost. */
        const char *q;
        for(q = p; q < p + n && *q != 'e' && *q != 'E'; q++)
            if(*q >= '1' && *q <= '9') {
                if(decimal) { *out = value; return 0; }
                return JPBD_DECODER_LIMIT;
            }
    }
    *out = value;
    return 0;
}

/*
 * X.697 23.3: a JSON number is a base 2 value, REAL_encode_jer() writes the
 * exact digits of one beyond a double. Read the number D x 10^X exactly as the
 * base 2 value N x 2^E, for any number of digits and any exponent that
 * REAL__set_binary_decimal() accepts (a number that is not a dyadic fraction
 * has no base 2 value, and one whose binary size would be out of proportion to
 * its text is not read: the work is bounded by the text). Returns 0 (st set),
 * 1 (no such value), -1 (system failure).
 */
static int
REAL__jer_exact_binary(REAL_t *st, const char *p, size_t n, int in_double) {
    const char *end = p + n;
    char *dg;
    size_t nd = 0, fl = 0, tz = 0, i;
    int neg = 0, started = 0, eneg = 0, ret;
    int64_t ex = 0, X;
    const char *q = p;

    if(q < end && *q == '-') { neg = 1; q++; }
    dg = (char *)MALLOC(n + 1);
    if(!dg) return -1;
    for(; q < end && *q >= '0' && *q <= '9'; q++) {
        if(*q != '0') started = 1;
        if(started) dg[nd++] = *q;
    }
    if(q < end && *q == '.') {
        for(q++; q < end && *q >= '0' && *q <= '9'; q++) {
            fl++;
            if(*q != '0') started = 1;
            if(started) dg[nd++] = *q;
        }
    }
    if(q < end && (*q == 'e' || *q == 'E')) {
        q++;
        if(q < end && (*q == '+' || *q == '-')) eneg = (*q++ == '-');
        for(; q < end && *q >= '0' && *q <= '9'; q++) {
            if(ex > 1000000000000000LL) { FREEMEM(dg); return 1; }
            ex = ex * 10 + (*q - '0');
        }
        if(eneg) ex = -ex;
    }
    while(nd > 0 && dg[nd - 1] == '0') { nd--; tz++; }
    if(nd == 0) { FREEMEM(dg); return 1; }
    X = ex - (int64_t)fl + (int64_t)tz;
    for(i = 0; i < nd; i++) if(dg[i] < '0' || dg[i] > '9') { FREEMEM(dg); return 1; }
    if(in_double && nd <= 15) {
        /* up to 15 digits: a dyadic fraction is a double, read through it */
        FREEMEM(dg);
        return 1;
    }
    if(in_double) {
        REAL_t tmp, dv;
        double d = strtod(p, 0);
        char sh[64];
        ssize_t shl = REAL__format_shortest(sh, sizeof(sh), d, 0, REAL_FMT_JER);
        if(shl == (ssize_t)n && memcmp(sh, p, n) == 0) {
            /* the text a double is written as: that double (the ambiguity of the format) */
            FREEMEM(dg);
            return 1;
        }
        memset(&tmp, 0, sizeof(tmp));
        memset(&dv, 0, sizeof(dv));
        ret = REAL__set_binary_decimal(&tmp, neg, dg, nd, X);
        FREEMEM(dg);
        if(ret == 0) {
            /* the number is what the double is: no need to keep more */
            if(asn_double2REAL(&dv, d) == 0
               && REAL_compare(0, &tmp, &dv) == 0) {
                ret = 1;
            } else {
                if(st->buf) FREEMEM(st->buf);
                st->buf = tmp.buf;
                st->size = tmp.size;
                tmp.buf = 0;
            }
        }
        if(tmp.buf) FREEMEM(tmp.buf);
        if(dv.buf) FREEMEM(dv.buf);
        return ret;
    }
    ret = REAL__set_binary_decimal(st, neg, dg, nd, X);
    FREEMEM(dg);
    return ret;
}

/* A JSON number whose digits before the exponent are not all zero. */
static int
REAL__jer_text_nonzero(const char *p, size_t n) {
    size_t i;
    for(i = 0; i < n && p[i] != 'e' && p[i] != 'E'; i++)
        if(p[i] >= '1' && p[i] <= '9') return 1;
    return 0;
}

/*
 * Store a JSON number as a base 10 value, in the NR1, NR2 or NR3 form
 * (X.690 8.5.8, ISO 6093) with the same digits.
 */
static enum jer_pbd_rval
REAL__jer_set_decimal(REAL_t *st, const char *p, size_t n) {
    uint8_t *buf;
    size_t i, o = 1;
    int has_frac = 0, has_exp = 0;
    const char *mant_end;

    buf = (uint8_t *)MALLOC(n + 4);
    if(!buf) return JPBD_SYSTEM_FAILURE;
    for(i = 0; i < n; i++) {
        if(p[i] == '.') has_frac = 1;
        if(p[i] == 'e' || p[i] == 'E') has_exp = 1;
    }
    buf[0] = has_exp ? 0x03 : (has_frac ? 0x02 : 0x01);
    mant_end = p + n;
    for(i = 0; i < n; i++)
        if(p[i] == 'e' || p[i] == 'E') { mant_end = p + i; break; }
    for(i = 0; p + i < mant_end; i++) buf[o++] = (uint8_t)p[i];
    if(has_exp) {
        const char *q = mant_end + 1;
        /* NR3 has a decimal mark in the mantissa */
        if(!has_frac) { buf[o++] = '.'; buf[o++] = '0'; }
        buf[o++] = 'E';
        if(*q == '+') q++;
        while(q < p + n) buf[o++] = (uint8_t)*q++;
    }
    buf[o] = 0;
    FREEMEM(st->buf);
    st->buf = buf;
    st->size = o;
    return JPBD_BODY_CONSUMED;
}

static enum jer_pbd_rval
REAL__jer_body_decode_base(const asn_TYPE_descriptor_t *td, void *sptr,
                           const void *chunk_buf, size_t chunk_size,
                           int base10) {
    REAL_t *st = (REAL_t *)sptr;
    const char *p = (const char *)chunk_buf;
    const char *end = p + chunk_size;
    double value;
    size_t n;

    (void)td;

    p += jer_whitespace_span(p, chunk_size);
    if(p >= end) return JPBD_BROKEN_ENCODING;

    if(*p == '"') {
        /* A JSON special real value: "INF", "-INF", "NaN", "-0". */
        const char *span;
        uint8_t *content;
        size_t span_size, content_size, i;
        if(jer_string_span(p, (size_t)(end - p), &span, &span_size))
            return JPBD_BROKEN_ENCODING;
        /* X.697 25.3 NOTE: escapes are allowed in every JSON string. */
        if(jer_unescape(span, span_size, JER_UNESC_UTF8, &content,
                        &content_size))
            return JPBD_BROKEN_ENCODING;
        for(i = 0; i < sizeof(jer_special_real) / sizeof(jer_special_real[0]);
            i++) {
            if(jer_special_real[i].length != content_size
               || memcmp(jer_special_real[i].string, content, content_size))
                continue;
            FREEMEM(content);
            switch((enum jer_srv_e)i) {
            case JSRV_NAN: value = NAN; break;
            case JSRV_MINUS_INFINITY: value = -INFINITY; break;
            case JSRV_PLUS_INFINITY: value = INFINITY; break;
            default: value = -0.0; break;
            }
            return asn_double2REAL(st, value) ? JPBD_SYSTEM_FAILURE
                                              : JPBD_BODY_CONSUMED;
        }
        FREEMEM(content);
        ASN_DEBUG("Unknown JSON special real value");
        return JPBD_BROKEN_ENCODING;
    }

    n = REAL__jer_scan_number(p, end);
    if(!n || jer_whitespace_span(p + n, (size_t)(end - (p + n)))
                 != (size_t)(end - (p + n)))
        return JPBD_BROKEN_ENCODING;

    {
        int ret = REAL__jer_check_number(p, n, &value, base10);
        if(ret == JPBD_DECODER_LIMIT && !base10) {
            /* a base 2 value beyond a double: its exact value (X.697 23.3) */
            int r = REAL__jer_exact_binary(st, p, n, 0);
            if(r == 0) return JPBD_BODY_CONSUMED;
            if(r < 0) return JPBD_SYSTEM_FAILURE;
        }
        if(ret) return (enum jer_pbd_rval)ret;
        if(!base10) {
            /* more digits than a double reads: the exact value, if it is not the double */
            int r = REAL__jer_exact_binary(st, p, n, 1);
            if(r == 0) return JPBD_BODY_CONSUMED;
            if(r < 0) return JPBD_SYSTEM_FAILURE;
        }
    }

    /*
     * X.697 23.1.2, 23.3: a JSON number is a base 2 value, zero or not;
     * 23.1.4: in a type whose base is 10 only it is a base 10 value (and
     * zero is plus zero, which has no base).
     */
    if(base10 && REAL__jer_text_nonzero(p, n))
        return REAL__jer_set_decimal(st, p, n);
    return asn_double2REAL(st, value) ? JPBD_SYSTEM_FAILURE
                                      : JPBD_BODY_CONSUMED;
}

static enum jer_pbd_rval
REAL__jer_body_decode(const asn_TYPE_descriptor_t *td, void *sptr,
                      const void *chunk_buf, size_t chunk_size) {
    return REAL__jer_body_decode_base(td, sptr, chunk_buf, chunk_size, 0);
}

static enum jer_pbd_rval
REAL__jer_body_decode10(const asn_TYPE_descriptor_t *td, void *sptr,
                        const void *chunk_buf, size_t chunk_size) {
    return REAL__jer_body_decode_base(td, sptr, chunk_buf, chunk_size, 1);
}

/*
 * X.697 23.4: a JSON object with the single member base10Value, a JSON
 * number: a base 10 value, kept with its digits (X.690 8.5.8). The buffer is
 * the whole object.
 */
static enum jer_pbd_rval
REAL__jer_object_decode(REAL_t *st, const char *p, size_t size) {
    jer_cursor_t cur;
    const char *key, *val, *key2, *val2;
    size_t key_size, val_size, key2_size, val2_size;
    double value;
    int ret;

    if(jer_object_open(&cur, p, size)) return JPBD_BROKEN_ENCODING;
    if(jer_object_next(&cur, &key, &key_size, &val, &val_size) != 1
       || !jer_key_equals(key, key_size, "base10Value")
       || jer_object_next(&cur, &key2, &key2_size, &val2, &val2_size) != 0
       || REAL__jer_scan_number(val, val + val_size) != val_size)
        return JPBD_BROKEN_ENCODING;
    ret = REAL__jer_check_number(val, val_size, &value, 1);
    if(ret) return (enum jer_pbd_rval)ret;
    if(!REAL__jer_text_nonzero(val, val_size))  /* Zero is no base 10 value (X.697 23.1.2) */
        return asn_double2REAL(st, value) ? JPBD_SYSTEM_FAILURE
                                          : JPBD_BODY_CONSUMED;
    return REAL__jer_set_decimal(st, val, val_size);
}

asn_dec_rval_t
REAL_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td,
                const asn_jer_constraints_t *constraints, void **sptr,
                const void *buf_ptr, size_t size) {
    const char *p = (const char *)buf_ptr;
    size_t ws = jer_whitespace_span(p, size);
    const asn_jer_constraints_t *cts = constraints;

    if(!cts && td) cts = td->encoding_constraints.jer_constraints;
    if(ws < size && p[ws] == '{') {
        asn_dec_rval_t rval = {RC_OK, 0};
        size_t vs, ve;
        int ret = jer_value_span(buf_ptr, size, &vs, &ve);
        if(ret == 0) ASN__DECODE_STARVED;
        if(ret < 0) ASN__DECODE_FAILED;
        if(!*sptr) {
            asn__struct_new(sptr, sizeof(REAL_t));
            if(!*sptr) ASN__DECODE_FAILED;
        }
        if(REAL__jer_object_decode((REAL_t *)*sptr, p + vs, ve - vs)
           != JPBD_BODY_CONSUMED)
            ASN__DECODE_FAILED;
        rval.consumed = ve + jer_whitespace_span(p + ve, size - ve);
        return rval;
    }
    return jer_decode_primitive(
        opt_codec_ctx, td, sptr, sizeof(REAL_t), buf_ptr, size,
        (cts && (cts->flags & ASN_JER_REAL_BASE10_ONLY))
            ? REAL__jer_body_decode10 : REAL__jer_body_decode);
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
