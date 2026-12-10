/*-
 * Copyright (c) 2004-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef _ISOC99_SOURCE
#define	_ISOC99_SOURCE		/* For ilogb() and quiet NAN */
#endif
#ifndef _BSD_SOURCE
#define	_BSD_SOURCE		/* To reintroduce finite(3) */
#endif
#include <asn_internal.h>
#if	defined(__alpha)
#include <sys/resource.h>	/* For INFINITY */
#endif
#include <stdlib.h>	/* for strtod(3) */
#include <math.h>
#include <float.h>
#include <errno.h>
#include <REAL.h>
#include <OCTET_STRING.h>

#undef	INT_MAX
#define	INT_MAX	((int)(((unsigned int)-1) >> 1))

#if	!(defined(NAN) || defined(INFINITY))
static volatile double real_zero CC_NOTUSED = 0.0;
#endif
#ifndef	NAN
#define	NAN	(0.0/0.0)
#endif
#ifndef	INFINITY
#define	INFINITY	(1.0/0.0)
#endif

#if defined(__clang__)
/*
 * isnan() is defined using generic selections and won't compile in
 * strict C89 mode because of too fancy system's standard library.
 * However, prior to C11 the math had a perfectly working isnan()
 * in the math library.
 * Disable generic selection warning so we can test C89 mode with newer libc.
 */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc11-extensions"
/*
 * Do not use the C library's isnan() and isfinite() here: on mingw-w64 they
 * are inline functions in math.h that do unsigned integer arithmetic which
 * wraps by design, and that trips -fsanitize=unsigned-integer-overflow.
 * A NaN is the only value that differs from itself, and d - d is zero
 * exactly for a finite d (it is NaN for an infinity and for a NaN).
 */
static int asn_isnan(double d) {
    return d != d;
}
static int asn_isfinite(double d) {
    return (d - d) == 0.0;
}
#pragma clang diagnostic pop
#else   /* !clang */
#define asn_isnan(v)    isnan(v)
#ifdef isfinite
#define asn_isfinite(d)   isfinite(d)  /* ISO C99 */
#else
#define asn_isfinite(d)   finite(d)    /* Deprecated on Mac OS X 10.9 */
#endif
#endif  /* clang */

/*
 * REAL basic type description.
 */
static const ber_tlv_tag_t asn_DEF_REAL_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (9 << 2))
};
asn_TYPE_operation_t asn_OP_REAL = {
	ASN__PRIMITIVE_TYPE_free,
	REAL_print,
	REAL_compare,
	ber_decode_primitive,
	der_encode_primitive,
	REAL_decode_xer,
	REAL_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	REAL_decode_oer,
	REAL_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	REAL_decode_uper,
	REAL_encode_uper,
	REAL_decode_aper,
	REAL_encode_aper,
#endif	/* ASN_DISABLE_PER_SUPPORT */
	REAL_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	REAL_decode_jer,
	REAL_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};
asn_TYPE_descriptor_t asn_DEF_REAL = {
	"REAL",
	"REAL",
	&asn_OP_REAL,
	asn_DEF_REAL_tags,
	sizeof(asn_DEF_REAL_tags) / sizeof(asn_DEF_REAL_tags[0]),
	asn_DEF_REAL_tags, /* Same as above */
	sizeof(asn_DEF_REAL_tags) / sizeof(asn_DEF_REAL_tags[0]),
	{ 0, 0, asn_generic_no_constraint, 0, 0 },
	0,
	0,	/* No members */
	0	/* No specifics */
};

typedef enum specialRealValue {
	SRV__NOT_A_NUMBER,
	SRV__MINUS_INFINITY,
	SRV__PLUS_INFINITY
} specialRealValue_e;
static struct specialRealValue_s {
	char *string;
	size_t length;
	long dv;
} specialRealValue[] = {
#define	SRV_SET(foo, val)	{ foo, sizeof(foo) - 1, val }
	SRV_SET("<NOT-A-NUMBER/>", 0),
	SRV_SET("<MINUS-INFINITY/>", -1),
	SRV_SET("<PLUS-INFINITY/>", 1),
#undef	SRV_SET
};

/*
 * Find the shortest decimal digit string that reads back (strtod) as exactly
 * the same value (as the same float, if is_float). The digits are those of
 * the correctly rounded "%.{p}e" for the smallest p that round-trips, so they
 * do not depend on how the C library lays out the exponent or the radix: only
 * the digits and the decimal exponent are taken, everything else is built by
 * REAL__format_shortest(). The value must be finite and not zero.
 * Returns the number of digits (1..17), stored in digits[] (no trailing nul
 * is required to be used, one is written; digits must hold 20 bytes).
 */
static int
REAL__shortest_digits(double d, int is_float, char *digits, int *exp10,
                      int *negative) {
	char buf[64];
	int p, max_p = is_float ? 8 : 16;
	int n;

	for(p = 0; p <= max_p; p++) {
		double back;
		snprintf(buf, sizeof(buf), "%.*e", p, d);
		back = strtod(buf, 0);
		if(is_float ? ((float)back == (float)d) : (back == d))
			break;
	}
	if(p > max_p) {
		/* Not reached for finite values; keep the last, longest text. */
		p = max_p;
	}
	{
		const char *s = buf;
		*negative = 0;
		if(*s == '-') {
			*negative = 1;
			s++;
		}
		n = 0;
		for(; *s && *s != 'e' && *s != 'E'; s++) {
			if(*s >= '0' && *s <= '9' && n < 19)
				digits[n++] = *s;	/* The radix is skipped */
		}
		digits[n] = '\0';
		*exp10 = (*s) ? atoi(s + 1) : 0;	/* Accepts "+05", "-324" */
	}
	/* A shorter p would have succeeded if the last digits were zeros. */
	while(n > 1 && digits[n - 1] == '0') digits[--n] = '\0';
	return n;
}

ssize_t
REAL__format_shortest(char *out, size_t outsize, double d, int is_float,
                      int style) {
	char digits[24];
	int exp10, negative, n, i;
	char *o = out;
	int plain;
	int xer = (style != REAL_FMT_JER);
	char expch = xer ? 'E' : 'e';

	if(outsize < 48) return -1;
	n = REAL__shortest_digits(d, is_float, digits, &exp10, &negative);
	if(negative) *o++ = '-';

	/* Plain decimal for 1e-4 <= |d| < 1e16, unless canonical XER. */
	plain = (style != REAL_FMT_XER_CANONICAL) && exp10 >= -4 && exp10 <= 15;
	if(plain) {
		if(exp10 >= 0) {
			for(i = 0; i <= exp10; i++)
				*o++ = (i < n) ? digits[i] : '0';
			*o++ = '.';
			if(n <= exp10 + 1) {
				*o++ = '0';
			} else {
				for(i = exp10 + 1; i < n; i++) *o++ = digits[i];
			}
		} else {
			*o++ = '0';
			*o++ = '.';
			for(i = 0; i < -exp10 - 1; i++) *o++ = '0';
			for(i = 0; i < n; i++) *o++ = digits[i];
		}
	} else {
		*o++ = digits[0];
		if(n > 1) {
			*o++ = '.';
			for(i = 1; i < n; i++) *o++ = digits[i];
		} else if(xer) {
			*o++ = '.';	/* NR3 has a decimal mark: 1.0E100 */
			*o++ = '0';
		}
		*o++ = expch;
		o += snprintf(o, (size_t)(out + outsize - o), "%d", exp10);
	}
	*o = '\0';
	return o - out;
}

ssize_t
REAL__dump(double d, int canonical, asn_app_consume_bytes_f *cb, void *app_key) {
	char buf[64];
	const char *s;
	ssize_t len;

	/*
	 * Check whether it is a special value.
	 */
	/* fpclassify(3) is not portable yet */
	if(asn_isnan(d)) {
		s = specialRealValue[SRV__NOT_A_NUMBER].string;
		len = specialRealValue[SRV__NOT_A_NUMBER].length;
	} else if(!asn_isfinite(d)) {
		if(copysign(1.0, d) < 0.0) {
			s = specialRealValue[SRV__MINUS_INFINITY].string;
			len = specialRealValue[SRV__MINUS_INFINITY].length;
		} else {
			s = specialRealValue[SRV__PLUS_INFINITY].string;
			len = specialRealValue[SRV__PLUS_INFINITY].length;
		}
	} else if(d == 0.0) {
		if(copysign(1.0, d) < 0.0) {
			s = "-0";
			len = 2;
		} else {
			s = "0";
			len = 1;
		}
	} else {
		/*
		 * The shortest text that reads back as the same double, in a
		 * fixed form that does not depend on the C library's printf.
		 */
		len = REAL__format_shortest(
		    buf, sizeof(buf), d, 0,
		    canonical ? REAL_FMT_XER_CANONICAL : REAL_FMT_XER_BASIC);
		if(len < 0) return -1;
		s = buf;
	}
	return (cb(s, len, app_key) < 0) ? -1 : len;
}

int
REAL_print(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
           asn_app_consume_bytes_f *cb, void *app_key) {
    const REAL_t *st = (const REAL_t *)sptr;
	ssize_t ret;
	double d;

	(void)td;	/* Unused argument */
	(void)ilevel;	/* Unused argument */

	if(!st || !st->buf)
		ret = cb("<absent>", 8, app_key);
	else if(asn_REAL2double(st, &d))
		ret = cb("<error>", 7, app_key);
	else
		ret = REAL__dump(d, 0, cb, app_key);

	return (ret < 0) ? -1 : 0;
}

int
REAL_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
             const void *bptr) {
    const REAL_t *a = aptr;
    const REAL_t *b = bptr;

    (void)td;

    if(a && b) {
        double adbl, bdbl;
        int ra, rb;
        ra = asn_REAL2double(a, &adbl);
        rb = asn_REAL2double(b, &bdbl);
        if(ra == 0 && rb == 0) {
            if(asn_isnan(adbl)) {
                if(asn_isnan(bdbl)) {
                    return 0;
                } else {
                    return -1;
                }
            } else if(asn_isnan(bdbl)) {
                return 1;
            }
            /* Value comparison. */
            if(adbl < bdbl) {
                return -1;
            } else if(adbl > bdbl) {
                return 1;
            } else {
                return 0;
            }
        } else if(ra) {
            return -1;
        } else {
            return 1;
        }
    } else if(!a) {
        return -1;
    } else {
        return 1;
    }
}

asn_enc_rval_t
REAL_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
                enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
                void *app_key) {
	const REAL_t *st = (const REAL_t *)sptr;
	asn_enc_rval_t er = {0,0,0};
	double d;

	(void)ilevel;

	if(!st || !st->buf || asn_REAL2double(st, &d))
		ASN__ENCODE_FAILED;

	er.encoded = REAL__dump(d, flags & XER_F_CANONICAL, cb, app_key);
	if(er.encoded < 0) ASN__ENCODE_FAILED;

	ASN__ENCODED_OK(er);
}


/*
 * A decimal text whose digits before any exponent are not all zero.
 * strtod() reading such a text as zero has lost the whole value.
 */
static int
REAL__text_has_nonzero_digit(const char *s) {
    for(; *s && *s != 'e' && *s != 'E'; s++)
        if(*s >= '1' && *s <= '9') return 1;
    return 0;
}

static int
REAL__is_digit(char c) {
    return c >= '0' && c <= '9';
}

/*
 * X.680 21.6 XMLNumericRealValue is realnumber | "-" realnumber, and 12.9
 * defines a realnumber: an integer part of one or more digits, optionally a
 * decimal point, optionally followed by a fractional part of one or more
 * digits, optionally followed by e or E and an optionally-signed exponent of
 * one or more digits. The leading digit is not zero unless it is the only
 * digit or is followed by a decimal point and a fractional part with at least
 * one non-zero digit. No other text is a realnumber: no "+", no hexadecimal
 * form, no inf or nan words, no trailing characters.
 * Returns 1 if [s, end) is exactly an XMLNumericRealValue.
 */
static int
REAL__is_xml_numeric_real(const char *s, const char *end) {
    const char *int_start, *p, *f;
    const char *frac_start = 0, *frac_end = 0;
    int has_point = 0, has_exp = 0;

    if(s < end && *s == '-') s++;
    int_start = p = s;
    while(p < end && REAL__is_digit(*p)) p++;
    if(p == int_start) return 0;
    if(p < end && *p == '.') {
        has_point = 1;
        p++;
        frac_start = p;
        while(p < end && REAL__is_digit(*p)) p++;
        frac_end = p;
    }
    if(p < end && (*p == 'e' || *p == 'E')) {
        const char *x;
        has_exp = 1;
        p++;
        if(p < end && (*p == '+' || *p == '-')) p++;
        x = p;
        while(p < end && REAL__is_digit(*p)) p++;
        if(p == x) return 0;
    }
    if(p != end) return 0;

    if(*int_start == '0') {
        int nonzero_frac = 0;
        if(int_start[1] != '\0' && REAL__is_digit(int_start[1]))
            return 0;	/* 00, 007.5: a leading zero and more digits */
        if(has_point)
            for(f = frac_start; f < frac_end; f++)
                if(*f != '0') nonzero_frac = 1;
        if(!nonzero_frac) {
            /* Then zero must be the only digit: "0" or "0." */
            if(frac_end != frac_start || has_exp) return 0;
        }
    }
    return 1;
}

/*
 * Decode the chunk of XML text encoding REAL.
 */
static enum xer_pbd_rval
REAL__xer_body_decode(const asn_TYPE_descriptor_t *td, void *sptr,
                      const void *chunk_buf, size_t chunk_size) {
    REAL_t *st = (REAL_t *)sptr;
	double value;
	const char *xerdata = (const char *)chunk_buf;
	char *endptr = 0;
	char *b;

	(void)td;

	if(!chunk_size) return XPBD_BROKEN_ENCODING;

	/*
	 * Decode an XMLSpecialRealValue: <MINUS-INFINITY>, etc.
	 */
	if(xerdata[0] == 0x3c /* '<' */) {
		size_t i;
		for(i = 0; i < sizeof(specialRealValue)
				/ sizeof(specialRealValue[0]); i++) {
			struct specialRealValue_s *srv = &specialRealValue[i];
			double dv;

			if(srv->length != chunk_size
			|| memcmp(srv->string, chunk_buf, chunk_size))
				continue;

			/*
			 * It could've been done using
			 * (double)srv->dv / real_zero,
			 * but it summons fp exception on some platforms.
			 */
			switch(srv->dv) {
			case -1: dv = - INFINITY; break;
			case 0: dv = NAN;	break;
			case 1: dv = INFINITY;	break;
			default: return XPBD_SYSTEM_FAILURE;
			}

			if(asn_double2REAL(st, dv))
				return XPBD_SYSTEM_FAILURE;

			return XPBD_BODY_CONSUMED;
		}
		ASN_DEBUG("Unknown XMLSpecialRealValue");
		return XPBD_BROKEN_ENCODING;
	}

	/*
	 * Copy chunk into the nul-terminated string, and run strtod.
	 * White-space around the value is skipped (X.693 8.1.4); the rest
	 * must be exactly an XMLNumericRealValue (see REAL__is_xml_numeric_real).
	 * TextReal (INF, -INF, NaN) is only for EXTENDED-XER (X.693 8.3.8,
	 * 34.3 e), which is not implemented; BASIC-XER uses EmptyElementReal.
	 */
	b = (char *)MALLOC(chunk_size + 1);
	if(!b) return XPBD_SYSTEM_FAILURE;
	memcpy(b, chunk_buf, chunk_size);
	b[chunk_size] = 0;	/* nul-terminate */

	{
		const char *vs = b, *ve = b + chunk_size;
#define	REAL__XER_WS(c)	((c) == 0x20 || (c) == 0x09 || (c) == 0x0a || (c) == 0x0d)
		while(vs < ve && REAL__XER_WS(*vs)) vs++;
		while(ve > vs && REAL__XER_WS(ve[-1])) ve--;
#undef	REAL__XER_WS
		if(vs == ve) {
			FREEMEM(b);
			return XPBD_BROKEN_ENCODING;
		}
		if(!REAL__is_xml_numeric_real(vs, ve)) {
			FREEMEM(b);
			return XPBD_BROKEN_ENCODING;
		}
		memmove(b, vs, (size_t)(ve - vs));
		b[ve - vs] = 0;
	}

	value = strtod(b, &endptr);
	/*
	 * X.680 21: PLUS-INFINITY, MINUS-INFINITY and minus zero are values
	 * distinct from every number. A number that does not fit a double
	 * (1E400, or a nonzero one that underflows to zero) is not stored as
	 * one of them: it is refused.
	 */
	if(endptr != b
	   && (!asn_isfinite(value)
	       || (value == 0.0 && REAL__text_has_nonzero_digit(b)))) {
		FREEMEM(b);
		return XPBD_BROKEN_ENCODING;
	}
	FREEMEM(b);
	if(endptr == b) return XPBD_BROKEN_ENCODING;

	if(asn_double2REAL(st, value))
		return XPBD_SYSTEM_FAILURE;

	return XPBD_BODY_CONSUMED;
}

asn_dec_rval_t
REAL_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td, void **sptr,
                const char *opt_mname, const void *buf_ptr, size_t size) {
    return xer_decode_primitive(opt_codec_ctx, td,
		sptr, sizeof(REAL_t), opt_mname,
		buf_ptr, size, REAL__xer_body_decode);
}

/*
 * Value sets of REAL types constrained by WITH COMPONENTS, see REAL.h.
 */

/*
 * The finite non-zero number whose representations are M0 x B^E0 x 10^-j
 * (j >= 0) with M0 not divisible by B: M0 x B^j x B^(E0-j). Look for one that
 * has the mantissa and the exponent in range. Growing the mantissa lowers the
 * exponent, so the walk ends when either leaves its range.
 */
static int
REAL__wcomps_rep_ok(int negative, asn_int_t m, asn_int_t e, int base,
                    const asn_REAL_wcomps_box_t *b) {
    for(;;) {
        asn_int_t sm = negative ? -m : m;
        int e_low = (b->bounded & ASN_REAL_WC_EXP_MIN) && e < b->exp_min;
        int e_high = (b->bounded & ASN_REAL_WC_EXP_MAX) && e > b->exp_max;
        int m_low = (b->bounded & ASN_REAL_WC_MANT_MIN) && sm < b->mant_min;
        int m_high = (b->bounded & ASN_REAL_WC_MANT_MAX) && sm > b->mant_max;

        if(!e_low && !e_high && !m_low && !m_high) return 1;
        if(e_low) return 0;	/* Only lower exponents follow */
        if(negative ? m_low : m_high) return 0;	/* Only larger mantissas follow */
        if(m > ASN_INT_MAX / base) {
            /*
             * No 64-bit mantissa follows. Larger mantissas are out of range
             * unless that side is unbounded; exponents e-1, e-2, ... remain.
             */
            asn_int_t hi = e - 1;
            if(negative ? (b->bounded & ASN_REAL_WC_MANT_MIN)
                        : (b->bounded & ASN_REAL_WC_MANT_MAX))
                return 0;
            if((b->bounded & ASN_REAL_WC_EXP_MAX) && hi > b->exp_max)
                hi = b->exp_max;
            return !(b->bounded & ASN_REAL_WC_EXP_MIN) || hi >= b->exp_min;
        }
        m *= base;
        e -= 1;
    }
}

int
asn_REAL_wcomps_double(double d, int is_float, const asn_REAL_wcomps_t *set) {
    int negative;
    double a;
    asn_int_t m2 = 0, e2 = 0;	/* Base 2: M x 2^E, M odd */
    asn_int_t m10 = 0, e10 = 0;	/* Base 10: M x 10^E, M not divisible by 10 */
    int have2 = 0, have10 = 0;
    int i;

    if(d != d) return (set->special & ASN_REAL_WC_NAN) ? 1 : 0;
    if((d - d) != 0.0)	/* An infinity */
        return (set->special
                & (d > 0 ? ASN_REAL_WC_PINF : ASN_REAL_WC_MINF)) ? 1 : 0;
    if(d == 0.0) {
        return (set->special
                & (1.0 / d < 0 ? ASN_REAL_WC_NEGZERO : ASN_REAL_WC_ZERO))
                   ? 1 : 0;
    }

    negative = d < 0;
    a = negative ? -d : d;

    for(i = 0; i < set->n_boxes; i++) {
        const asn_REAL_wcomps_box_t *b = &set->boxes[i];

        if((b->bases & ASN_REAL_WC_BASE2) && !have2) {
            int ex;
            double f = frexp(a, &ex);	/* a = f x 2^ex, 0.5 <= f < 1 */
            m2 = (asn_int_t)ldexp(f, 53);	/* Exact: at most 53 bits */
            e2 = (asn_int_t)ex - 53;
            while(m2 % 2 == 0) {
                m2 /= 2;
                e2 += 1;
            }
            have2 = 1;
        }
        if((b->bases & ASN_REAL_WC_BASE10) && !have10) {
            char digits[24];
            int exp10, neg, n, k;
            n = REAL__shortest_digits(a, is_float, digits, &exp10, &neg);
            m10 = 0;
            for(k = 0; k < n && k < 18; k++)
                m10 = m10 * 10 + (digits[k] - '0');
            e10 = (asn_int_t)exp10 - (n - 1);
            have10 = 1;
        }
        if((b->bases & ASN_REAL_WC_BASE2)
           && REAL__wcomps_rep_ok(negative, m2, e2, 2, b))
            return 1;
        if((b->bases & ASN_REAL_WC_BASE10)
           && REAL__wcomps_rep_ok(negative, m10, e10, 10, b))
            return 1;
    }
    return 0;
}

/*
 * X.680 51.4.2 NOTE: for the purpose of subtyping MINUS-INFINITY is less than
 * all real values, minus zero is less than plus zero, PLUS-INFINITY exceeds
 * all real values except NOT-A-NUMBER, which exceeds all. The constant is
 * MINUS-INFINITY (kind 0), the number c (1), PLUS-INFINITY (2) or
 * NOT-A-NUMBER (3). Returns <0, 0, >0 as d is less than, equal to or greater
 * than it.
 */
int
asn_REAL_cmp_double(double d, int kind, double c) {
    int rank;

    if(d != d) rank = 3;
    else if((d - d) != 0.0) rank = d > 0 ? 2 : 0;
    else rank = 1;
    if(rank != kind) return rank < kind ? -1 : 1;
    if(kind != 1) return 0;
    if(d < c) return -1;
    if(d > c) return 1;
    if(d == 0.0) {
        int dneg = 1.0 / d < 0, cneg = 1.0 / c < 0;
        if(dneg != cneg) return dneg ? -1 : 1;
    }
    return 0;
}

int
asn_REAL_wcomps_REAL(const REAL_t *st, const asn_REAL_wcomps_t *set) {
    double d;
    if(asn_REAL2double(st, &d)) return 0;
    return asn_REAL_wcomps_double(d, 0, set);
}

int
asn_REAL2double(const REAL_t *st, double *dbl_value) {
	unsigned int octv;

	if(!st || !st->buf) {
		errno = EINVAL;
		return -1;
	}

	if(st->size == 0) {
		*dbl_value = 0;
		return 0;
	}

	octv = st->buf[0];	/* unsigned byte */

	switch(octv & 0xC0) {
	case 0x40:	/* X.690: 8.5.6 a) => 8.5.9 */
		/* "SpecialRealValue" */

		/* Be liberal in what you accept...
		 * http://en.wikipedia.org/wiki/Robustness_principle
		if(st->size != 1) ...
		*/

		switch(st->buf[0]) {
		case 0x40:	/* 01000000: PLUS-INFINITY */
			*dbl_value = INFINITY;
			return 0;
		case 0x41:	/* 01000001: MINUS-INFINITY */
			*dbl_value = - INFINITY;
			return 0;
		case 0x42:	/* 01000010: NOT-A-NUMBER */
			*dbl_value = NAN;
			return 0;
		case 0x43:	/* 01000011: minus zero */
			*dbl_value = -0.0;
			return 0;
		}

		errno = EINVAL;
		return -1;
	case 0x00: {	/* X.690: 8.5.7 */
		/*
		 * Decimal. NR{1,2,3} format from ISO 6093.
		 * NR1: [ ]*[+-]?[0-9]+
		 * NR2: [ ]*[+-]?([0-9]+\.[0-9]*|[0-9]*\.[0-9]+)
		 * NR3: [ ]*[+-]?([0-9]+\.[0-9]*|[0-9]*\.[0-9]+)[Ee][+-]?[0-9]+
		 */
		double d;
		char *source = 0;
		char *endptr;
		int used_malloc = 0;

		if(octv == 0 || (octv & 0x3C)) {
			/* Remaining values of bits 6 to 1 are Reserved. */
			errno = EINVAL;
			return -1;
		}

		/* 1. By contract, an input buffer should be '\0'-terminated.
		 * OCTET STRING decoder ensures that, as is asn_double2REAL().
		 * 2. ISO 6093 specifies COMMA as a possible decimal separator.
		 * However, strtod() can't always deal with COMMA.
		 * So her we fix both by reallocating, copying and fixing.
		 */
		if(st->buf[st->size] != '\0' || memchr(st->buf, ',', st->size)) {
			const uint8_t *p, *end;
			char *b;

            b = source = (char *)MALLOC(st->size + 1);
            if(!source) return -1;
            used_malloc = 1;

			/* Copy without the first byte and with 0-termination */
			for(p = st->buf + 1, end = st->buf + st->size;
					p < end; b++, p++)
				*b = (*p == ',') ? '.' : *p;
			*b = '\0';
		} else {
			source = (char *)&st->buf[1];
		}

		endptr = source;
		d = strtod(source, &endptr);
		if(*endptr != '\0') {
			/* Format is not consistent with ISO 6093 */
			if(used_malloc) FREEMEM(source);
			errno = EINVAL;
			return -1;
		}
		if(d == 0.0 && REAL__text_has_nonzero_digit(source)) {
			/* A nonzero value that underflows to zero */
			if(used_malloc) FREEMEM(source);
			errno = ERANGE;
			return -1;
		}
		if(used_malloc) FREEMEM(source);
		if(asn_isfinite(d)) {
			*dbl_value = d;
			return 0;
		} else {
			errno = ERANGE;
			return -1;
		}
	  }
	}

	/*
	 * Binary representation.
	 */
    {
	double m;
	int64_t expval;		/* exponent value */
	unsigned int elen;	/* exponent value length, in octets */
	int scaleF;
	int baseF;
	uint8_t *ptr;
	uint8_t *end;
	int sign;

	switch((octv & 0x30) >> 4) {
	case 0x00: baseF = 1; break;	/* base 2 */
	case 0x01: baseF = 3; break;	/* base 8 */
	case 0x02: baseF = 4; break;	/* base 16 */
	default:
		/* Reserved field, can't parse now. */
		errno = EINVAL;
		return -1;
	}

	sign = (octv & 0x40);	/* bit 7 */
	scaleF = (octv & 0x0C) >> 2;	/* bits 4 to 3 */

	/*
	 * X.690 8.5.7.4: bits 2 to 1 give the format of the exponent.
	 * a) 00: one octet, b) 01: two octets, c) 10: three octets, all a
	 * two's complement binary number. d) 11: the second contents octet is
	 * the number X of octets of the exponent, and the third up to the
	 * (X plus 3)th contents octets are the exponent, a two's complement
	 * binary number; X shall be at least one and the first nine bits of
	 * the transmitted exponent shall not be all zeros or all ones.
	 */
	elen = (octv & 0x03) + 1;	/* Exponent octets, cases a) to c) */
	if(elen == 4) {	/* bits 2 to 1 = 11; 8.5.7.4, case d) */
		if(st->size < 2) {
			errno = EINVAL;
			return -1;
		}
		elen = st->buf[1];	/* X, unsigned binary number */
		if(elen == 0 || st->size < 2 + (size_t)elen) {
			errno = EINVAL;	/* X is zero or beyond the contents */
			return -1;
		}
		ptr = &st->buf[2];
		if(elen >= 2
		&& ((ptr[0] == 0x00 && !(ptr[1] & 0x80))
		 || (ptr[0] == 0xff && (ptr[1] & 0x80)))) {
			/* The first nine bits are all zeros or all ones */
			errno = EINVAL;
			return -1;
		}
		if(elen > 4) {
			/*
			 * With the nine bits rule the value needs over 32 bits,
			 * so it overflows or underflows any double.
			 */
			errno = ERANGE;
			return -1;
		}
	} else {
		if(st->size < 1 + (size_t)elen) {
			errno = EINVAL;
			return -1;
		}
		ptr = &st->buf[1];
	}

	/* Fetch the multibyte exponent, 1 to 4 octets, sign extended */
	expval = (int64_t)(*(const int8_t *)ptr);
	end = ptr + elen;
	for(ptr++; ptr < end; ptr++)
		expval = (expval * 256) + *ptr;

	/*
	 * Okay, the exponent is here. Now, what about mantissa?
	 * X.690 8.5.7.5: N is an unsigned binary number of any length, so its
	 * leading octets may be zero and it may have more bits than a double
	 * holds. The value is (S * N * 2^F) * B^E (8.5.7), so N is reduced to
	 * its leading 64 bits and a flag for the bits below them, then rounded
	 * once, to nearest even, to what the double can hold, and then scaled
	 * by a power of two, which is exact. Accumulating N in a double would
	 * overflow for N over about 1024 bits even if E brings the value back
	 * into range, and would round twice below that.
	 */
	end = st->buf + st->size;
	while(ptr < end && *ptr == 0)
		ptr++;		/* Leading zero octets of N */
	if(ptr == end) {
		m = 0.0;	/* N is zero */
	} else {
		uint64_t n64 = 0;
		int sticky = 0;		/* Nonzero bits below n64 */
		int64_t totexp;		/* Binary exponent of n64 */
		int nbits;		/* Significant bits in n64 */
		int drop;		/* Low bits of n64 to round away */
		int i;

		for(i = 0; i < 8 && ptr < end; i++, ptr++)
			n64 = (n64 << 8) | *ptr;
		totexp = expval * baseF + scaleF;
		if(ptr < end) {
			totexp += (int64_t)(end - ptr) * 8;
			for(; ptr < end; ptr++)
				if(*ptr) sticky = 1;
		}
		for(nbits = 0; nbits < 64 && (n64 >> nbits) != 0; nbits++)
			;
		/*
		 * Keep at most 53 bits, and no bit below 2^-1074, the least
		 * subnormal double, so that one rounding is the only one.
		 */
		drop = nbits > 53 ? nbits - 53 : 0;
		if(totexp < -1074 - 64) {
			drop = 65;	/* Below half of the least subnormal */
		} else if(totexp < -1074 && -1074 - totexp > drop) {
			drop = (int)(-1074 - totexp);
		}
		if(totexp > 3000) totexp = 3000;	/* Overflows anyway */
		if(totexp < -1074 - 64) totexp = -1074 - 64;	/* Underflows */
		if(drop > 0) {
			uint64_t q = 0;
			int up = 0;
			if(drop < 64) {
				uint64_t half = (uint64_t)1 << (drop - 1);
				uint64_t rem = n64 & ((half << 1) - 1);
				q = n64 >> drop;
				up = rem > half
				  || (rem == half && (sticky || (q & 1)));
			} else if(drop == 64) {
				up = (n64 >> 63) && ((n64 << 1) || sticky);
			}
			if(up) q++;
			m = ldexp((double)q, (int)(totexp + drop));
		} else {
			m = ldexp((double)n64, (int)totexp);
		}
		/*
		 * X.680 21: zero is a value distinct from every nonzero
		 * number. A nonzero mantissa scaled to zero has lost its
		 * value: refuse it, as an overflow to infinity is refused.
		 */
		if(m == 0.0) {
			errno = ERANGE;
			return -1;
		}
	}
	if(asn_isfinite(m)) {
		*dbl_value = sign ? -m : m;
	} else {
		errno = ERANGE;
		return -1;
	}

    } /* if(binary_format) */

	return 0;
}

/*
 * Assume IEEE 754 floating point: standard 64 bit double.
 * [1 bit sign]  [11 bits exponent]  [52 bits mantissa]
 */
int
asn_double2REAL(REAL_t *st, double dbl_value) {
    double test = -0.0;
    int float_big_endian = *(const char *)&test != 0;
	uint8_t buf[16];	/* More than enough for 8-byte dbl_value */
	uint8_t dscr[sizeof(dbl_value)];	/* double value scratch pad */
	/* Assertion guards: won't even compile, if unexpected double size */
	char assertion_buffer1[9 - sizeof(dbl_value)] CC_NOTUSED;
	char assertion_buffer2[sizeof(dbl_value) - 7] CC_NOTUSED;
	uint8_t *ptr = buf;
	unsigned int bmsign;	/* binary mask with sign */
	unsigned int buflen;
	unsigned int mlen;	/* Mantissa octets in dscr */
	int expval;

	if(!st) {
		errno = EINVAL;
		return -1;
	}

	/*
	 * ilogb(+-0) returns -INT_MAX or INT_MIN (platform-dependent)
	 * ilogb(+-inf) returns INT_MAX, logb(+-inf) returns +inf
	 * ilogb(NaN) returns INT_MIN or INT_MAX (platform-dependent)
	 */
	expval = ilogb(dbl_value);
	if(expval <= -INT_MAX	/* Also catches +-0 and maybe isnan() */
	|| expval == INT_MAX	/* catches isfin() and maybe isnan() */
	) {
		if(!st->buf || st->size < 2) {
			ptr = (uint8_t *)MALLOC(2);
			if(!ptr) return -1;
			if(st->buf) FREEMEM(st->buf);
			st->buf = ptr;
		}
		/* fpclassify(3) is not portable yet */
		if(asn_isnan(dbl_value)) {
			st->buf[0] = 0x42;	/* NaN */
			st->buf[1] = 0;
			st->size = 1;
		} else if(!asn_isfinite(dbl_value)) {
			if(copysign(1.0, dbl_value) < 0.0) {
				st->buf[0] = 0x41;	/* MINUS-INFINITY */
			} else {
				st->buf[0] = 0x40;	/* PLUS-INFINITY */
			}
			st->buf[1] = 0;
			st->size = 1;
		} else {
			if(copysign(1.0, dbl_value) >= 0.0) {
				/* no content octets: positive zero */
				st->buf[0] = 0;	/* JIC */
				st->size = 0;
			} else {
				/* Negative zero. #8.5.3, 8.5.9 */
				st->buf[0] = 0x43;
				st->buf[1] = 0;
				st->size = 1;
			}
		}
		return 0;
	}

	/*
	 * Assemble the IEEE 754 binary64 bit pattern portably (byte order
	 * is probed above), then derive the exact value m * 2^expval.
	 */
	{
		uint8_t raw[sizeof(dbl_value)];
		uint64_t bits = 0;
		uint64_t m;
		unsigned int biased;
		unsigned int i;

		memcpy(raw, &dbl_value, sizeof(raw));
		for(i = 0; i < 8; i++) {
			unsigned int b = float_big_endian ? raw[i] : raw[7 - i];
			bits = (bits << 8) | (uint64_t)b;
		}
		bmsign = 0x80 | (unsigned int)((bits >> 57) & 0x40);
		biased = (unsigned int)((bits >> 52) & 0x7ff);
		m = bits & (((uint64_t)1 << 52) - 1);
		if(biased == 0) {
			/* Subnormal: no implicit bit, exponent is fixed. */
			expval = -1074;
		} else {
			m |= (uint64_t)1 << 52;
			expval = (int)biased - 1075;
		}
		/* m is non-zero here (zero was handled above). */
		/* Force the mantissa odd: X.690 11.3.1 */
		while(!(m & 1)) {
			m >>= 1;
			expval++;
		}
		/* Minimal big-endian unsigned mantissa octets. */
		buflen = 0;
		while(m) {
			dscr[buflen++] = (uint8_t)(m & 0xff);
			m >>= 8;
		}
		for(i = 0; i < buflen / 2; i++) {
			uint8_t t = dscr[i];
			dscr[i] = dscr[buflen - 1 - i];
			dscr[buflen - 1 - i] = t;
		}
		mlen = buflen;
	}

	if(expval < 0) {
		if((expval >> 7) == -1) {
			*ptr++ = bmsign | 0x00;
			*ptr++ = expval;
		} else if((expval >> 15) == -1) {
			*ptr++ = bmsign | 0x01;
			*ptr++ = expval >> 8;
			*ptr++ = expval;
		} else {
			*ptr++ = bmsign | 0x02;
			*ptr++ = expval >> 16;
			*ptr++ = expval >> 8;
			*ptr++ = expval;
		}
	} else if(expval <= 0x7f) {
		*ptr++ = bmsign | 0x00;
		*ptr++ = expval;
	} else if(expval <= 0x7fff) {
		*ptr++ = bmsign | 0x01;
		*ptr++ = expval >> 8;
		*ptr++ = expval;
	} else {
		assert(expval <= 0x7fffff);
		*ptr++ = bmsign | 0x02;
		*ptr++ = expval >> 16;
		*ptr++ = expval >> 8;
		*ptr++ = expval;
	}

	buflen = mlen;
	memcpy(ptr, dscr, buflen);
	ptr += buflen;
	buflen = ptr - buf;

	ptr = (uint8_t *)MALLOC(buflen + 1);
	if(!ptr) return -1;

	memcpy(ptr, buf, buflen);
	ptr[buflen] = 0;	/* JIC */

	if(st->buf) FREEMEM(st->buf);
	st->buf = ptr;
	st->size = buflen;

	return 0;
}

int CC_ATTR_NO_SANITIZE("float-cast-overflow")
asn_double2float(double d, float *outcome) {
    float f = d;

    *outcome = f;

    if(asn_isfinite(d) == asn_isfinite(f)) {
        return 0;
    } else {
        return -1;
    }
}

#ifndef ASN_DISABLE_OER_SUPPORT

/*
 * Encode as Canonical OER
 */
asn_enc_rval_t
REAL_encode_oer(const asn_TYPE_descriptor_t *td,
                const asn_oer_constraints_t *constraints, const void *sptr,
                asn_app_consume_bytes_f *cb, void *app_key) {
    const REAL_t *st = sptr;
    asn_enc_rval_t er = {0,0,0};
    ssize_t len_len;

    if(!st || !st->buf || !td)
        ASN__ENCODE_FAILED;

    if(!constraints) constraints = td->encoding_constraints.oer_constraints;
    if(constraints && constraints->value.width != 0) {
        /* If we're constrained to a narrow float/double representation, we
         * shouldn't have ended up using REAL. Expecting NativeReal. */
        ASN__ENCODE_FAILED;
    }

    /* Encode a fake REAL */
    len_len = oer_serialize_length(st->size, cb, app_key);
    if(len_len < 0 || cb(st->buf, st->size, app_key) < 0) {
        ASN__ENCODE_FAILED;
    } else {
        er.encoded = len_len + st->size;
        ASN__ENCODED_OK(er);
    }
}

asn_dec_rval_t
REAL_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td,
                const asn_oer_constraints_t *constraints, void **sptr,
                const void *ptr, size_t size) {
    asn_dec_rval_t ok = {RC_OK, 0};
    REAL_t *st;
    uint8_t *buf;
    ssize_t len_len;
    size_t real_body_len;

    (void)opt_codec_ctx;

    if(!constraints) constraints = td->encoding_constraints.oer_constraints;
    if(constraints && constraints->value.width != 0) {
        /* If we're constrained to a narrow float/double representation, we
         * shouldn't have ended up using REAL. Expecting NativeReal. */
        ASN__DECODE_FAILED;
    }

    len_len = oer_fetch_length(ptr, size, &real_body_len);
    if(len_len < 0) ASN__DECODE_FAILED;
    if(len_len == 0) ASN__DECODE_STARVED;

    ptr = (const char *)ptr + len_len;
    size -= len_len;

    if(real_body_len > size) ASN__DECODE_STARVED;

    buf = CALLOC(1, real_body_len + 1);
    if(!buf) ASN__DECODE_FAILED;

    if(!(st = *sptr)) {
        st = (*sptr = CALLOC(1, sizeof(REAL_t)));
        if(!st) {
            FREEMEM(buf);
            ASN__DECODE_FAILED;
        }
    } else {
        FREEMEM(st->buf);
    }

    memcpy(buf, ptr, real_body_len);
    buf[real_body_len] = '\0';

    st->buf = buf;
    st->size = real_body_len;

    ok.consumed = len_len + real_body_len;
    return ok;
}

#endif  /* ASN_DISABLE_OER_SUPPORT */

#ifndef ASN_DISABLE_PER_SUPPORT

asn_dec_rval_t
REAL_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                 const asn_TYPE_descriptor_t *td,
                 const asn_per_constraints_t *constraints, void **sptr,
                 asn_per_data_t *pd) {
    (void)constraints;	/* No PER visible constraints */
	return OCTET_STRING_decode_uper(opt_codec_ctx, td, 0, sptr, pd);
}

asn_enc_rval_t
REAL_encode_uper(const asn_TYPE_descriptor_t *td,
                 const asn_per_constraints_t *constraints, const void *sptr,
                 asn_per_outp_t *po) {
    (void)constraints;	/* No PER visible constraints */
	return OCTET_STRING_encode_uper(td, 0, sptr, po);
}

asn_dec_rval_t
REAL_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                 const asn_TYPE_descriptor_t *td,
                 const asn_per_constraints_t *constraints,
                 void **sptr, asn_per_data_t *pd) {
	(void)constraints;	/* No PER visible constraints */
	return OCTET_STRING_decode_aper(opt_codec_ctx, td, 0, sptr, pd);
}

asn_enc_rval_t
REAL_encode_aper(const asn_TYPE_descriptor_t *td,
                 const asn_per_constraints_t *constraints,
                 const void *sptr, asn_per_outp_t *po) {
	(void)constraints;	/* No PER visible constraints */
	return OCTET_STRING_encode_aper(td, 0, sptr, po);
}

#endif  /* ASN_DISABLE_PER_SUPPORT */

asn_random_fill_result_t
REAL_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                       const asn_encoding_constraints_t *constraints,
                       size_t max_length) {
    asn_random_fill_result_t result_ok = {ARFILL_OK, 1};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    static const double values[] = {
        0, -0.0, -1, 1, -M_E, M_E, -3.14, 3.14, -M_PI, M_PI, -255, 255,
        /* 2^51 */
        -2251799813685248.0, 2251799813685248.0,
        /* 2^52 */
        -4503599627370496.0, 4503599627370496.0,
        /* 2^100 */
        -1267650600228229401496703205376.0, 1267650600228229401496703205376.0,
        -FLT_MIN, FLT_MIN,
        -FLT_MAX, FLT_MAX,
        -DBL_MIN, DBL_MIN,
        -DBL_MAX, DBL_MAX,
#ifdef  FLT_TRUE_MIN
        -FLT_TRUE_MIN, FLT_TRUE_MIN,
#endif
#ifdef  DBL_TRUE_MIN
        -DBL_TRUE_MIN, DBL_TRUE_MIN,
#endif
        INFINITY, -INFINITY, NAN};
    REAL_t *st;
    double d;

    (void)constraints;

    if(max_length == 0) return result_skipped;

    d = values[asn_random_between(0, sizeof(values) / sizeof(values[0]) - 1)];

    if(*sptr) {
        st = *sptr;
    } else {
        st = (REAL_t*)(*sptr = CALLOC(1, sizeof(REAL_t)));
        if(!st) {
            return result_failed;
        }
    }

    if(asn_double2REAL(st, d)) {
        if(st == *sptr) {
            ASN_STRUCT_RESET(*td, st);
        } else {
            ASN_STRUCT_FREE(*td, st);
        }
        return result_failed;
    }

    result_ok.length = st->size;
    return result_ok;
}

