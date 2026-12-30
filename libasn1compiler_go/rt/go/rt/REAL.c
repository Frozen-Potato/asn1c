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
#define	NAN	(HUGE_VAL - HUGE_VAL)
#endif
#ifndef	INFINITY
#define	INFINITY	HUGE_VAL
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

static int REAL__is_decimal_value(const REAL_t *st);
static int REAL__text_has_nonzero_digit(const char *s);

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
	REAL_encode_der,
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
	{ 0, 0, asn_generic_no_constraint, 0, 0, 0 },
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
		ASN__NUL_TERMINATE(digits, n);
		*exp10 = (*s) ? atoi(s + 1) : 0;	/* Accepts "+05", "-324" */
	}
	/* A shorter p would have succeeded if the last digits were zeros. */
	while(n > 1 && digits[n - 1] == '0') digits[--n] = '\0';
	return n;
}

/*
 * Format the digits of a finite non-zero number: the decimal digits digits[0..n)
 * (the first one is not zero), the decimal exponent exp10 of the first digit
 * (the value is 0.d1d2... x 10^(exp10+1)), and the sign. out must have room
 * for n + 32 bytes at least. The result is nul-terminated; returns the length
 * or -1.
 */
static ssize_t
REAL__format_digits(char *out, size_t outsize, const char *digits, size_t n,
                    asn_int_t exp10, int negative, int style) {
	asn_int_t i;
	size_t u;
	char *o = out;
	int plain;
	int xer = (style != REAL_FMT_JER);
	char expch = xer ? 'E' : 'e';

	if(outsize < n + 32) return -1;
	if(negative) *o++ = '-';

	/* Plain decimal for 1e-4 <= |d| < 1e16, unless canonical XER. */
	plain = (style != REAL_FMT_XER_CANONICAL) && exp10 >= -4 && exp10 <= 15;
	if(plain) {
		if(exp10 >= 0) {
			for(i = 0; i <= exp10; i++)
				*o++ = ((size_t)i < n) ? digits[i] : '0';
			*o++ = '.';
			if(n <= (size_t)exp10 + 1) {
				*o++ = '0';
			} else {
				for(u = (size_t)exp10 + 1; u < n; u++) *o++ = digits[u];
			}
		} else {
			*o++ = '0';
			*o++ = '.';
			for(i = 0; i < -exp10 - 1; i++) *o++ = '0';
			for(u = 0; u < n; u++) *o++ = digits[u];
		}
	} else {
		*o++ = digits[0];
		if(n > 1) {
			*o++ = '.';
			for(u = 1; u < n; u++) *o++ = digits[u];
		} else if(xer) {
			*o++ = '.';	/* NR3 has a decimal mark: 1.0E100 */
			*o++ = '0';
		}
		*o++ = expch;
		o += snprintf(o, (size_t)(out + outsize - o), "%" ASN_PRId_INT, exp10);
	}
	*o = '\0';
	return o - out;
}

ssize_t
REAL__format_shortest(char *out, size_t outsize, double d, int is_float,
                      int style) {
	char digits[24];
	int exp10, negative, n;

	if(outsize < 48) return -1;
	n = REAL__shortest_digits(d, is_float, digits, &exp10, &negative);
	return REAL__format_digits(out, outsize, digits, n, exp10, negative,
	                           style);
}

/*
 * Signed decimal numbers kept as text: "[-]digits", no leading zero, "0" for
 * zero. The decimal exponent of a base 10 value has no limit (X.680 12.9),
 * so it is not held in an integer. A buffer for such a number must have room
 * for the text of the value and one more digit.
 */
static int
REAL__ex_is_zero(const char *ex) {
	return strcmp(ex, "0") == 0;
}

static void
REAL__ex_set_zero(char *ex) {
	*ex++ = '0';
	*ex = '\0';
}

static void
REAL__ex_norm(char *ex) {
	char *m = ex + (*ex == '-');
	size_t z = 0, l = strlen(m);

	while(z + 1 < l && m[z] == '0') z++;
	if(z) memmove(m, m + z, l - z + 1);
	if(REAL__ex_is_zero(m)) REAL__ex_set_zero(ex);
}

/* Adds a small number (|delta| < 2^31) to the decimal number ex in place. */
static void
REAL__ex_add(char *ex, int64_t delta) {
	char dm[24];
	char *m;
	size_t ml, dl, i;
	int en = *ex == '-', dn = delta < 0, same, carry, borrow, cmp;
	uint64_t dv = (uint64_t)(dn ? -delta : delta);

	if(delta == 0) return;
	snprintf(dm, sizeof(dm), "%lu", (unsigned long)dv);
	dl = strlen(dm);
	if(REAL__ex_is_zero(ex)) {
		snprintf(ex, dl + 2, "%s%s", dn ? "-" : "", dm);
		return;
	}
	m = ex + en;
	ml = strlen(m);
	same = (en == dn);
	if(same) {
		carry = 0;
		if(dl > ml) {
			/* pad the magnitude with leading zeros to the length of dm */
			memmove(m + (dl - ml), m, ml + 1);
			memset(m, '0', dl - ml);
			ml = dl;
		}
		for(i = 0; i < ml; i++) {
			int v = (m[ml - 1 - i] - '0') + carry
			        + (i < dl ? dm[dl - 1 - i] - '0' : 0);
			carry = v >= 10;
			m[ml - 1 - i] = (char)('0' + (v - 10 * carry));
		}
		if(carry) {
			memmove(m + 1, m, ml + 1);
			m[0] = '1';
		}
		return;
	}
	/* opposite signs: |ex| - dv, or dv - |ex| with dv's sign */
	if(ml != dl) cmp = ml > dl ? 1 : -1;
	else cmp = strcmp(m, dm);
	if(cmp == 0) {
		REAL__ex_set_zero(ex);
		return;
	}
	if(cmp > 0) {
		borrow = 0;
		for(i = 0; i < ml; i++) {
			int v = (m[ml - 1 - i] - '0') - borrow
			        - (i < dl ? dm[dl - 1 - i] - '0' : 0);
			borrow = v < 0;
			m[ml - 1 - i] = (char)('0' + (v + 10 * borrow));
		}
	} else {
		char r[24];
		char *o = ex;
		borrow = 0;
		for(i = 0; i < dl; i++) {
			int v = (dm[dl - 1 - i] - '0') - borrow
			        - (i < ml ? m[ml - 1 - i] - '0' : 0);
			borrow = v < 0;
			r[dl - 1 - i] = (char)('0' + (v + 10 * borrow));
		}
		r[dl] = '\0';
		if(dn) *o++ = '-';
		memcpy(o, r, dl + 1);
	}
	REAL__ex_norm(ex);
}

/* <0, 0, >0 as the decimal number a is below, equal to or above b. */
static int
REAL__ex_cmp(const char *a, const char *b) {
	int na = a[0] == '-', nb = b[0] == '-', r;
	size_t la, lb;

	if(na != nb) return na ? -1 : 1;
	la = strlen(a + na);
	lb = strlen(b + nb);
	if(la != lb) r = la < lb ? -1 : 1;
	else r = strcmp(a + na, b + nb);
	return na ? -r : r;
}

/* 1 and the number in *v if it has at most 18 digits, else 0. */
static int
REAL__ex_i64(const char *ex, int64_t *v) {
	int neg = ex[0] == '-';
	const char *m = ex + neg;
	int64_t r = 0;

	if(strlen(m) > 18) return 0;
	for(; *m; m++) r = r * 10 + (*m - '0');
	*v = neg ? -r : r;
	return 1;
}

/*
 * The buffer REAL__decimal_parse() fills for a text of n bytes: n bytes of
 * digits, then the exponent (*ex).
 */
static char *
REAL__dec_alloc(size_t n, char **ex) {
	char *p;

	if(n > ((size_t)1 << 28)) return NULL;
	p = (char *)MALLOC(2 * n + 48);
	if(p) *ex = p + n + 1;
	return p;
}

/*
 * A base 10 value (X.690 8.5.7, 8.5.8: NR1, NR2 or NR3 of ISO 6093, the
 * text after the first contents octet) as its significant digits: no leading
 * and no trailing zeros, in digits[] (room for n bytes), their count in *nd,
 * the decimal exponent of the first digit in ex as a decimal number text
 * (room for n + 24 bytes; the value is d1.d2d3... x 10^ex), and the sign. A
 * comma is read as the decimal mark. The exponent has any number of digits.
 * Returns 0 for a finite non-zero number, 1 for a zero (digits all zero; *neg
 * tells whether it was written with a minus sign), -1 if the text is not an
 * ISO 6093 number.
 */
static int
REAL__decimal_parse(const uint8_t *s, size_t n, char *digits, int *nd,
                    char *ex, int *neg) {
	const uint8_t *p = s, *end = s + n, *ip, *fp;
	size_t il, fl, k, i, first = 0, last = 0, total;
	int eneg = 0, any = 0;

	if(n > ((size_t)1 << 28)) return -1;
	while(p < end && *p == ' ') p++;
	*neg = 0;
	if(p < end && (*p == '+' || *p == '-')) *neg = (*p++ == '-');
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
	REAL__ex_set_zero(ex);
	if(p < end && (*p == 'E' || *p == 'e')) {
		const uint8_t *ep;
		char *o = ex + 1;	/* the digits, after room for the sign */
		p++;
		if(p < end && (*p == '+' || *p == '-')) eneg = (*p++ == '-');
		ep = p;
		while(p < end && *p >= '0' && *p <= '9') *o++ = (char)*p++;
		if(p == ep) return -1;
		*o = '\0';
		/* the sign goes in front of the digits */
		if(eneg) *ex = '-';
		else memmove(ex, ex + 1, (size_t)(o - ex));
		REAL__ex_norm(ex);
	}
	if(p != end) return -1;

	total = il + fl;
	for(k = 0; k < total; k++) {
		char c = (char)((k < il) ? ip[k] : fp[k - il]);
		if(c != '0') {
			if(!any) first = k;
			last = k;
			any = 1;
		}
	}
	if(!any) {
		*nd = 0;
		REAL__ex_set_zero(ex);
		return 1;
	}
	for(i = 0, k = first; k <= last; k++, i++)
		digits[i] = (char)((k < il) ? ip[k] : fp[k - il]);
	*nd = (int)i;
	REAL__ex_add(ex, (int64_t)il - 1 - (int64_t)first);
	return 0;
}

int
asn_REAL_is_base2(const REAL_t *st) {
	double d;

	if(!st || !st->buf || st->size < 2 || !(st->buf[0] & 0x80)) return 0;
	if(asn_REAL2double(st, &d)) return errno == ERANGE;	/* beyond a double */
	return d != 0.0;
}

/*
 * X.680 21.8: the text of a realnumber (with a minus sign, or without) is
 * the base 10 value. Stored in the NR3 form that X.690 11.3.2 requires of
 * CER and DER: no spaces, a minus sign for a negative number, neither the
 * first nor the last digit of the mantissa a zero, the full stop and the
 * exponent mark E right after the mantissa, the exponent +0 or without a plus
 * sign. A zero is plus zero (no contents octets) or, written with a minus
 * sign, minus zero.
 */
int
asn_REAL_set_decimal(REAL_t *st, const char *text, size_t len) {
	char *digits, *ex;
	uint8_t *buf, *o;
	int nd = 0, neg = 0, parsed, ret = -1;

	if(!st || !text) {
		errno = EINVAL;
		return -1;
	}
	digits = REAL__dec_alloc(len + 1, &ex);
	if(!digits) return -1;
	parsed = REAL__decimal_parse((const uint8_t *)text, len, digits, &nd,
	                             ex, &neg);
	if(parsed < 0) goto out;
	if(parsed == 1) {
		ret = asn_double2REAL(st, neg ? -0.0 : 0.0);
		goto out;
	}
	/* contents octet, sign, digits, ".E", the exponent, nul */
	REAL__ex_add(ex, -((int64_t)nd - 1));	/* The exponent of the mantissa of nd digits */
	buf = (uint8_t *)MALLOC((size_t)nd + strlen(ex) + 40);
	if(!buf) goto out;
	o = buf;
	*o++ = 0x03;	/* X.690 8.5.8: ISO 6093 NR3 form */
	if(neg) *o++ = '-';
	memcpy(o, digits, (size_t)nd);
	o += nd;
	*o++ = '.';
	*o++ = 'E';
	if(REAL__ex_is_zero(ex)) {
		*o++ = '+';
		*o++ = '0';
	} else {
		size_t xl = strlen(ex);
		memcpy(o, ex, xl);
		o += xl;
	}
	if(st->buf) FREEMEM(st->buf);
	st->buf = buf;
	st->size = (size_t)(o - buf);
	ret = 0;
out:
	FREEMEM(digits);
	if(parsed < 0) errno = EINVAL;
	return ret;
}

/*
 * X.690 11.3.2 (CER, DER), X.691 15.2 (PER) and X.696 (OER): the decimal
 * contents octets of a base 10 value are the one NR3 form that
 * asn_REAL_set_decimal() writes, whatever form (NR1, NR2, NR3 with spaces, a
 * plus sign, an exponent without a decimal mark, a comma) they were received
 * in. If st holds decimal contents, tmp is filled with that form (the caller
 * frees tmp->buf) and 1 is returned; else 0 and tmp is empty.
 */
static int
REAL__canonical_decimal(const REAL_t *st, REAL_t *tmp) {
	REAL_t dec;

	memset(tmp, 0, sizeof(*tmp));
	if(!st || !st->buf || st->size < 2 || (st->buf[0] & 0xC0)) return 0;
	if((st->buf[0] & 0x3F) < 1 || (st->buf[0] & 0x3F) > 3) return 0;
	memset(&dec, 0, sizeof(dec));
	if(asn_REAL_set_decimal(&dec, (const char *)st->buf + 1, st->size - 1)) {
		FREEMEM(dec.buf);
		return 0;	/* Not an ISO 6093 number: written as it is */
	}
	*tmp = dec;
	return 1;
}

/*
 * X.690 11.3.1 (CER, DER), X.691 15.2 (PER) and X.696 12.4 (OER): the
 * contents octets of a base 2 value are the binary encoding with base 2, a
 * mantissa M that is 0 or odd, a binary scaling factor F of 0 and the
 * shortest exponent and mantissa octets (X.690 8.5.7). Contents received in
 * base 8 or 16, with F other than 0, an even mantissa, redundant leading
 * mantissa or exponent octets or a mantissa of 0 are rewritten on the octets
 * (shifts, no double, so any mantissa is exact): M x B^E x 2^F is
 * (M >> t) x 2^(E x log2(B) + F + t) for t the trailing zero bits of M.
 * If st holds binary contents that are not canonical, tmp is filled with the
 * canonical ones (the caller frees tmp->buf) and 1 is returned; else 0 and
 * tmp is empty (st is written as it is: canonical, truncated, a reserved base,
 * or an exponent beyond six octets).
 */
static int
REAL__canonical_binary(const REAL_t *st, REAL_t *tmp) {
	const uint8_t *b, *e, *n;
	uint8_t *out, *m, *o;
	size_t p, elen, nlen, mlen, olen, i, skip;
	unsigned int b0, k, shift;
	int64_t exp, tz = 0;
	int neg;
	uint8_t eb[8];
	size_t ebl;

	memset(tmp, 0, sizeof(*tmp));
	if(!st || !st->buf || st->size < 2 || !(st->buf[0] & 0x80)) return 0;
	b = st->buf;
	b0 = b[0];
	neg = (b0 & 0x40) != 0;
	switch((b0 >> 4) & 3) {
	case 0: k = 1; break;
	case 1: k = 3; break;
	case 2: k = 4; break;
	default: return 0;	/* reserved */
	}
	if((b0 & 3) == 3) {
		elen = b[1];
		p = 2;
		if(elen == 0) return 0;
	} else {
		elen = (b0 & 3) + 1;
		p = 1;
	}
	if(p + elen > st->size) return 0;
	e = b + p;
	n = e + elen;
	nlen = st->size - p - elen;
	/* The exponent without redundant sign octets */
	while(elen > 1 && ((e[0] == 0x00 && !(e[1] & 0x80))
	                   || (e[0] == 0xFF && (e[1] & 0x80)))) {
		e++;
		elen--;
	}
	if(elen > 6) return 0;
	exp = (e[0] & 0x80) ? -1 : 0;
	for(i = 0; i < elen; i++)
		exp = (int64_t)(((uint64_t)exp << 8) | e[i]);
	while(nlen > 0 && n[0] == 0) {
		n++;
		nlen--;
	}
	if(nlen == 0) {
		/* A mantissa of 0 is a zero: no contents, or minus zero (8.5.2) */
		out = (uint8_t *)MALLOC(2);
		if(!out) return 0;
		out[0] = neg ? 0x43 : 0;
		out[1] = 0;
		tmp->buf = out;
		tmp->size = neg ? 1 : 0;
		return 1;
	}
	exp = exp * (int64_t)k + (int64_t)((b0 >> 2) & 3);
	/* Trailing zero bits of the mantissa */
	skip = 0;
	while(n[nlen - 1 - skip] == 0) skip++;
	tz = (int64_t)skip * 8;
	for(shift = 0; !((n[nlen - 1 - skip] >> shift) & 1); shift++) tz++;
	exp += tz;
	mlen = nlen - skip;
	m = (uint8_t *)MALLOC(mlen + 1);
	if(!m) return 0;
	shift = (unsigned int)(tz % 8);
	for(i = 0; i < mlen; i++) {
		unsigned int hi = i ? n[i - 1] : 0;
		m[i] = (uint8_t)((((hi << 8) | n[i]) >> shift) & 0xFF);
	}
	/* The shift may have emptied the first octet */
	skip = 0;
	while(skip + 1 < mlen && m[skip] == 0) skip++;
	mlen -= skip;
	/* The shortest two's complement exponent octets */
	{
		uint64_t u = (uint64_t)exp;
		for(ebl = 8; ebl > 1; ebl--) {
			unsigned int top = (unsigned int)((u >> (8 * (ebl - 1))) & 0xFF);
			unsigned int nxt = (unsigned int)((u >> (8 * (ebl - 2))) & 0xFF);
			if(!((top == 0x00 && !(nxt & 0x80))
			     || (top == 0xFF && (nxt & 0x80))))
				break;
		}
		for(i = 0; i < ebl; i++)
			eb[i] = (uint8_t)((u >> (8 * (ebl - 1 - i))) & 0xFF);
	}
	olen = 1 + (ebl > 3 ? 1 : 0) + ebl + mlen;
	out = (uint8_t *)MALLOC(olen + 1);
	if(!out) {
		FREEMEM(m);
		return 0;
	}
	o = out;
	*o++ = (uint8_t)(0x80 | (neg ? 0x40 : 0)
	                 | (ebl > 3 ? 3 : (unsigned int)(ebl - 1)));
	if(ebl > 3) *o++ = (uint8_t)ebl;
	memcpy(o, eb, ebl);
	o += ebl;
	memcpy(o, m + skip, mlen);
	FREEMEM(m);
	if(olen == st->size && memcmp(out, st->buf, olen) == 0) {
		FREEMEM(out);
		return 0;	/* Canonical already */
	}
	ASN__NUL_TERMINATE(out, olen);
	tmp->buf = out;
	tmp->size = olen;
	return 1;
}

/* The canonical contents of a decimal or a binary value, if not canonical */
static int
REAL__canonical(const REAL_t *st, REAL_t *tmp) {
	if(REAL__canonical_decimal(st, tmp)) return 1;
	return REAL__canonical_binary(st, tmp);
}

asn_enc_rval_t
REAL_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                int tag_mode, ber_tlv_tag_t tag,
                asn_app_consume_bytes_f *cb, void *app_key) {
	REAL_t tmp;
	asn_enc_rval_t erval;

	if(!REAL__canonical((const REAL_t *)sptr, &tmp))
		return der_encode_primitive(td, sptr, tag_mode, tag, cb, app_key);
	erval = der_encode_primitive(td, &tmp, tag_mode, tag, cb, app_key);
	if(erval.structure_ptr == &tmp) erval.structure_ptr = sptr;
	FREEMEM(tmp.buf);
	return erval;
}

/*
 * 1 if st is a base 10 value (decimal contents octets) equal to the number
 * written by text (a realnumber, with an optional minus sign), compared by
 * the digits: no double is involved. A zero is no base 10 value (X.680 21.3
 * NOTE), so 0 for a zero text.
 */
int
asn_REAL_equals_decimal(const REAL_t *st, const char *text) {
	char *da, *db, *ea = NULL, *eb = NULL;
	int na = 0, nb = 0, sa = 0, sb = 0, ra, rb, eq = 0;

	if(!st || !st->buf || st->size < 2 || (st->buf[0] & 0xC0) || !text)
		return 0;
	da = REAL__dec_alloc(st->size, &ea);
	db = REAL__dec_alloc(strlen(text) + 1, &eb);
	if(da && db) {
		ra = REAL__decimal_parse(st->buf + 1, st->size - 1, da, &na, ea,
		                         &sa);
		rb = REAL__decimal_parse((const uint8_t *)text, strlen(text), db,
		                         &nb, eb, &sb);
		eq = ra == 0 && rb == 0 && sa == sb && na == nb
		     && strcmp(ea, eb) == 0
		     && memcmp(da, db, (size_t)na) == 0;
	}
	if(da) FREEMEM(da);
	if(db) FREEMEM(db);
	return eq;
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

/*
 * The text of a base 10 value (X.690 8.5.7, 8.5.8) with its own digits, in
 * the style REAL_FMT_*, in out (room for st->size + 40 bytes).
 * Returns the length, or -1 if it is not a base 10 finite non-zero value
 * (or memory is short): the caller goes the way of the double.
 */
ssize_t
REAL__format_decimal(const REAL_t *st, char *out, size_t outsize, int style) {
	char *digits, *ex = NULL;
	int nd = 0, neg = 0, ret;
	ssize_t len;
	int64_t e64;

	if(!st || !st->buf || st->size < 2 || (st->buf[0] & 0xC0)) return -1;
	digits = REAL__dec_alloc(st->size, &ex);
	if(!digits) return -1;
	ret = REAL__decimal_parse(st->buf + 1, st->size - 1, digits, &nd,
	                          ex, &neg);
	if(ret) {
		len = -1;
	} else if(REAL__ex_i64(ex, &e64)) {
		len = REAL__format_digits(out, outsize, digits, nd, e64, neg, style);
	} else {
		/* an exponent beyond 18 digits is never written plain */
		char *o = out;
		int i;
		size_t xl = strlen(ex);
		if(outsize < (size_t)nd + xl + 8) {
			len = -1;
		} else {
			if(neg) *o++ = '-';
			*o++ = digits[0];
			if(nd > 1) {
				*o++ = '.';
				for(i = 1; i < nd; i++) *o++ = digits[i];
			} else if(style != REAL_FMT_JER) {
				*o++ = '.';
				*o++ = '0';
			}
			*o++ = style == REAL_FMT_JER ? 'e' : 'E';
			memcpy(o, ex, xl);
			o += xl;
			*o = '\0';
			len = o - out;
		}
	}
	FREEMEM(digits);
	return len;
}

/*
 * Write the value of a REAL_t. A base 10 value (X.680 21.3 NOTE, 21.5 NOTE 1)
 * is written with its own digits, never through a double (X.693 8.3.7,
 * 9.2.3); anything else goes the way of REAL__dump().
 * Returns the number of bytes written, -1 on an error.
 */
static ssize_t
REAL__dump_REAL(const REAL_t *st, int canonical, asn_app_consume_bytes_f *cb,
                void *app_key) {
	double d;

	if(st && st->buf && st->size > 1 && !(st->buf[0] & 0xC0)) {
		size_t osize = st->size + 40;
		char *out = (char *)MALLOC(osize);
		ssize_t len;
		if(!out) return -1;
		len = REAL__format_decimal(st, out, osize,
		    canonical ? REAL_FMT_XER_CANONICAL : REAL_FMT_XER_BASIC);
		if(len > 0) {
			if(cb(out, (size_t)len, app_key) < 0) len = -1;
			FREEMEM(out);
			return len;
		}
		FREEMEM(out);
	}
	if(asn_REAL2double(st, &d) || !REAL__binary_is_double(st)) {
		/* a base 2 value beyond a double: its exact digits */
		char *out = NULL;
		ssize_t len = REAL__format_binary(st, &out, canonical
		    ? REAL_FMT_XER_CANONICAL : REAL_FMT_XER_BASIC);
		if(len < 0) return -1;
		if(cb(out, (size_t)len, app_key) < 0) len = -1;
		FREEMEM(out);
		return len;
	}
	return REAL__dump(d, canonical, cb, app_key);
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
	else if(!REAL__is_decimal_value(st) && asn_REAL2double(st, &d)
	        && !(st->size > 1 && (st->buf[0] & 0x80)))
		ret = cb("<error>", 7, app_key);
	else
		ret = REAL__dump_REAL(st, 0, cb, app_key);

	return (ret < 0) ? -1 : 0;
}

/*
 * Whether st is a base 10 finite non-zero value that its digits give (X.690
 * 8.5.8): such a value is written, checked and compared by its digits, also
 * when it is beyond the range of a double (X.680 21.3).
 */
static int
REAL__is_decimal_value(const REAL_t *st) {
	char *digits, *ex = NULL;
	int nd = 0, neg = 0, ret;

	if(!st || !st->buf || st->size < 2 || (st->buf[0] & 0xC0)) return 0;
	if((st->buf[0] & 0x3F) < 1 || (st->buf[0] & 0x3F) > 3) return 0;
	digits = REAL__dec_alloc(st->size, &ex);
	if(!digits) return 0;
	ret = REAL__decimal_parse(st->buf + 1, st->size - 1, digits, &nd,
	                          ex, &neg);
	FREEMEM(digits);
	return ret == 0;
}

/*
 * Whether a base 2 value (binary contents octets) that is beyond a double is
 * beyond it by its size (1) and not by being too close to zero (0): the
 * binary exponent of its leading bit is above zero. The caller knows that
 * asn_REAL2double() refused it as out of range.
 */
static int
REAL__binary_is_large(const REAL_t *st) {
	unsigned int octv = st->buf[0];
	int baseF = (octv & 0x30) == 0x10 ? 3 : (octv & 0x30) == 0x20 ? 4 : 1;
	int scaleF = (octv & 0x0C) >> 2;
	unsigned int elen = (octv & 0x03) + 1;
	const uint8_t *ptr, *end = st->buf + st->size;
	int64_t expval, totexp;
	int nbits = 0, i;
	uint64_t n64 = 0;

	if(elen == 4) {
		if(st->size < 3) return 1;
		elen = st->buf[1];
		ptr = &st->buf[2];
		if(elen > 4 || st->size < 2 + (size_t)elen)
			return (ptr[0] & 0x80) ? 0 : 1;	/* the sign of the exponent */
	} else {
		ptr = &st->buf[1];
		if(st->size < 1 + (size_t)elen) return 1;
	}
	expval = (int64_t)(*(const int8_t *)ptr);
	for(i = 1, ptr++; i < (int)elen; i++, ptr++)
		expval = (expval * 256) + *ptr;
	while(ptr < end && *ptr == 0) ptr++;
	totexp = expval * baseF + scaleF;
	for(i = 0; i < 8 && ptr < end; i++, ptr++)
		n64 = (n64 << 8) | *ptr;
	if(ptr < end) totexp += (int64_t)(end - ptr) * 8;
	while(nbits < 64 && (n64 >> nbits) != 0) nbits++;
	return totexp + nbits > 0;
}

/*
 * A binary value (X.690 8.5.7) as its sign, the binary exponent of its
 * leading bit, and the octets of N from the first one that is not zero.
 * Returns 0 if st is no binary value or its exponent has more than 8 octets.
 */
static int
REAL__binary_parts(const REAL_t *st, int *neg, int64_t *msb,
                   const uint8_t **n, size_t *nlen, int *lead) {
	unsigned int octv;
	int baseF, scaleF, i;
	unsigned int elen;
	const uint8_t *ptr, *end;
	int64_t expval;

	if(!st || !st->buf || st->size < 2 || !((octv = st->buf[0]) & 0x80))
		return 0;
	baseF = (octv & 0x30) == 0x10 ? 3 : (octv & 0x30) == 0x20 ? 4 : 1;
	scaleF = (octv & 0x0C) >> 2;
	elen = (octv & 0x03) + 1;
	if(elen == 4) {
		if(st->size < 3) return 0;
		elen = st->buf[1];
		ptr = &st->buf[2];
	} else {
		ptr = &st->buf[1];
	}
	if(elen == 0 || elen > 8 || st->size < (size_t)(ptr - st->buf) + elen)
		return 0;
	expval = (int64_t)(*(const int8_t *)ptr);
	for(i = 1, ptr++; i < (int)elen; i++, ptr++)
		expval = (int64_t)((uint64_t)expval << 8) | *ptr;
	/* an exponent beyond 2^60 is not told: no text, no order is made of it */
	if(expval > ((int64_t)1 << 60) || expval < -((int64_t)1 << 60)) return 0;
	end = st->buf + st->size;
	while(ptr < end && *ptr == 0) ptr++;
	if(ptr == end) return 0;
	for(*lead = 0; !((*ptr << *lead) & 0x80); (*lead)++) ;
	*n = ptr;
	*nlen = (size_t)(end - ptr);
	*neg = (octv & 0x40) != 0;
	*msb = expval * baseF + scaleF + (int64_t)(*nlen) * 8 - *lead - 1;
	return 1;
}

/*
 * Natural numbers of any size, for the exact text of a base 2 value and for
 * reading one back: arrays of 32-bit limbs, the least significant first, in
 * the radix 10^9 (decimal text) or 2^32 (binary). The products are made by
 * the schoolbook method below 40 limbs and by the Karatsuba method above
 * (about n^1.585 limb operations); a number is converted between the radixes
 * by splitting it in halves (about the cost of one product, times log n).
 * The recursion is as deep as log2 of the size. Every allocation is checked;
 * a failure makes the whole operation fail (-1) and nothing is leaked.
 */
#define	NAT_KARATSUBA	40
#define	NAT_LEAF	32
typedef uint32_t nat_limb_t;
typedef struct { nat_limb_t *d; size_t n; } nat_t;

static size_t
nat_trim(const nat_limb_t *a, size_t n) {
	while(n && !a[n - 1]) n--;
	return n;
}

/* o[0..lx) += x[0..lx), carrying on to o[olen) */
static void
nat_add_at(nat_limb_t *o, size_t olen, const nat_limb_t *x, size_t lx,
           uint64_t R) {
	uint64_t c = 0;
	size_t i;
	for(i = 0; i < lx && i < olen; i++) {
		uint64_t t = (uint64_t)o[i] + x[i] + c;
		if(t >= R) { t -= R; c = 1; } else c = 0;
		o[i] = (nat_limb_t)t;
	}
	for(; c && i < olen; i++) {
		uint64_t t = (uint64_t)o[i] + c;
		if(t >= R) { t -= R; c = 1; } else c = 0;
		o[i] = (nat_limb_t)t;
	}
}

/* x -= y (x >= y) */
static void
nat_sub_at(nat_limb_t *x, size_t lx, const nat_limb_t *y, size_t ly,
           uint64_t R) {
	uint64_t b = 0;
	size_t i;
	for(i = 0; i < lx && (i < ly || b); i++) {
		uint64_t yy = (i < ly ? y[i] : 0) + b;
		if(x[i] >= yy) { x[i] = (nat_limb_t)(x[i] - yy); b = 0; }
		else { x[i] = (nat_limb_t)((uint64_t)x[i] + R - yy); b = 1; }
	}
}

/* a x m + add, in place: the new length (the array has room for one more) */
static size_t
nat_muladd(nat_limb_t *a, size_t len, uint64_t m, uint64_t add, uint64_t R) {
	uint64_t c = add;
	size_t i;
	if(R == 0) return len;	/* never: R is a radix */
	for(i = 0; i < len; i++) {
		uint64_t t = (uint64_t)a[i] * m + c;
		a[i] = (nat_limb_t)(t % R);
		c = t / R;
	}
	while(c) {
		a[len++] = (nat_limb_t)(c % R);
		c /= R;
	}
	return len;
}

static void
nat_school(nat_limb_t *o, const nat_limb_t *a, size_t la, const nat_limb_t *b,
           size_t lb, uint64_t R) {
	size_t i, j;
	if(R == 0) return;	/* never: R is a radix */
	for(i = 0; i < la; i++) {
		uint64_t c = 0, ai = a[i];
		if(!ai) continue;
		for(j = 0; j < lb; j++) {
			uint64_t t = (uint64_t)o[i + j] + ai * b[j] + c;
			o[i + j] = (nat_limb_t)(t % R);
			c = t / R;
		}
		o[i + lb] = (nat_limb_t)c;
	}
}

/* o (zeroed, la + lb limbs) = a x b, la >= lb >= 1; 0 or -1 */
static int
nat_kmul(nat_limb_t *o, const nat_limb_t *a, size_t la, const nat_limb_t *b,
         size_t lb, uint64_t R) {
	size_t m, pos;

	if(lb < NAT_KARATSUBA) {
		nat_school(o, a, la, b, lb, R);
		return 0;
	}
	m = (la + 1) / 2;
	if(la >= 2 * lb || lb <= m) {
		/* unbalanced: pieces of a as long as b */
		for(pos = 0; pos < la; pos += lb) {
			size_t cl = la - pos < lb ? la - pos : lb;
			nat_limb_t *t = (nat_limb_t *)CALLOC(cl + lb, sizeof(*t));
			int r;
			if(!t) return -1;
			r = cl >= lb ? nat_kmul(t, a + pos, cl, b, lb, R)
			             : nat_kmul(t, b, lb, a + pos, cl, R);
			if(!r) nat_add_at(o + pos, la + lb - pos, t, cl + lb, R);
			FREEMEM(t);
			if(r) return -1;
		}
		return 0;
	}
	{
		/* a = a1 B^m + a0, b = b1 B^m + b0 */
		size_t la1 = la - m, lb1 = lb - m, l0, l2, ls;
		nat_limb_t *z0, *z2, *z1, *sa, *sb;
		size_t ta0, ta1, tb0, tb1;
		int r = -1;

		ta0 = nat_trim(a, m); ta1 = nat_trim(a + m, la1);
		tb0 = nat_trim(b, m); tb1 = nat_trim(b + m, lb1);
		l0 = 2 * m; l2 = la1 + lb1; ls = m + 1;
		z0 = (nat_limb_t *)CALLOC(l0, sizeof(*z0));
		z2 = (nat_limb_t *)CALLOC(l2, sizeof(*z2));
		z1 = (nat_limb_t *)CALLOC(2 * ls, sizeof(*z1));
		sa = (nat_limb_t *)CALLOC(ls, sizeof(*sa));
		sb = (nat_limb_t *)CALLOC(ls, sizeof(*sb));
		if(!z0 || !z2 || !z1 || !sa || !sb) goto out;
		if(ta0 && tb0) {
			if(ta0 >= tb0 ? nat_kmul(z0, a, ta0, b, tb0, R)
			              : nat_kmul(z0, b, tb0, a, ta0, R)) goto out;
		}
		if(ta1 && tb1) {
			if(ta1 >= tb1 ? nat_kmul(z2, a + m, ta1, b + m, tb1, R)
			              : nat_kmul(z2, b + m, tb1, a + m, ta1, R)) goto out;
		}
		memcpy(sa, a, m * sizeof(*sa));
		nat_add_at(sa, ls, a + m, ta1, R);
		memcpy(sb, b, m * sizeof(*sb));
		nat_add_at(sb, ls, b + m, tb1, R);
		{
			size_t xa = nat_trim(sa, ls), xb = nat_trim(sb, ls);
			if(xa && xb) {
				if(xa >= xb ? nat_kmul(z1, sa, xa, sb, xb, R)
				            : nat_kmul(z1, sb, xb, sa, xa, R)) goto out;
			}
		}
		nat_sub_at(z1, 2 * ls, z0, l0, R);
		nat_sub_at(z1, 2 * ls, z2, l2, R);
		nat_add_at(o, la + lb, z0, l0, R);
		nat_add_at(o + m, la + lb - m, z1, 2 * ls, R);
		nat_add_at(o + 2 * m, la + lb - 2 * m, z2, l2, R);
		r = 0;
	out:
		FREEMEM(z0); FREEMEM(z1); FREEMEM(z2); FREEMEM(sa); FREEMEM(sb);
		return r;
	}
}

/* *out = a x b (trimmed, malloc'ed, at least one limb); 0 or -1 */
static int
nat_mul(const nat_limb_t *a, size_t la, const nat_limb_t *b, size_t lb,
        uint64_t R, nat_t *out) {
	nat_limb_t *o;
	size_t n;

	la = nat_trim(a, la);
	lb = nat_trim(b, lb);
	if(la > ((size_t)-1) / 8 - lb - 2) return -1;
	o = (nat_limb_t *)CALLOC(la + lb + 1, sizeof(*o));
	if(!o) return -1;
	if(la && lb) {
		if(la >= lb ? nat_kmul(o, a, la, b, lb, R)
		            : nat_kmul(o, b, lb, a, la, R)) {
			FREEMEM(o);
			return -1;
		}
	}
	n = nat_trim(o, la + lb);
	out->d = o;
	out->n = n;
	return 0;
}

/* *out = base^k in the radix R; 0 or -1 */
static int
nat_pow(uint32_t base, uint64_t k, uint64_t R, nat_t *out) {
	nat_limb_t *p = (nat_limb_t *)CALLOC(2, sizeof(*p));
	size_t len = 1;
	int bit, started = 0;

	if(!p) return -1;
	*p = 1;
	for(bit = 63; bit >= 0; bit--) {
		if(started) {
			nat_t q;
			if(nat_mul(p, len, p, len, R, &q)) { FREEMEM(p); return -1; }
			FREEMEM(p);
			p = q.d;
			len = q.n;
		}
		if((k >> bit) & 1) {
			nat_limb_t *g = (nat_limb_t *)REALLOC(p, (len + 3) * sizeof(*p));
			if(!g) { FREEMEM(p); return -1; }
			p = g;
			len = nat_muladd(p, len, base, 0, R);
			started = 1;
		}
	}
	out->d = p;
	out->n = len;
	return 0;
}

/* src[0..ns) of the radix Rs as a number of the radix Rt, with the powers pw[j] = Rs^(32 x 2^j) */
static int
nat_conv(const nat_limb_t *src, size_t ns, uint64_t Rs, uint64_t Rt,
         const nat_t *pw, nat_t *out) {
	nat_limb_t *r;
	size_t len, i;

	ns = nat_trim(src, ns);
	if(ns <= NAT_LEAF) {
		size_t cap = ns * 2 + 4;
		r = (nat_limb_t *)CALLOC(cap, sizeof(*r));
		if(!r) return -1;
		len = 0;
		for(i = ns; i > 0; i--) {
			if(len == 0) {
				len = nat_muladd(r, 0, Rs, src[i - 1], Rt);
			} else {
				len = nat_muladd(r, len, Rs, src[i - 1], Rt);
			}
		}
		out->d = r;
		out->n = len;
		return 0;
	}
	{
		size_t m = NAT_LEAF;
		int j = 0;
		nat_t lo, hi, pr;
		size_t cap;

		while(m * 2 < ns) { m *= 2; j++; }	/* m < ns <= 2m */
		if(nat_conv(src, m, Rs, Rt, pw, &lo)) return -1;
		if(nat_conv(src + m, ns - m, Rs, Rt, pw, &hi)) {
			FREEMEM(lo.d);
			return -1;
		}
		if(nat_mul(hi.d, hi.n, pw[j].d, pw[j].n, Rt, &pr)) {
			FREEMEM(lo.d); FREEMEM(hi.d);
			return -1;
		}
		FREEMEM(hi.d);
		cap = (pr.n > lo.n ? pr.n : lo.n) + 2;
		r = (nat_limb_t *)REALLOC(pr.d, cap * sizeof(*r));
		if(!r) { FREEMEM(pr.d); FREEMEM(lo.d); return -1; }
		memset(r + pr.n, 0, (cap - pr.n) * sizeof(*r));
		nat_add_at(r, cap, lo.d, lo.n, Rt);
		FREEMEM(lo.d);
		out->d = r;
		out->n = nat_trim(r, cap);
		return 0;
	}
}

/* convert, building the powers it needs */
static int
nat_convert(const nat_limb_t *src, size_t ns, uint64_t Rs, uint64_t Rt,
            nat_t *out) {
	nat_t pw[64];
	size_t m = NAT_LEAF;
	memset(pw, 0, sizeof(pw));
	int np = 0, j, r = -1;

	ns = nat_trim(src, ns);
	while(m < ns && np < 62) {	/* the powers for the splits of sizes up to ns */
		if(np == 0) {
			/* each step adds three limbs at most */
			nat_limb_t *p = (nat_limb_t *)CALLOC(3 * NAT_LEAF + 1, sizeof(*p));
			size_t len = 1, i;
			if(!p) goto fail;
			p[0] = 1;
			for(i = 0; i < NAT_LEAF; i++)
				len = nat_muladd(p, len, Rs, 0, Rt);
			pw[0].d = p;
			pw[0].n = len;
		} else if(nat_mul(pw[np - 1].d, pw[np - 1].n, pw[np - 1].d,
		                  pw[np - 1].n, Rt, &pw[np])) {
			goto fail;
		}
		np++;
		m *= 2;
	}
	r = nat_conv(src, ns, Rs, Rt, pw, out);
fail:
	for(j = 0; j < np; j++) FREEMEM(pw[j].d);
	return r;
}

/*
 * The exact decimal text of a finite non-zero base 2 value N x 2^E (X.690
 * 8.5.7: the contents octets of a binary encoding), whatever its size. The
 * digits of N x 2^E (E >= 0) or of N x 5^-E (E < 0, the point shifted -E
 * places) are made in the radix 10^9 and written as REAL__format_digits()
 * writes the digits of a double (X.693 9.2.3 for canonical XER, X.697 23.3
 * for JER), without the trailing zeros.
 *
 * There is no bound on the value: the exponent field of up to 8 octets and
 * any number of octets of N are read. The text has about 0.30 E (E >= 0) or
 * 0.70 |E| (E < 0) digits plus 2.4 digits per octet of N; the work is that
 * of a few products of numbers that long, Karatsuba, about (digits / 9)^1.585
 * limb operations, plus (octets of N) x (digits of N) / 36 for N itself
 * (done by halving, so about one product times log). The memory is a few
 * times the text. A value whose text does not fit the address space or an
 * int fails (-1) cleanly, as does a failed allocation.
 * The text is malloc'ed in *outp (the caller frees it). Returns its length
 * or -1.
 */
ssize_t
REAL__format_binary(const REAL_t *st, char **outp, int style) {
	int neg = 0, lead = 0;
	int64_t msb = 0, e2;
	const uint8_t *n = NULL;
	size_t nlen = 0, nl, i, nd;
	nat_limb_t *bl = NULL;
	nat_t big, nlim, pw, prod;
	char *digits, *o;
	ssize_t len;
	uint64_t left;
	double est;

	*outp = NULL;
	if(!st || !st->buf || st->size < 2 || !(st->buf[0] & 0x80)) return -1;
	if(!REAL__binary_parts(st, &neg, &msb, &n, &nlen, &lead)) return -1;
	if(nlen > ((size_t)1 << 28)) return -1;
	e2 = msb - (int64_t)nlen * 8 + lead + 1;
	left = e2 < 0 ? (uint64_t)(-e2) : (uint64_t)e2;
	est = (double)left * (e2 < 0 ? 0.699 : 0.302) + (double)nlen * 2.41 + 40.0;
	if(est > 2000000000.0) return -1;	/* the text is longer than an int */

	/* N as limbs of the radix 2^32 */
	nl = (nlen + 3) / 4;
	bl = (nat_limb_t *)CALLOC(nl + 1, sizeof(*bl));
	if(!bl) return -1;
	for(i = 0; i < nlen; i++) {
		size_t from_end = nlen - 1 - i;
		bl[from_end / 4] |= (nat_limb_t)((uint32_t)n[i] << (8 * (from_end % 4)));
	}
	if(nat_convert(bl, nl, 4294967296u, 1000000000u, &nlim)) {
		FREEMEM(bl);
		return -1;
	}
	FREEMEM(bl);
	if(left) {
		if(nat_pow(e2 < 0 ? 5u : 2u, left, 1000000000u, &pw)) {
			FREEMEM(nlim.d);
			return -1;
		}
		if(nat_mul(nlim.d, nlim.n, pw.d, pw.n, 1000000000u, &prod)) {
			FREEMEM(nlim.d); FREEMEM(pw.d);
			return -1;
		}
		FREEMEM(nlim.d); FREEMEM(pw.d);
		big = prod;
	} else {
		big = nlim;
	}
	if(big.n == 0) { FREEMEM(big.d); return -1; }
	if(big.n > ((size_t)2000000000u) / 9) { FREEMEM(big.d); return -1; }
	digits = (char *)MALLOC(big.n * 9 + 1);
	if(!digits) { FREEMEM(big.d); return -1; }
	nd = (size_t)snprintf(digits, 10, "%u", (unsigned)big.d[big.n - 1]);
	for(i = 1; i < big.n; i++) {
		snprintf(digits + nd, 10, "%09u", (unsigned)big.d[big.n - 1 - i]);
		nd += 9;
	}
	FREEMEM(big.d);
	/* the decimal exponent of the first digit, then the zeros at the end go */
	{
		int64_t exp10 = (int64_t)nd - 1 - (e2 < 0 ? (int64_t)left : 0);
		while(nd > 1 && digits[nd - 1] == '0') nd--;
		o = (char *)MALLOC(nd + 64);
		if(!o) { FREEMEM(digits); return -1; }
		len = REAL__format_digits(o, nd + 64, digits, nd,
		                          (asn_int_t)exp10, neg, style);
	}
	FREEMEM(digits);
	if(len < 0) { FREEMEM(o); return -1; }
	*outp = o;
	return len;
}

/*
 * The number D x 10^X (D the nd decimal digits dg, no leading and no
 * trailing zero, nd >= 1, with the sign neg) as a base 2 value, stored in st
 * as binary contents octets (X.690 8.5.7, an odd mantissa, 11.3.1) when it
 * is exact: for X >= 0 it is D x 5^X x 2^X, for X < 0 it is D / 5^-X x
 * 2^X when 5^-X divides D (an exact division by the multiplication with the
 * inverse of 5^-X modulo a power of 2, checked by the product).
 * Returns 0 and the value, 1 if there is no base 2 value (it is not exact, or
 * its size is out of proportion with the text, see below), -1 on failure.
 *
 * The work is bounded by the size of the text: X < 0 needs 5^-X <= D, so
 * -X is at most 1.43 nd; for X >= 0 the value has 2.3 X bits more than D, so
 * X is allowed 65536 and 4 nd (a text such as 1e100000 is not read, though
 * a REAL of the form 5^100000 x 2^100000 writes it). The cost is a few
 * products of numbers of that many bits (Karatsuba).
 */
int
REAL__set_binary_decimal(REAL_t *st, int neg, const char *dg, size_t nd,
                         int64_t X) {
	nat_limb_t *src = NULL;
	nat_limb_t *inv = NULL, *tmp = NULL;	/* for a negative X */
	nat_t d, t, nn = { NULL, 0 };
	size_t ns, i, nbits, nbytes, hdr, elen, tz = 0;
	int64_t E;
	int ret = -1;
	uint8_t *buf = NULL, *o;

	d.d = t.d = NULL;
	if(!nd) return 1;
	if(X < 0) {
		uint64_t k = (uint64_t)(-X);
		if((double)k * 2.321 > (double)nd * 3.3220 + 40.0) return 1;
	} else if((uint64_t)X > 65536u + 4u * (uint64_t)nd) {
		return 1;
	}
	ns = (nd + 8) / 9;
	src = (nat_limb_t *)CALLOC(ns + 1, sizeof(*src));
	if(!src) return -1;
	for(i = 0; i < nd; i++) {
		size_t pos = nd - 1 - i;	/* from the end */
		uint32_t m = 1;
		size_t q;
		for(q = 0; q < pos % 9; q++) m *= 10u;
		src[pos / 9] += (nat_limb_t)((uint32_t)(dg[i] - '0') * m);
	}
	/* src[j] is the j-th group of 9 digits from the end */
	ret = nat_convert(src, ns, 1000000000u, 4294967296u, &d);
	FREEMEM(src);
	if(ret) return -1;
	ret = -1;
	if(X >= 0) {
		if(X > 0) {
			if(nat_pow(5u, (uint64_t)X, 4294967296u, &t)) goto out;
			if(nat_mul(d.d, d.n, t.d, t.n, 4294967296u, &nn)) goto out;
		} else {
			nn = d;
			d.d = NULL;
		}
		E = X;
	} else {
		/* N = D / 5^k exactly, or none */
		uint64_t k = (uint64_t)(-X);
		size_t W, p, p2;
		nat_t y, nlow;
		uint64_t x0, tl;

		if(nat_pow(5u, k, 4294967296u, &t)) goto out;
		if(d.n < t.n) { ret = 1; goto out; }
		W = d.n - t.n + 1;
		/* inverse of 5^k modulo 2^32 */
		tl = t.d[0];
		x0 = 1;
		for(i = 0; i < 6; i++) {
			uint64_t tx = (tl * x0) & 0xFFFFFFFFu;
			uint64_t two = (2u + 0x100000000u - tx) & 0xFFFFFFFFu;
			x0 = (x0 * two) & 0xFFFFFFFFu;
		}
		inv = (nat_limb_t *)CALLOC(W + 2, sizeof(*inv));
		tmp = (nat_limb_t *)CALLOC(W + 2, sizeof(*tmp));
		if(!inv || !tmp) goto out;
		inv[0] = (nat_limb_t)x0;
		for(p = 1; p < W; p = p2) {
			size_t tl2, j;
			nat_t xnew;
			p2 = p * 2 < W ? p * 2 : W;
			tl2 = t.n < p2 ? t.n : p2;
			if(nat_mul(t.d, tl2, inv, p, 4294967296u, &y)) goto out;
			/* tmp = 2 - y modulo 2^(32 p2) */
			for(j = 0; j < p2; j++)
				tmp[j] = (nat_limb_t)(0xFFFFFFFFu - (j < y.n ? y.d[j] : 0u));
			FREEMEM(y.d);
			{
				uint64_t c = 3;
				for(j = 0; j < p2 && c; j++) {
					uint64_t s = (uint64_t)tmp[j] + c;
					tmp[j] = (nat_limb_t)(s & 0xFFFFFFFFu);
					c = s >> 32;
				}
			}
			if(nat_mul(inv, p, tmp, p2, 4294967296u, &xnew)) goto out;
			for(j = 0; j < p2; j++) inv[j] = j < xnew.n ? xnew.d[j] : 0;
			FREEMEM(xnew.d);
		}
		/* N = D x inv modulo 2^(32 W) */
		{
			size_t dl = d.n < W ? d.n : W, j;
			nn.d = (nat_limb_t *)CALLOC(W + 1, sizeof(*nn.d));
			if(!nn.d) goto out;
			if(nat_mul(d.d, dl, inv, W, 4294967296u, &nlow)) goto out;
			for(j = 0; j < W; j++) nn.d[j] = j < nlow.n ? nlow.d[j] : 0;
			FREEMEM(nlow.d);
			nn.n = nat_trim(nn.d, W);
		}
		/* the check: N x 5^k = D */
		{
			nat_t chk;
			size_t dn = nat_trim(d.d, d.n);
			int same;
			if(nat_mul(nn.d, nn.n, t.d, t.n, 4294967296u, &chk)) goto out;
			same = chk.n == dn && !memcmp(chk.d, d.d, dn * sizeof(*chk.d));
			FREEMEM(chk.d);
			if(!same) { ret = 1; goto out; }
		}
		E = X;
	}
	if(nn.n == 0) { ret = 1; goto out; }
	/* an odd mantissa: drop the zero bits at the low end */
	{
		size_t li = 0;
		while(li < nn.n && nn.d[li] == 0) li++;
		{
			nat_limb_t v = nn.d[li];
			int b = 0;
			while(!((v >> b) & 1u)) b++;
			tz = li * 32 + (size_t)b;
		}
	}
	if(tz) {
		size_t w = tz / 32, sh = tz % 32, j;
		for(j = 0; j + w < nn.n; j++) {
			uint64_t lo = nn.d[j + w] >> sh;
			uint64_t hi = (j + w + 1 < nn.n && sh)
			    ? ((uint64_t)nn.d[j + w + 1] << (32 - sh)) & 0xFFFFFFFFu : 0;
			nn.d[j] = (nat_limb_t)(lo | hi);
		}
		nn.n = nat_trim(nn.d, nn.n - w);
		E += (int64_t)tz;
	}
	{
		uint64_t top = nn.d[nn.n - 1];
		int b = 0;
		while(top >> b) b++;
		nbits = (nn.n - 1) * 32 + (size_t)b;
	}
	nbytes = (nbits + 7) / 8;
	/* the exponent in two's complement, in the fewest octets */
	elen = 1;
	while(elen < 8) {
		int64_t lim = (int64_t)1 << (8 * elen - 1);
		if(E >= -lim && E < lim) break;
		elen++;
	}
	hdr = 1 + (elen > 3 ? 1 : 0);
	if(asn__buf_resize(&buf, hdr + elen + nbytes + 1)) goto out;
	o = buf;
	*o++ = (uint8_t)(0x80 | (neg ? 0x40 : 0) | (elen <= 3 ? elen - 1 : 3));
	if(elen > 3) *o++ = (uint8_t)elen;
	for(i = 0; i < elen; i++)
		*o++ = (uint8_t)(((uint64_t)E >> (8 * (elen - 1 - i))) & 0xFF);
	for(i = 0; i < nbytes; i++) {
		size_t from_end = nbytes - 1 - i;
		*o++ = (uint8_t)((nn.d[from_end / 4] >> (8 * (from_end % 4))) & 0xFF);
	}
	*o = 0;
	if(st->buf) FREEMEM(st->buf);
	st->buf = buf;
	st->size = hdr + elen + nbytes;
	ret = 0;
out:
	if(d.d) FREEMEM(d.d);
	if(t.d) FREEMEM(t.d);
	if(nn.d) FREEMEM(nn.d);
	FREEMEM(inv);
	FREEMEM(tmp);
	return ret;
}


/*
 * Whether a binary value (X.690 8.5.7) is exactly a double: at most 53 bits
 * from the first to the last one that is set, the exponent of the first one
 * at most 1023 and that of the last one at least -1074. A value that is not
 * written with the digits of its double but exactly (X.693 9.2.3, X.697 23.3).
 * 1 also for a value that is not binary or is zero.
 */
int
REAL__binary_is_double(const REAL_t *st) {
	int neg = 0, lead = 0;
	int64_t msb = 0, lsb;
	const uint8_t *n = NULL;
	size_t nlen = 0, last, i;
	int b;

	if(!st || !st->buf || st->size < 2 || !(st->buf[0] & 0x80)) return 1;
	if(!REAL__binary_parts(st, &neg, &msb, &n, &nlen, &lead)) return 1;
	last = nlen;
	while(last > 1 && n[last - 1] == 0) last--;
	for(b = 0; b < 8 && !((n[last - 1] >> b) & 1); b++) ;
	/* the position from the top of the last bit that is set */
	i = (last - 1) * 8 + (size_t)(7 - b) - (size_t)lead;
	lsb = msb - (int64_t)i;
	return i < 53 && msb <= 1023 && lsb >= -1074;
}

static int
REAL__bit(const uint8_t *n, size_t nlen, int lead, size_t i) {
	size_t k = (size_t)lead + i;
	return (k >> 3) < nlen ? (*(n + (k >> 3)) >> (7 - (k & 7))) & 1 : 0;
}

/*
 * Exact order of two binary values of one sign: by the exponent of the
 * leading bit, then by the bits of N (X.690 11.3.1 gives the same order for
 * the canonical form). Returns 2 if a value cannot be read.
 */
static int
REAL__cmp_binary(const REAL_t *a, const REAL_t *b) {
	int na, nb, la = 0, lb = 0, r;
	int64_t ma, mb;
	const uint8_t *pa, *pb;
	size_t lena, lenb, i, bits;

	if(!REAL__binary_parts(a, &na, &ma, &pa, &lena, &la)
	   || !REAL__binary_parts(b, &nb, &mb, &pb, &lenb, &lb))
		return 2;
	if(na != nb) return na ? -1 : 1;
	if(ma != mb) r = ma < mb ? -1 : 1;
	else {
		bits = lena > lenb ? lena * 8 : lenb * 8;
		r = 0;
		for(i = 0; i < bits && !r; i++) {
			int x = REAL__bit(pa, lena, la, i);
			int y = REAL__bit(pb, lenb, lb, i);
			if(x != y) r = x < y ? -1 : 1;
		}
	}
	return na ? -r : r;
}

/*
 * Exact order of a binary value and a decimal one. Unsigned numbers of any
 * size are kept as arrays of 32-bit limbs, least significant first, and
 * scaled to integers: N x 2^E against D x 10^X is
 *   N x 2^(E-X) x 5^(-X)  against  D        (X < 0), and
 *   N x 2^(E-X)           against  D x 5^X  (X >= 0, E >= X), else
 *   N                     against  D x 5^X x 2^(X-E).
 * A size cap keeps the work and the memory bounded: |X| and the number of
 * decimal digits D are at most REAL__EXACT_MAX (100000) and the scaling shifts
 * at most 1000000 bits; beyond that the order is decided by the logarithms
 * of both numbers in fixed point of up to 2048 bits with rigorous error
 * bounds (REAL__cmp_bin_dec_prec()), and is left open (2) only when the
 * two numbers differ by less than a part in about 2^1900 of their size.
 */
#define	REAL__EXACT_MAX	100000

/* limbs x m + a, in place (the array has room); returns the new length */
static size_t
REAL__big_muladd(uint32_t *a, size_t len, uint32_t m, uint32_t add) {
	uint64_t carry = add;
	size_t i;

	for(i = 0; i < len; i++) {
		uint64_t t = (uint64_t)a[i] * m + carry;
		a[i] = (uint32_t)(t & 0xFFFFFFFFu);
		carry = t >> 32;
	}
	if(carry) a[len++] = (uint32_t)carry;
	return len;
}

static size_t
REAL__big_mul5pow(uint32_t *a, size_t len, int64_t k) {
	while(k >= 13) {
		len = REAL__big_muladd(a, len, 1220703125u, 0);
		k -= 13;
	}
	if(k > 0) {
		uint32_t m = 1;
		while(k-- > 0) m *= 5;
		len = REAL__big_muladd(a, len, m, 0);
	}
	return len;
}

/* a x 2^bits into out (zeroed, len + bits / 32 + 2 limbs); the new length */
static size_t
REAL__big_shl(const uint32_t *a, size_t len, int64_t bits, uint32_t *out) {
	size_t word = (size_t)(bits / 32), i;
	unsigned int rem = (unsigned int)(bits % 32);

	for(i = 0; i < len; i++) {
		uint64_t v = (uint64_t)a[i] << rem;
		out[i + word] |= (uint32_t)(v & 0xFFFFFFFFu);
		out[i + word + 1] |= (uint32_t)(v >> 32);
	}
	len += word + 1;
	while(len && out[len - 1] == 0) len--;
	return len;
}

static int
REAL__big_cmp(const uint32_t *a, size_t la, const uint32_t *b, size_t lb) {
	size_t i;

	while(la && a[la - 1] == 0) la--;
	while(lb && b[lb - 1] == 0) lb--;
	if(la != lb) return la < lb ? -1 : 1;
	for(i = la; i > 0; i--)
		if(a[i - 1] != b[i - 1]) return a[i - 1] < b[i - 1] ? -1 : 1;
	return 0;
}

/*
 * The order of a binary value and a decimal one that the exact comparison
 * above does not take (a decimal exponent beyond REAL__EXACT_MAX, a shift
 * beyond a million bits, a mantissa of millions of octets): the logarithms
 * of both, evaluated with rigorous bounds in fixed point numbers of 256, 1024
 * and 2048 bits (the limit of the work: about 1e7 limb operations, whatever
 * the input). Only the leading 700 digits of the decimal number and the
 * leading 2100 bits of the binary one are read. Returns <0 or >0 as |bin|
 * is below or above the decimal number, or 2 if the numbers are closer in
 * size than the error of the last precision (they may be equal, which
 * decides nothing here). Unsigned numbers of REAL__FX_MAXT limbs at most,
 * little endian, with REAL__FX_NF limbs below the binary point at the
 * largest precision; ln x = 2 atanh((x - 1) / (x + 1)), 1 <= x < 2.
 */
#define	REAL__FX_MAXT	68
#define	REAL__FX_MAXNF	64

static void
REAL__fx_add(uint32_t *a, const uint32_t *b, size_t t) {
	uint64_t c = 0;
	size_t i;

	for(i = 0; i < t; i++) {
		c += (uint64_t)a[i] + b[i];
		a[i] = (uint32_t)(c & 0xFFFFFFFFu);
		c >>= 32;
	}
}

/* a - b for a >= b */
static void
REAL__fx_sub(uint32_t *a, const uint32_t *b, size_t t) {
	int64_t br = 0, v;
	size_t i;

	for(i = 0; i < t; i++) {
		v = (int64_t)a[i] - (int64_t)b[i] - br;
		if(v < 0) { v += (int64_t)4294967296u; br = 1; } else br = 0;
		a[i] = (uint32_t)v;
	}
}

static int
REAL__fx_cmp(const uint32_t *a, const uint32_t *b, size_t t) {
	size_t i;

	for(i = t; i > 0; i--)
		if(a[i - 1] != b[i - 1]) return a[i - 1] < b[i - 1] ? -1 : 1;
	return 0;
}

static int
REAL__fx_zero(const uint32_t *a, size_t t) {
	size_t i;

	for(i = 0; i < t; i++)
		if(a[i]) return 0;
	return 1;
}

static void
REAL__fx_divsmall(uint32_t *a, size_t t, uint32_t d) {
	uint64_t r = 0, cur;
	size_t i;

	if(d == 0) return;	/* never */
	for(i = t; i > 0; i--) {
		cur = (r << 32) | a[i - 1];
		a[i - 1] = (uint32_t)(cur / d);
		r = cur % d;
	}
}

static void
REAL__fx_shl1(uint32_t *a, size_t t) {
	uint32_t c = 0, n;
	size_t i;

	for(i = 0; i < t; i++) {
		n = a[i] >> 31;
		a[i] = (a[i] << 1) | c;
		c = n;
	}
}

/* acc += a x m, m an integer of 64 bits */
static void
REAL__fx_addmul(uint32_t *acc, const uint32_t *a, size_t t, uint64_t m) {
	int pass;
	size_t i;

	for(pass = 0; pass < 2; pass++) {
		uint32_t mm = pass ? (uint32_t)(m >> 32)
		                   : (uint32_t)(m & 0xFFFFFFFFu);
		uint64_t carry = 0, cur;
		if(!mm) continue;
		for(i = 0; i + (size_t)pass < t; i++) {
			cur = (uint64_t)a[i] * mm + acc[i + pass] + carry;
			acc[i + pass] = (uint32_t)(cur & 0xFFFFFFFFu);
			carry = cur >> 32;
		}
	}
}

/* c = a x b, the fixed point product (nf limbs below the point) */
static void
REAL__fx_mul(uint32_t *c, const uint32_t *a, const uint32_t *b, size_t t,
             size_t nf) {
	uint32_t p[2 * REAL__FX_MAXT];
	uint64_t carry, cur;
	size_t i, j;

	memset(p, 0, 2 * t * sizeof(p[0]));
	for(i = 0; i < t; i++) {
		if(!a[i]) continue;
		carry = 0;
		for(j = 0; j < t; j++) {
			cur = (uint64_t)a[i] * b[j] + p[i + j] + carry;
			p[i + j] = (uint32_t)(cur & 0xFFFFFFFFu);
			carry = cur >> 32;
		}
		p[i + t] = (uint32_t)carry;
	}
	for(i = 0; i < t; i++) c[i] = p[i + nf];
}

/* out = atanh(z) for z < 1/2 (a series; the error is a few ulps per term) */
static void
REAL__fx_atanh(uint32_t *out, const uint32_t *z, size_t t, size_t nf) {
	uint32_t z2[REAL__FX_MAXT], p[REAL__FX_MAXT], q[REAL__FX_MAXT];
	uint32_t k;

	memcpy(out, z, t * sizeof(out[0]));
	if(REAL__fx_zero(z, t)) return;
	REAL__fx_mul(z2, z, z, t, nf);
	memcpy(p, z, t * sizeof(p[0]));
	for(k = 1;; k++) {
		REAL__fx_mul(p, p, z2, t, nf);
		if(REAL__fx_zero(p, t)) break;
		memcpy(q, p, t * sizeof(q[0]));
		REAL__fx_divsmall(q, t, 2 * k + 1);
		REAL__fx_add(out, q, t);
	}
}

/* out = ln y = 2 atanh((y - 1) / (y + 1)) for 1 <= y < 2 */
static void
REAL__fx_ln(uint32_t *out, const uint32_t *y, size_t t, size_t nf) {
	uint32_t u[REAL__FX_MAXT], v[REAL__FX_MAXT], z[REAL__FX_MAXT];
	uint32_t one[REAL__FX_MAXT];
	size_t j;

	memset(one, 0, t * sizeof(one[0]));
	*(one + nf) = 1;
	memcpy(u, y, t * sizeof(u[0]));
	REAL__fx_sub(u, one, t);
	memcpy(v, y, t * sizeof(v[0]));
	REAL__fx_add(v, one, t);
	/* z = u / v bit by bit (u < v) */
	memset(z, 0, t * sizeof(z[0]));
	for(j = 1; j <= nf * 32; j++) {
		REAL__fx_shl1(u, t);
		if(REAL__fx_cmp(u, v, t) >= 0) {
			size_t bit = nf * 32 - j;
			REAL__fx_sub(u, v, t);
			z[bit >> 5] |= (uint32_t)1 << (bit & 31);
		}
	}
	REAL__fx_atanh(out, z, t, nf);
	REAL__fx_shl1(out, t);
}

static void
REAL__fx_setbit(uint32_t *a, size_t t, int64_t pos) {
	if(pos >= 0 && (size_t)pos < t * 32)
		a[(size_t)pos >> 5] |= (uint32_t)1 << ((size_t)pos & 31);
}

/* acc += coefficient c (signed) x v: into pos for c >= 0, else into neg */
static void
REAL__fx_term(uint32_t *pos, uint32_t *neg, const uint32_t *v, size_t t,
              int64_t c) {
	if(c >= 0) REAL__fx_addmul(pos, v, t, (uint64_t)c);
	else REAL__fx_addmul(neg, v, t, (uint64_t)(-(c + 1)) + 1u);
}

static int
REAL__cmp_bin_dec_prec(const REAL_t *bin, const char *digits, int nd,
                       const char *ex) {
	static const size_t levels[3] = { 8, 32, REAL__FX_MAXNF };
	int neg, lead = 0, lv, K, bl, i, r = 2;
	int64_t msb, xe, q, c2, cL;
	const uint8_t *np;
	size_t nl, nf, t, k, l;
	uint32_t ln2[REAL__FX_MAXT], l125[REAL__FX_MAXT];
	uint32_t yb[REAL__FX_MAXT], yd[REAL__FX_MAXT];
	uint32_t lyb[REAL__FX_MAXT], lyd[REAL__FX_MAXT];
	uint32_t pos[REAL__FX_MAXT], ngv[REAL__FX_MAXT], eps[REAL__FX_MAXT];
	uint32_t z[REAL__FX_MAXT], dk[REAL__FX_MAXT + 12];
	uint64_t es;

	if(nd < 1 || !REAL__binary_parts(bin, &neg, &msb, &np, &nl, &lead)
	   || !REAL__ex_i64(ex, &xe))
		return 2;
	if(xe > ((int64_t)1 << 61) || xe < -((int64_t)1 << 61)
	   || msb > ((int64_t)1 << 61) || msb < -((int64_t)1 << 61))
		return 2;

	for(lv = 0; lv < 3 && r == 2; lv++) {
		int cmp, dn;
		nf = levels[lv];
		t = nf + 4;
		/* the leading digits of the decimal number, as an integer */
		K = (int)(nf * 32 * 30103 / 100000) + 12;
		if(K > nd) K = nd;
		memset(dk, 0, sizeof(dk));
		for(i = 0, l = 0; i < K;) {
			uint32_t chunk = 0, mul = 1;
			int j;
			for(j = 0; j < 9 && i < K; j++, i++) {
				chunk = chunk * 10 + (uint32_t)(digits[i] - '0');
				mul *= 10;
			}
			l = REAL__big_muladd(dk, l, mul, chunk);
		}
		while(l && dk[l - 1] == 0) l--;
		if(!l) return 2;
		bl = 0;
		for(k = 0; k < 32 && (dk[l - 1] >> k); k++) bl++;
		bl += (int)(l - 1) * 32;
		/* y of the decimal number and y of the binary one, in [1, 2) */
		memset(yd, 0, sizeof(yd[0]) * t);
		for(i = 0; i < bl; i++)
			if((dk[i >> 5] >> (i & 31)) & 1)
				REAL__fx_setbit(yd, t,
				    (int64_t)(nf * 32) - (bl - 1) + i);
		memset(yb, 0, sizeof(yb[0]) * t);
		for(k = 0; k <= nf * 32; k++)
			if(REAL__bit(np, nl, lead, k))
				REAL__fx_setbit(yb, t, (int64_t)(nf * 32 - k));
		/* ln 2 = 2 atanh(1/3), ln 1.25 = 2 atanh(1/9) */
		memset(z, 0, sizeof(z[0]) * t);
		*(z + nf) = 1;
		REAL__fx_divsmall(z, t, 3);
		REAL__fx_atanh(ln2, z, t, nf);
		REAL__fx_shl1(ln2, t);
		memset(z, 0, sizeof(z[0]) * t);
		*(z + nf) = 1;
		REAL__fx_divsmall(z, t, 9);
		REAL__fx_atanh(l125, z, t, nf);
		REAL__fx_shl1(l125, t);
		REAL__fx_ln(lyb, yb, t, nf);
		REAL__fx_ln(lyd, yd, t, nf);
		/* ln|bin| - ln dec = c2 ln 2 + cL ln 1.25 + ln yb - ln yd */
		q = xe - (int64_t)K + 1;
		c2 = msb - ((int64_t)bl - 1) - 3 * q;
		cL = -q;
		memset(pos, 0, sizeof(pos[0]) * t);
		memset(ngv, 0, sizeof(ngv[0]) * t);
		REAL__fx_term(pos, ngv, ln2, t, c2);
		REAL__fx_term(pos, ngv, l125, t, cL);
		REAL__fx_add(pos, lyb, t);
		REAL__fx_add(ngv, lyd, t);
		/* the error: 2^14 ulps per logarithm and coefficient */
		es = (uint64_t)(c2 < 0 ? -c2 : c2) + (uint64_t)(cL < 0 ? -cL : cL)
		     + 8;
		memset(eps, 0, sizeof(eps[0]) * t);
		eps[0] = (uint32_t)(es & 0xFFFFFFFFu);
		eps[1] = (uint32_t)(es >> 32);
		for(dn = 0; dn < 14; dn++) REAL__fx_shl1(eps, t);
		cmp = REAL__fx_cmp(pos, ngv, t);
		if(cmp >= 0) REAL__fx_sub(pos, ngv, t);
		else REAL__fx_sub(ngv, pos, t);
		if(REAL__fx_cmp(cmp >= 0 ? pos : ngv, eps, t) > 0)
			r = cmp >= 0 ? 1 : -1;
	}
	return r;
}

/*
 * |bin| and the decimal number digits[0..nd) x 10^(ex - nd + 1) are one
 * number? N x 2^E = D x 10^k with N = mo x 2^s and D = do x 2^t (mo, do odd)
 * is mo x 2^(E+s) = do x 5^k x 2^(t+k): equal exponents of 2 and, for k >= 0,
 * mo = do x 5^k (for k < 0: mo x 5^-k = do). 5^|k| must fit in the bits of mo
 * (k >= 0) or of do (k < 0), so |k| is at most four times the octets of N or
 * twice the digits of D: no number of the input's size is out of reach, and
 * the work is that of the input (quadratic at the worst). 0 if they are not
 * the same number (also out of memory).
 */
static size_t
REAL__octets_to_limbs(const uint8_t *np, size_t nl, uint32_t *L) {
	size_t i, n;

	for(i = 0; i < nl; i++) {
		size_t k = nl - 1 - i;
		L[k >> 2] |= (uint32_t)np[i] << (8 * (k & 3));
	}
	n = (nl + 3) / 4;
	while(n && !L[n - 1]) n--;
	return n;
}

/* shifts the zero bits at the low end of a (not zero) out; their number */
static size_t
REAL__big_strip2(uint32_t *a, size_t *len) {
	size_t w = 0, i, n = *len;
	unsigned int rem;

	while(w < n && a[w] == 0) w++;
	if(w == n) return 0;
	for(rem = 0; !((a[w] >> rem) & 1); rem++) ;
	for(i = 0; i + w < n; i++) {
		uint32_t lo = a[i + w] >> rem;
		uint32_t hi = (rem && i + w + 1 < n) ? a[i + w + 1] << (32 - rem) : 0;
		a[i] = lo | hi;
	}
	for(; i < n; i++) a[i] = 0;
	while(n && !a[n - 1]) n--;
	*len = n;
	return w * 32 + rem;
}

static int
REAL__eq_bin_dec(const REAL_t *bin, const char *digits, int nd, int64_t xe) {
	size_t nl, lenl, lenr, i, sl, tl, capl, capr;
	int64_t k, E, A, msb;
	uint32_t *L = NULL, *R = NULL;
	const uint8_t *np;
	int eq = 0, neg, lead = 0;

	if(nd < 1 || !REAL__binary_parts(bin, &neg, &msb, &np, &nl, &lead))
		return 0;
	k = xe - ((int64_t)nd - 1);
	if(k >= 0 ? k > (int64_t)nl * 4 + 2 : -k > (int64_t)nd * 2 + 2) return 0;
	E = msb - ((int64_t)nl * 8 - lead - 1);
	capl = nl / 4 + 3 + (k < 0 ? (size_t)(-k) * 3 / 32 + 2 : 0);
	capr = (size_t)nd / 9 + 3 + (k >= 0 ? (size_t)k * 3 / 32 + 2 : 0);
	L = CALLOC(capl, sizeof(uint32_t));
	R = CALLOC(capr, sizeof(uint32_t));
	if(!L || !R) goto done;
	lenl = REAL__octets_to_limbs(np, nl, L);
	lenr = 0;
	for(i = 0; i < (size_t)nd; ) {
		uint32_t chunk = 0, mul = 1;
		int j;
		for(j = 0; j < 9 && i < (size_t)nd; j++, i++) {
			chunk = chunk * 10 + (uint32_t)(digits[i] - '0');
			mul *= 10;
		}
		lenr = REAL__big_muladd(R, lenr, mul, chunk);
	}
	if(!lenl || !lenr) goto done;
	sl = REAL__big_strip2(L, &lenl);
	tl = REAL__big_strip2(R, &lenr);
	A = E + (int64_t)sl;
	if(A != (int64_t)tl + k) goto done;
	if(k >= 0) lenr = REAL__big_mul5pow(R, lenr, k);
	else lenl = REAL__big_mul5pow(L, lenl, -k);
	eq = REAL__big_cmp(L, lenl, R, lenr) == 0;
done:
	if(L) FREEMEM(L);
	if(R) FREEMEM(R);
	return eq;
}


/*
 * The binary value bin against the decimal number digits[0..nd) x 10^(ex -
 * nd + 1), both unsigned: <0, 0, >0 as |bin| is below, equal to or above
 * it, or 2 if the sizes are beyond the cap (see above) and the logarithms do
 * not tell them apart.
 */
static int
REAL__cmp_bin_dec_mag(const REAL_t *bin, const char *digits, int nd,
                      const char *ex) {
	int neg, lead = 0, r = 2;
	int64_t msb, E, X, s;
	const uint8_t *np;
	size_t nl, i, capl, capr, lenl, lenr, k;
	double lb, ld, margin;
	uint32_t *L = NULL, *R = NULL, *T = NULL;

	if(!REAL__binary_parts(bin, &neg, &msb, &np, &nl, &lead)) return 2;
	/* A rigorous estimate first: 2^msb <= |bin| < 2^(msb+1), 10^ex <= dec < 10^(ex+1) */
	lb = (double)msb * 0.30102999566398120;
	ld = strtod(ex, NULL);
	if(ld - ld != 0.0) return ex[0] == '-' ? 1 : -1;
	margin = 1.0 + 1e-13 * (fabs(lb) + fabs(ld));
	if(lb > ld + 1.0 + margin) return 1;
	if(lb + 0.31 + margin < ld) return -1;
	/* close: exactly */
	{
		int64_t xe;
		if(!REAL__ex_i64(ex, &xe)) return 2;
		X = xe - ((int64_t)nd - 1);
	}
	if(X > REAL__EXACT_MAX || X < -REAL__EXACT_MAX || nd > REAL__EXACT_MAX
	   || nl > 1000000)
		goto beyond;
	E = msb - ((int64_t)nl * 8 - lead - 1);
	if(E > 4 * REAL__EXACT_MAX || E < -4 * REAL__EXACT_MAX)
		goto beyond;
	s = E - X;
	if(s > 1000000 || s < -1000000)
		goto beyond;
	capl = (nl + 3) / 4 + (size_t)(s > 0 ? s : 0) / 32
	       + (size_t)(X < 0 ? -X : 0) * 3 / 32 + 8;
	capr = (size_t)nd / 9 + 2 + (size_t)(X > 0 ? X : 0) * 3 / 32
	       + (size_t)(s < 0 ? -s : 0) / 32 + 8;
	L = (uint32_t *)CALLOC(capl + capr, sizeof(uint32_t));
	T = (uint32_t *)CALLOC(capl + capr, sizeof(uint32_t));
	if(!L || !T) goto done;
	R = L + capl;
	/* N: big-endian octets to limbs */
	lenl = 0;
	for(i = 0; i < nl; i++)
		lenl = REAL__big_muladd(L, lenl, 256, np[i]);
	/* D */
	lenr = 0;
	for(k = 0; k < (size_t)nd;) {
		uint32_t chunk = 0, mul = 1;
		size_t j;
		for(j = 0; j < 9 && k < (size_t)nd; j++, k++) {
			chunk = chunk * 10 + (uint32_t)(digits[k] - '0');
			mul *= 10;
		}
		lenr = REAL__big_muladd(R, lenr, mul, chunk);
	}
	if(X < 0) lenl = REAL__big_mul5pow(L, lenl, -X);
	else lenr = REAL__big_mul5pow(R, lenr, X);
	if(s > 0) {
		/* the scaled copy needs more room than L has: T is that large */
		lenl = REAL__big_shl(L, lenl, s, T);
		r = REAL__big_cmp(T, lenl, R, lenr);
	} else if(s < 0) {
		lenr = REAL__big_shl(R, lenr, -s, T);
		r = REAL__big_cmp(L, lenl, T, lenr);
	} else {
		r = REAL__big_cmp(L, lenl, R, lenr);
	}
done:
	if(L) FREEMEM(L);
	if(T) FREEMEM(T);
	return r;
beyond:
	/* beyond the caps of the exact comparison: equal numbers first, exactly */
	{
		int64_t xe1 = 0;
		if(REAL__ex_i64(ex, &xe1) && REAL__eq_bin_dec(bin, digits, nd, xe1))
			return 0;
	}
	return REAL__cmp_bin_dec_prec(bin, digits, nd, ex);
}

/*
 * The base 10 value dec against the base 2 value bin (both beyond a double
 * on one side of it, so of one sign when asked with neg): <0, 0, >0 as dec
 * is below, equal to or above bin, equal numbers putting the base 10 value
 * below (X.680 21.3 NOTE); 2 if not decided (see REAL__cmp_bin_dec_mag()).
 */
static int
REAL__cmp_dec_bin(const REAL_t *dec, const REAL_t *bin) {
	char *digits, *ex = NULL;
	int nd = 0, neg = 0, r = 2;

	digits = REAL__dec_alloc(dec->size, &ex);
	if(!digits) return 2;
	if(REAL__decimal_parse(dec->buf + 1, dec->size - 1, digits, &nd, ex,
	                       &neg) == 0) {
		r = REAL__cmp_bin_dec_mag(bin, digits, nd, ex);
		if(r != 2) {
			/* r: |bin| against |dec| */
			if(!neg) r = r < 0 ? 1 : -1;	/* ties: dec below */
			else r = r > 0 ? 1 : -1;
			/* positive: dec above bin iff |bin| < |dec|;
			 * negative: dec above bin iff |dec| < |bin| (r > 0) */
		}
	}
	FREEMEM(digits);
	return r;
}

/*
 * The place of a value among the numbers (X.680 51.4.2 NOTE): the double it
 * is, and when a decimal value is beyond the range of a double, the nearest
 * double (or zero for a tiny one) with *adj telling that the value is
 * above (+1) or below (-1) it. Returns 0 if st holds no REAL.
 */
static int
REAL__place(const REAL_t *st, double *d, int *adj, int *dec) {
	*adj = 0;
	*dec = REAL__is_decimal_value(st);
	if(!asn_REAL2double(st, d)) return 1;
	if(errno != ERANGE) return 0;
	if(!*dec) {
		/* a base 2 value beyond a double (X.690 8.5.7: any exponent) */
		int over;
		if(!st->buf || st->size < 2 || !(st->buf[0] & 0x80)) return 0;
		over = REAL__binary_is_large(st);
		*d = over ? DBL_MAX : 0.0;
		if(st->buf[0] & 0x40) *d = -*d;
		*adj = (st->buf[0] & 0x40) ? -1 : 1;
		return 1;
	}
	{
		char *digits, *ex = NULL;
		int nd = 0, neg = 0, large;

		digits = REAL__dec_alloc(st->size, &ex);
		if(!digits) return 0;
		REAL__decimal_parse(st->buf + 1, st->size - 1, digits, &nd,
		                    ex, &neg);
		large = ex[0] != '-' && ex[0] != '0';
		FREEMEM(digits);
		if(large) *d = neg ? -DBL_MAX : DBL_MAX;
		else *d = 0.0;
		*adj = neg ? -1 : 1;
	}
	return 1;
}

/* The digits of two base 10 values: <0, 0, >0 as a is below, equal, above b. */
static int
REAL__cmp_digits(const REAL_t *a, const REAL_t *b) {
	char *da, *db, *ea = NULL, *eb = NULL;
	int na = 0, nb = 0, sa = 0, sb = 0, r = 0, k, ec;

	da = REAL__dec_alloc(a->size, &ea);
	db = REAL__dec_alloc(b->size, &eb);
	if(da && db) {
		REAL__decimal_parse(a->buf + 1, a->size - 1, da, &na, ea, &sa);
		REAL__decimal_parse(b->buf + 1, b->size - 1, db, &nb, eb, &sb);
		if(sa != sb) {
			r = sa ? -1 : 1;
		} else {
			ec = REAL__ex_cmp(ea, eb);
			if(ec != 0) {
				r = ec;
			} else {
				for(k = 0; k < na && k < nb && da[k] == db[k]; k++) ;
				if(k < na && k < nb) r = da[k] < db[k] ? -1 : 1;
				else r = na == nb ? 0 : (na < nb ? -1 : 1);
			}
			if(sa) r = -r;
		}
	}
	if(da) FREEMEM(da);
	if(db) FREEMEM(db);
	return r;
}

/*
 * Compare two values. Two base 10 values are compared by their digits, so
 * values that differ below the precision of a double, or are beyond its
 * range, are two values; a base 10 value and a base 2 value of one number
 * are two abstract values (X.680 21.3 NOTE) and never compare equal: the
 * base 10 one is the smaller (the order of the numbers is that of the
 * doubles then, which is approximate for a base 10 value with more digits
 * than a double holds). Plus and minus zero compare equal as before.
 */
int
REAL_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
             const void *bptr) {
    const REAL_t *a = aptr;
    const REAL_t *b = bptr;

    (void)td;

    if(a && b) {
        double adbl = 0.0, bdbl = 0.0;
        int adj_a, adj_b, dec_a, dec_b;
        int ra, rb;
        ra = REAL__place(a, &adbl, &adj_a, &dec_a);
        rb = REAL__place(b, &bdbl, &adj_b, &dec_b);
        if(ra && rb) {
            if(dec_a && dec_b)
                return REAL__cmp_digits(a, b);
            if(!dec_a && !dec_b && a->buf && b->buf && a->size && b->size
               && (a->buf[0] & 0x80) && (b->buf[0] & 0x80)) {
                /* two binary values: by their bits, not by their doubles */
                int r = REAL__cmp_binary(a, b);
                if(r != 2) return r;
            }
            if(dec_a != dec_b && adj_a && adj_a == adj_b && adbl == bdbl) {
                /* a decimal and a binary value beyond a double, one side: exactly */
                int r = dec_a ? REAL__cmp_dec_bin(a, b)
                              : REAL__cmp_dec_bin(b, a);
                if(r != 2) return dec_a ? r : -r;
            }
            /* NaN is above all values (X.680 51.4.2 NOTE) */
            if(asn_isnan(adbl)) {
                if(asn_isnan(bdbl)) {
                    return 0;
                } else {
                    return 1;
                }
            } else if(asn_isnan(bdbl)) {
                return -1;
            }
            /* Value comparison. */
            if(adbl < bdbl) {
                return -1;
            } else if(adbl > bdbl) {
                return 1;
            } else if(adj_a != adj_b) {
                return adj_a < adj_b ? -1 : 1;
            } else if(dec_a != dec_b) {
                return dec_a ? -1 : 1;
            } else if(adbl == 0.0 && bdbl == 0.0) {
                /* Minus zero is below plus zero (X.680 21.3 NOTE) */
                int na = copysign(1.0, adbl) < 0.0;
                int nb = copysign(1.0, bdbl) < 0.0;
                return na == nb ? 0 : (na ? -1 : 1);
            } else {
                return 0;
            }
        } else if(!ra) {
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

/*
 * The nearest double of a value: what asn_REAL2double() gives, and for a
 * finite value beyond the range of a double (a base 10 value, 1E400 or
 * 1E-400) the largest, or the smallest non-zero double of its sign, so that
 * it still lies above or below every number written as a double (a base 2
 * value beyond a double likewise, by its size and sign). Returns 0 if st holds
 * no REAL, else 1.
 */
int
asn_REAL_nearest_double(const REAL_t *st, double *d) {
	double v;
	int adj, dec;

	if(!REAL__place(st, &v, &adj, &dec)) return 0;
	if(adj) {
		if(v == 0.0)
			v = adj < 0 ? -4.9406564584124654e-324 : 4.9406564584124654e-324;
	}
	*d = v;
	return 1;
}

/*
 * A binary value beyond a double against a literal (see
 * asn_REAL_cmp_literal()). Such a value is above every positive number a
 * double writes and below every negative one when it is large, and between
 * zero and the least double when it is tiny. A literal that a double does
 * not hold either is ordered by its decimal exponent and leading digits
 * against the binary exponent and leading bits, in doubles of the
 * logarithms (a tie within 1e-9 decades is a base 2 value above, as
 * REAL_compare() puts it). Returns 2 if st is not such a value.
 */
static int
REAL__cmp_literal_binary(const REAL_t *st, const char *text) {
	double v, lit = strtod(text, NULL), lsm, lst, m;
	int adj, dec, neg, lead = 0, i, lneg, nd = 0, lg;
	int64_t msb;
	const uint8_t *np;
	size_t nl;
	char *digits, *ex10 = NULL;
	double e10;
	int litbeyond;

	if(!REAL__place(st, &v, &adj, &dec) || !adj || dec) return 2;
	neg = adj < 0;
	lneg = text[0] == '-';
	litbeyond = (lit - lit != 0.0)
	            || (lit == 0.0 && REAL__text_has_nonzero_digit(text));
	if(!litbeyond) {
		if(lit == 0.0) return neg ? -1 : 1;
		if(neg != (lit < 0.0)) return neg ? -1 : 1;
		/* one sign: a large value is farther from zero than lit, a tiny one nearer */
		return (v == 0.0) == neg ? 1 : -1;
	}
	if(neg != lneg) return neg ? -1 : 1;
	{
		/* both beyond a double, one sign: exactly (a tie: the base 2 value is above) */
		char *dg, *ex = NULL;
		int nn = 0, ng = 0, rr = 2;
		dg = REAL__dec_alloc(strlen(text) + 1, &ex);
		if(dg) {
			if(REAL__decimal_parse((const uint8_t *)text, strlen(text), dg,
			                       &nn, ex, &ng) == 0)
				rr = REAL__cmp_bin_dec_mag(st, dg, nn, ex);
			FREEMEM(dg);
		}
		if(rr != 2) {
			if(!neg) return rr >= 0 ? 1 : -1;
			return rr > 0 ? -1 : 1;
		}
	}
	if(!REAL__binary_parts(st, &lg, &msb, &np, &nl, &lead)) return 2;
	m = 0.0;
	for(i = 0; i < 53; i++)
		m = m * 2.0 + REAL__bit(np, nl, lead, (size_t)i);
	lst = (double)msb * 0.30102999566398120 + log10(m / 4503599627370496.0);
	digits = REAL__dec_alloc(strlen(text) + 1, &ex10);
	if(!digits) return 2;
	{
		int ng = 0, ret;
		ret = REAL__decimal_parse((const uint8_t *)text, strlen(text), digits,
		                          &nd, ex10, &ng);
		if(ret != 0) { FREEMEM(digits); return 2; }
		e10 = strtod(ex10, NULL);
	}
	for(m = 0.0, i = 0; i < 15 && i < nd; i++)
		m = m * 10.0 + (digits[i] - '0');
	for(; i < 15; i++) m *= 10.0;
	FREEMEM(digits);
	lsm = e10 + log10(m / 100000000000000.0);
	i = (lst > lsm + 1e-9) ? 1 : (lst < lsm - 1e-9) ? -1 : 1;
	return neg ? -i : i;
}

/*
 * Compares a value with the finite non-zero number that text writes (a
 * realnumber, with a minus sign or without): <0, 0, >0 as st is below, equal
 * to or above it. A base 10 value is compared by its digits (no double is
 * involved, so numbers beyond the range or the precision of a double are
 * ordered); any other value through its double (X.680 51.4.2 NOTE).
 */
int
asn_REAL_cmp_literal(const REAL_t *st, const char *text) {
	double d;

	if(!st || !text) return 1;
	if(REAL__is_decimal_value(st)) {
		REAL_t lit;
		memset(&lit, 0, sizeof(lit));
		if(asn_REAL_set_decimal(&lit, text, strlen(text)) == 0
		   && lit.size >= 2) {
			int r = REAL__cmp_digits(st, &lit);
			FREEMEM(lit.buf);
			return r;
		}
		if(lit.buf) FREEMEM(lit.buf);
	}
	if(!asn_REAL_nearest_double(st, &d)) return 1;
	{
		int r = REAL__cmp_literal_binary(st, text);
		if(r != 2) return r;
	}
	return asn_REAL_cmp_double(d, 1, strtod(text, NULL));
}

/*
 * Compares a value with the base 2 number whose content octets (X.690 8.5.7,
 * a binary encoding) are given: <0, 0, >0 as st is below, equal to or above
 * it in the order of the numbers (X.680 51.4.2 NOTE). A base 2 value and a
 * base 10 value are compared exactly, whatever their size (the work and the
 * memory are bounded as for REAL_compare()); any other value, and the
 * numbers whose order is not decided by the bounded exact comparison, through
 * the doubles that are next to them.
 */
static int
REAL__cmp_base2(const REAL_t *st, const REAL_t *litp) {
	const REAL_t lit = *litp;
	const char *octets = (const char *)lit.buf;
	double d, ld;

	if(st->buf && st->size > 1) {
		if(st->buf[0] & 0x80) {
			int r = REAL__cmp_binary(st, &lit);
			if(r != 2) return r;
		} else if(REAL__is_decimal_value(st)) {
			char *digits, *ex = NULL;
			int nd = 0, neg = 0, lneg = (octets[0] & 0x40) != 0, r = 2;

			digits = REAL__dec_alloc(st->size, &ex);
			if(digits) {
				if(REAL__decimal_parse(st->buf + 1, st->size - 1, digits,
				                       &nd, ex, &neg) == 0) {
					if(nd == 0) {
						r = lneg ? 1 : -1;	/* zero */
					} else if(neg != lneg) {
						r = neg ? -1 : 1;
					} else {
						/* |lit| against |st| */
						int m = REAL__cmp_bin_dec_mag(&lit, digits, nd, ex);
						if(m != 2)
							r = neg ? (m > 0 ? 1 : m < 0 ? -1 : 0)
							        : (m < 0 ? 1 : m > 0 ? -1 : 0);
					}
				}
				FREEMEM(digits);
			}
			if(r != 2) return r;
		}
	}
	if(!asn_REAL_nearest_double(st, &d)) return 1;
	if(!asn_REAL_nearest_double(&lit, &ld)) return 1;
	return asn_REAL_cmp_double(d, 1, ld);
}

int
asn_REAL_cmp_base2(const REAL_t *st, const char *octets, size_t n) {
	REAL_t lit;
	int r;

	if(!st || !octets || n < 2) return 1;
	memset(&lit, 0, sizeof(lit));
	lit.buf = (uint8_t *)MALLOC(n + 1);
	if(!lit.buf) return 1;
	memcpy(lit.buf, octets, n);
	ASN__NUL_TERMINATE(lit.buf, n);
	lit.size = n;
	r = REAL__cmp_base2(st, &lit);
	FREEMEM(lit.buf);
	return r;
}

asn_enc_rval_t
REAL_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
                enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
                void *app_key) {
	const REAL_t *st = (const REAL_t *)sptr;
	asn_enc_rval_t er = {0,0,0};
	double d;

	(void)ilevel;

	if(!st || !st->buf
	   || (!REAL__is_decimal_value(st) && asn_REAL2double(st, &d)
	       && !(st->size > 1 && (st->buf[0] & 0x80))))
		ASN__ENCODE_FAILED;

	er.encoded = REAL__dump_REAL(st, flags & XER_F_CANONICAL, cb, app_key);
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
 * Decode an XMLNumericRealValue with white-space around it: size octets and
 * a nul after them. A nul is written after the number.
 */
static enum xer_pbd_rval
REAL__xer_number(const asn_TYPE_descriptor_t *td, REAL_t *st, char *text,
                 size_t size) {
	char *vs = text, *ve = text + size, *endptr = 0;
	double value;

#define	REAL__XER_WS(c)	((c) == 0x20 || (c) == 0x09 || (c) == 0x0a || (c) == 0x0d)
	while(vs < ve && REAL__XER_WS(*vs)) vs++;
	while(ve > vs && REAL__XER_WS(ve[-1])) ve--;
#undef	REAL__XER_WS
	if(vs == ve || !REAL__is_xml_numeric_real(vs, ve))
		return XPBD_BROKEN_ENCODING;
	*ve = 0;

	value = strtod(vs, &endptr);
	if(endptr == vs) return XPBD_BROKEN_ENCODING;
	/*
	 * X.680 21.8: if the type is constrained to base 2, the realnumber is
	 * the base 2 value of the number, or the nearest one where there is no
	 * exact base 2 value (a "locally-defined precision"). PLUS-INFINITY,
	 * MINUS-INFINITY and minus zero are values distinct from every number,
	 * so a number that does not fit a double (1E400, or a nonzero one that
	 * underflows to zero) is refused then, as it has no base 2 value.
	 */
	if(td && td->encoding_constraints.jer_constraints
	   && (td->encoding_constraints.jer_constraints->flags
	       & ASN_JER_REAL_BASE2_ONLY)) {
		if(!asn_isfinite(value)
		   || (value == 0.0 && REAL__text_has_nonzero_digit(vs)))
			return XPBD_BROKEN_ENCODING;
		return asn_double2REAL(st, value) ? XPBD_SYSTEM_FAILURE
		                                  : XPBD_BODY_CONSUMED;
	}

	/*
	 * X.680 21.8: a realnumber (and "-" realnumber) is the base 10 value,
	 * or plus zero (minus zero), so it is kept as the decimal digits that
	 * were written (X.690 8.5.8, 11.3.2), not as the nearest binary number,
	 * also when they are beyond the range of a double.
	 */
	return asn_REAL_set_decimal(st, vs, strlen(vs)) ? XPBD_SYSTEM_FAILURE
	                                                : XPBD_BODY_CONSUMED;
}

/*
 * Decode the chunk of XML text encoding REAL.
 */
static enum xer_pbd_rval
REAL__xer_body_decode(const asn_TYPE_descriptor_t *td, void *sptr,
                      const void *chunk_buf, size_t chunk_size) {
    REAL_t *st = (REAL_t *)sptr;
	const char *xerdata = (const char *)chunk_buf;
	enum xer_pbd_rval ret;
	char *b;

	(void)td;

	if(!chunk_size) return XPBD_BROKEN_ENCODING;

	/*
	 * Decode an XMLSpecialRealValue: <MINUS-INFINITY>, etc.
	 */
	if(xerdata[0] == 0x3c /* '<' */) {
		size_t i;
		size_t len = chunk_size;

		/* "<NOT-A-NUMBER />": white-space before "/>" (X.680 12.1.4) */
		if(len > 2 && xerdata[len - 2] == '/') {
			len -= 2;
			while(len && xer_whitespace_span(xerdata + len - 1, 1)) len--;
		}
		for(i = 0; i < sizeof(specialRealValue)
				/ sizeof(specialRealValue[0]); i++) {
			struct specialRealValue_s *srv = &specialRealValue[i];
			double dv;

			if(len == chunk_size || srv->length != len + 2
			|| memcmp(srv->string, chunk_buf, len)
			|| xerdata[chunk_size - 1] != '>')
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
	ASN__NUL_TERMINATE(b, chunk_size);	/* nul-terminate */

	ret = REAL__xer_number(td, st, b, chunk_size);
	FREEMEM(b);
	return ret;
}

/*
 * A decoder given asn_xer_mark_base_ctx (xer_decoder.h, private to the
 * generated tables of identifiers, never set by a user path) reads a number
 * written as "<text>~b2<hex>" as the base 2 value whose content octets (X.690
 * 8.5.7) are the hex digits. The table of a composite identifier holds its
 * XER text so, as X.680 21.8 gives a realnumber the base 10 value only and
 * the base 2 value (21.3 NOTE) has no XER text of its own.
 */
static int
REAL__hex_digit(int c) {
	if(c >= '0' && c <= '9') return c - '0';
	if(c >= 'a' && c <= 'f') return c - 'a' + 10;
	if(c >= 'A' && c <= 'F') return c - 'A' + 10;
	return -1;
}

static enum xer_pbd_rval
REAL__xer_body_decode_marked(const asn_TYPE_descriptor_t *td, void *sptr,
                             const void *chunk_buf, size_t chunk_size) {
	REAL_t *st = (REAL_t *)sptr;
	const char *s = (const char *)chunk_buf;
	size_t i, n, len;
	uint8_t *b;
	double d;

	for(i = 0; i + 3 <= chunk_size; i++)
		if(s[i] == '~' && s[i + 1] == 'b' && s[i + 2] == '2') break;
	if(i + 3 > chunk_size)
		return REAL__xer_body_decode(td, sptr, chunk_buf, chunk_size);

	n = chunk_size - i - 3;
	if(i == 0 || n < 6 || (n & 1)) return XPBD_BROKEN_ENCODING;
	len = n / 2;
	b = (uint8_t *)MALLOC(len + 1);
	if(!b) return XPBD_SYSTEM_FAILURE;
	for(n = 0; n < len; n++) {
		int h = REAL__hex_digit(s[i + 3 + 2 * n]);
		int l = REAL__hex_digit(s[i + 4 + 2 * n]);
		if(h < 0 || l < 0) {
			FREEMEM(b);
			return XPBD_BROKEN_ENCODING;
		}
		b[n] = (uint8_t)(h * 16 + l);
	}
	ASN__NUL_TERMINATE(b, len);
	if((b[0] & 0xC0) < 0x80) {	/* not a binary encoding */
		FREEMEM(b);
		return XPBD_BROKEN_ENCODING;
	}
	if(st->buf) FREEMEM(st->buf);
	st->buf = b;
	st->size = len;
	if(!asn_REAL_nearest_double(st, &d)) return XPBD_BROKEN_ENCODING;
	return XPBD_BODY_CONSUMED;
}

asn_dec_rval_t
REAL_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td, void **sptr,
                const char *opt_mname, const void *buf_ptr, size_t size) {
    return xer_decode_primitive(opt_codec_ctx, td,
		sptr, sizeof(REAL_t), opt_mname,
		buf_ptr, size,
		opt_codec_ctx == &asn_xer_mark_base_ctx
		    ? REAL__xer_body_decode_marked : REAL__xer_body_decode);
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

/*
 * As asn_REAL_wcomps_double(), the bases of the boxes that count are only
 * those in the mask (ASN_REAL_WC_BASE2, ASN_REAL_WC_BASE10).
 */
static int
REAL__wcomps_double(double d, int is_float, const asn_REAL_wcomps_t *set,
                    int mask) {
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
        int bases = b->bases & mask;

        if((bases & ASN_REAL_WC_BASE2) && !have2) {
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
        if((bases & ASN_REAL_WC_BASE10) && !have10) {
            char digits[24];
            int exp10, neg, n, k;
            n = REAL__shortest_digits(a, is_float, digits, &exp10, &neg);
            m10 = 0;
            for(k = 0; k < n && k < 18; k++)
                m10 = m10 * 10 + (digits[k] - '0');
            e10 = (asn_int_t)exp10 - (n - 1);
            have10 = 1;
        }
        if((bases & ASN_REAL_WC_BASE2)
           && REAL__wcomps_rep_ok(negative, m2, e2, 2, b))
            return 1;
        if((bases & ASN_REAL_WC_BASE10)
           && REAL__wcomps_rep_ok(negative, m10, e10, 10, b))
            return 1;
    }
    return 0;
}

int
asn_REAL_wcomps_double(double d, int is_float, const asn_REAL_wcomps_t *set) {
    return REAL__wcomps_double(d, is_float, set,
                               ASN_REAL_WC_BASE2 | ASN_REAL_WC_BASE10);
}

/*
 * A base 10 value, by its digits (never through a double, X.690 8.5.8): the
 * value M x 10^E with M the digits without trailing zeros, in a box that
 * admits base 10. A mantissa of more than 18 digits has no 64-bit
 * representation, as in REAL__wcomps_rep_ok().
 */
static int
REAL__wcomps_decimal(const REAL_t *st, const asn_REAL_wcomps_t *set) {
    char *digits, *ex = NULL;
    int nd = 0, neg = 0, ret, i, k, ok = 0;
    asn_int_t m = 0, e;
    int64_t e64;

    digits = REAL__dec_alloc(st->size, &ex);
    if(!digits) return 0;
    ret = REAL__decimal_parse(st->buf + 1, st->size - 1, digits, &nd, ex,
                              &neg);
    if(ret) {
        FREEMEM(digits);
        return 0;
    }
    REAL__ex_add(ex, -((int64_t)nd - 1));
    /* an exponent beyond 18 digits is beyond every bound that is held */
    if(REAL__ex_i64(ex, &e64)) e = (asn_int_t)e64;
    else e = ex[0] == '-' ? -INT64_C(1000000000000000000) * 9
                          : INT64_C(1000000000000000000) * 9;
    for(k = 0; k < nd && k < 18; k++)
        m = m * 10 + (digits[k] - '0');
    FREEMEM(digits);
    for(i = 0; i < set->n_boxes && !ok; i++) {
        const asn_REAL_wcomps_box_t *b = &set->boxes[i];
        if(!(b->bases & ASN_REAL_WC_BASE10)) continue;
        if(nd <= 18) {
            ok = REAL__wcomps_rep_ok(neg, m, e, 10, b);
        } else {
            asn_int_t hi = e;
            if(neg ? (b->bounded & ASN_REAL_WC_MANT_MIN)
                   : (b->bounded & ASN_REAL_WC_MANT_MAX))
                continue;
            if((b->bounded & ASN_REAL_WC_EXP_MAX) && hi > b->exp_max)
                hi = b->exp_max;
            ok = !(b->bounded & ASN_REAL_WC_EXP_MIN) || hi >= b->exp_min;
        }
    }
    return ok;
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
        int dneg = copysign(1.0, d) < 0.0, cneg = copysign(1.0, c) < 0.0;
        if(dneg != cneg) return dneg ? -1 : 1;
    }
    return 0;
}

int
asn_REAL_wcomps_REAL(const REAL_t *st, const asn_REAL_wcomps_t *set) {
    double d;
    /*
     * A base 10 value (a decimal encoding) is in the boxes that admit
     * base 10 and a base 2 value in those that admit base 2: they are two
     * values of one number (X.680 21.3 NOTE, 21.5 NOTE 2). Zero and the
     * special values have no base.
     */
    if(REAL__is_decimal_value(st)) return REAL__wcomps_decimal(st, set);
    if(asn_REAL2double(st, &d)) return 0;
    return REAL__wcomps_double(d, 0, set,
                               asn_REAL_is_base2(st)
                                   ? ASN_REAL_WC_BASE2
                                   : (ASN_REAL_WC_BASE2 | ASN_REAL_WC_BASE10));
}

/*
 * strtod() of an ISO 6093 number, whose decimal mark is a full stop, also
 * where the locale of the program has another one. *end_ok is 0 if the whole
 * text is not a number.
 */
static double
REAL__strtod_iso6093(const char *s, int *end_ok) {
	char *endptr = 0;
	double d = strtod(s, &endptr);

	if(*endptr == '.') {
		char radix[16];	/* "0", the radix of the locale, "5" */
		size_t head = (size_t)(endptr - s);
		size_t len, rlen;
		char *copy;

		snprintf(radix, sizeof(radix), "%.1f", 0.5);
		rlen = strlen(radix);
		if(rlen > 2) {
			rlen -= 2;
			len = strlen(s);
			copy = (char *)MALLOC(len + rlen);
			if(copy) {
				memcpy(copy, s, head);
				memcpy(copy + head, radix + 1, rlen);
				memcpy(copy + head + rlen, s + head + 1, len - head);
				d = strtod(copy, &endptr);
				*end_ok = (*endptr == '\0');
				FREEMEM(copy);
				return d;
			}
		}
	}
	*end_ok = (*endptr == '\0');
	return d;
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
		int end_ok;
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

		d = REAL__strtod_iso6093(source, &end_ok);
		if(!end_ok) {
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

	if(asn__buf_assign(&st->buf, buf, buflen)) return -1;
	st->size = buflen;

	return 0;
}

int CC_ATTR_NO_SANITIZE("float-cast-overflow")
asn_double2float(double d, float *outcome) {
    float f = (float)d;

    *outcome = f;

    if(asn_isfinite(d) == asn_isfinite(f)) {
        return 0;
    } else {
        return -1;
    }
}

#ifndef ASN_DISABLE_OER_SUPPORT

/*
 * Swap bytes from/to network, if local is little-endian.
 * Unused endianness sections are likely removed at compile phase.
 */
void
REAL__network_swap(size_t float_size, const void *srcp, uint8_t *dst) {
    const uint8_t *src = srcp;
    double test = -0.0;
    int float_big_endian = *(const char *)&test != 0;
    /* In lieu of static_assert(sizeof(double) == 8) */
    static const char sizeof_double_is_8_a[sizeof(double)-7] CC_NOTUSED;
    static const char sizeof_double_is_8_b[9-sizeof(double)] CC_NOTUSED;
    /* In lieu of static_assert(sizeof(sizeof) == 4) */
    static const char sizeof_float_is_4_a[sizeof(float)-3] CC_NOTUSED;
    static const char sizeof_float_is_4_b[5-sizeof(float)] CC_NOTUSED;

    switch(float_size) {
    case sizeof(double):
        assert(sizeof(double) == 8);
        if(float_big_endian) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = src[3];
            dst[4] = src[4];
            dst[5] = src[5];
            dst[6] = src[6];
            dst[7] = src[7];
        } else {
            dst[0] = src[7];
            dst[1] = src[6];
            dst[2] = src[5];
            dst[3] = src[4];
            dst[4] = src[3];
            dst[5] = src[2];
            dst[6] = src[1];
            dst[7] = src[0];
        }
        return;
    case sizeof(float):
        assert(sizeof(float) == 4);
        if(float_big_endian) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            dst[3] = src[3];
        } else {
            dst[0] = src[3];
            dst[1] = src[2];
            dst[2] = src[1];
            dst[3] = src[0];
        }
        return;
    }
}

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
        /*
         * A member that narrows a named unconstrained REAL is a REAL_t under
         * -fwide-types: X.696 12.2, 12.3 binary32 or binary64, for a value
         * that the format holds exactly. Base 10 values are outside the type.
         */
        uint8_t scratch[sizeof(double)];
        size_t wire_size = constraints->value.width;
        float f;
        double d;

        if((wire_size != sizeof(float) && wire_size != sizeof(double))
           || REAL__is_decimal_value(st) || asn_REAL2double(st, &d)
           || !REAL__binary_is_double(st))
            ASN__ENCODE_FAILED;
        if(wire_size == sizeof(float)) {
            /* beyond FLT_MAX the conversion is undefined */
            if(d - d == 0.0 && (d > FLT_MAX || d < -FLT_MAX))
                ASN__ENCODE_FAILED;
            f = (float)d;
            if(d == d && (double)f != d)
                ASN__ENCODE_FAILED;
            REAL__network_swap(wire_size, &f, scratch);
        } else {
            REAL__network_swap(wire_size, &d, scratch);
        }
        if(cb(scratch, wire_size, app_key) < 0)
            ASN__ENCODE_FAILED;
        er.encoded = wire_size;
        ASN__ENCODED_OK(er);
    }

    /* Encode a fake REAL, decimal contents in the canonical form (X.690 11.3.2) */
    {
        REAL_t tmp;
        const REAL_t *w = REAL__canonical(st, &tmp) ? &tmp : st;
        len_len = oer_serialize_length(w->size, cb, app_key);
        er.encoded = len_len + w->size;
        if(len_len < 0 || cb(w->buf, w->size, app_key) < 0) er.encoded = -1;
        if(w == &tmp) FREEMEM(tmp.buf);
        if(er.encoded == -1) ASN__ENCODE_FAILED;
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
    ssize_t len_len;
    size_t real_body_len;

    (void)opt_codec_ctx;

    if(!constraints) constraints = td->encoding_constraints.oer_constraints;
    if(constraints && constraints->value.width != 0) {
        /* X.696 12.2, 12.3, see REAL_encode_oer() */
        uint8_t scratch[sizeof(double)];
        size_t wire_size = constraints->value.width;
        float f;
        double d;

        if(wire_size != sizeof(float) && wire_size != sizeof(double))
            ASN__DECODE_FAILED;
        if(size < wire_size)
            ASN__DECODE_STARVED;
        REAL__network_swap(wire_size, ptr, scratch);
        if(wire_size == sizeof(float)) {
            memcpy(&f, scratch, sizeof(f));
            d = f;
        } else {
            memcpy(&d, scratch, sizeof(d));
        }
        if(!(st = *sptr)) {
            st = asn__struct_new(sptr, sizeof(REAL_t));
            if(!st) ASN__DECODE_FAILED;
        }
        if(asn_double2REAL(st, d))
            ASN__DECODE_FAILED;
        ok.consumed = wire_size;
        return ok;
    }

    len_len = oer_fetch_length(ptr, size, &real_body_len);
    if(len_len < 0) ASN__DECODE_FAILED;
    if(len_len == 0) ASN__DECODE_STARVED;

    ptr = (const char *)ptr + len_len;
    size -= len_len;

    if(real_body_len > size) ASN__DECODE_STARVED;

    if(!(st = *sptr)) {
        st = asn__struct_new(sptr, sizeof(REAL_t));
        if(!st) ASN__DECODE_FAILED;
    }

    if(asn__buf_assign(&st->buf, ptr, real_body_len)) ASN__DECODE_FAILED;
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
    REAL_t tmp;
    asn_enc_rval_t er;
    (void)constraints;	/* No PER visible constraints */
    /* X.691 15.2: the contents octets of CER and DER (X.690 11.3.2) */
    if(!REAL__canonical((const REAL_t *)sptr, &tmp))
        return OCTET_STRING_encode_uper(td, 0, sptr, po);
    er = OCTET_STRING_encode_uper(td, 0, &tmp, po);
    if(er.structure_ptr == &tmp) er.structure_ptr = sptr;
    FREEMEM(tmp.buf);
    return er;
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
	REAL_t tmp;
	asn_enc_rval_t er;
	(void)constraints;	/* No PER visible constraints */
	/* X.691 15.2: the contents octets of CER and DER (X.690 11.3.2) */
	if(!REAL__canonical((const REAL_t *)sptr, &tmp))
		return OCTET_STRING_encode_aper(td, 0, sptr, po);
	er = OCTET_STRING_encode_aper(td, 0, &tmp, po);
	if(er.structure_ptr == &tmp) er.structure_ptr = sptr;
	FREEMEM(tmp.buf);
	return er;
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

#ifdef  ASN_DISABLE_OER_SUPPORT
    (void)constraints;
#endif

    if(max_length == 0) return result_skipped;

    d = ASN__RANDOM_OF(values);

#ifndef ASN_DISABLE_OER_SUPPORT
    /* A type can be narrowed to the values of a float */
    {
        const asn_oer_constraints_t *oct =
            constraints && constraints->oer_constraints
                ? constraints->oer_constraints
                : td->encoding_constraints.oer_constraints;
        if(oct && oct->value.width == sizeof(float) && asn_isfinite(d)) {
            d = fabs(d) > FLT_MAX ? (d < 0 ? -FLT_MAX : FLT_MAX) : (float)d;
        }
    }
#endif

    if(*sptr) {
        st = *sptr;
    } else {
        st = (REAL_t*)asn__struct_new(sptr, sizeof(REAL_t));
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

