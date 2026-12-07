/*
 * X.690 8.5.7.4 d): bits 2 to 1 of the first contents octet are 11, the
 * second contents octet is the number X of octets of the exponent (an
 * unsigned binary number), and the third up to the (X plus 3)th contents
 * octets are the exponent, a two's complement binary number. The value of X
 * shall be at least one; the first nine bits of the transmitted exponent
 * shall not be all zeros or all ones. See 262-real-binary-exponent-octets-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <assert.h>

#include <asn_application.h>
#include <REAL.h>

#define MAXLEN (1 << 21)

static uint8_t buf[MAXLEN];
static size_t buflen;

/*
 * Format d): base 0..2 (2, 8, 16), scaling factor F, sign, X exponent
 * octets given by exp[], then the mantissa octets mant[].
 */
static void
fmtd(int base, int F, int sign, const uint8_t *exp, size_t X,
		const uint8_t *mant, size_t nmant) {
	buf[0] = 0x80 | (sign ? 0x40 : 0) | (base << 4) | (F << 2) | 3;
	buf[1] = (uint8_t)X;
	memcpy(buf + 2, exp, X);
	memset(buf + 2 + X, 0, nmant);
	if(mant) memcpy(buf + 2 + X, mant, nmant);
	buflen = 2 + X + nmant;
	assert(buflen <= MAXLEN);
}

/* Returns 0 and the value, or -1 and errno */
static int
decode(double *v, int *err) {
	REAL_t st;
	int ret;
	st.buf = buf;
	st.size = buflen;
	*v = 123.0;
	errno = 0;
	ret = asn_REAL2double(&st, v);
	*err = ret ? errno : 0;
	return ret;
}

static void
good(double expect, int lineno) {
	double v;
	int err;
	if(decode(&v, &err) != 0 || v != expect) {
		fprintf(stderr, "line %d: refused (errno %d) or %g, expected %g\n",
		    lineno, err, v, expect);
		exit(EXIT_FAILURE);
	}
}

static void
refused(int expect_errno, int lineno) {
	double v;
	int err;
	if(decode(&v, &err) == 0 || err != expect_errno) {
		fprintf(stderr, "line %d: read as %g (errno %d), expected "
		    "a refusal with errno %d\n", lineno, v, err, expect_errno);
		exit(EXIT_FAILURE);
	}
}

#define GOOD(e)	good((e), __LINE__)
#define REFUSED(n)	refused((n), __LINE__)

static void
check_example(void) {
	/* 83 01 01 03: N = 3, E = 1 (X = 1), 3 * 2^1 = 6 */
	static const uint8_t e1[] = { 0x01 };
	static const uint8_t m3[] = { 0x03 };
	fmtd(0, 0, 0, e1, 1, m3, 1);
	assert(buflen == 4 && buf[0] == 0x83);
	GOOD(6.0);
	buf[0] |= 0x40;
	GOOD(-6.0);
}

static void
check_X(void) {
	static const uint8_t m5[] = { 0x05 };
	static const uint8_t mm[] = { 0x01, 0x01 };	/* N = 257 */
	static const uint8_t mz[] = { 0x00 };
	/* X = 1 */
	static const uint8_t x1p[] = { 0x7f };
	static const uint8_t x1n[] = { 0x80 };
	/* X = 2: 0x0100 = 256, 0xff00 = -256, 0x0080 = 128, 0xff7f = -129 */
	static const uint8_t x2a[] = { 0x01, 0x00 };
	static const uint8_t x2b[] = { 0xff, 0x00 };
	static const uint8_t x2c[] = { 0x00, 0x80 };
	static const uint8_t x2d[] = { 0xff, 0x7f };
	/* X = 3: 0x000100 is excluded (nine zero bits); 0x010000 = 65536 */
	static const uint8_t x3a[] = { 0x01, 0x00, 0x00 };
	static const uint8_t x3b[] = { 0xfe, 0x00, 0x00 };	/* -131072 */
	static const uint8_t x3c[] = { 0x00, 0x80, 0x00 };	/* 32768 */
	static const uint8_t x3d[] = { 0xff, 0x7f, 0xff };	/* -32769 */
	/* X = 4 */
	static const uint8_t x4a[] = { 0x01, 0x00, 0x00, 0x00 };
	static const uint8_t x4b[] = { 0xfe, 0x00, 0x00, 0x00 };
	static const uint8_t x4c[] = { 0x00, 0x80, 0x00, 0x00 };
	static const uint8_t x4d[] = { 0xff, 0x7f, 0xff, 0xff };

	fmtd(0, 0, 0, x1p, 1, m5, 1);	/* 5 * 2^127 */
	GOOD(ldexp(5.0, 127));
	fmtd(0, 0, 0, x1n, 1, m5, 1);	/* 5 * 2^-128 */
	GOOD(ldexp(5.0, -128));
	/* X = 1 and 0 and -1: all of its eight bits equal, but there are no nine */
	{
		static const uint8_t z[] = { 0x00 }, o[] = { 0xff };
		fmtd(0, 0, 0, z, 1, m5, 1);
		GOOD(5.0);
		fmtd(0, 0, 0, o, 1, m5, 1);
		GOOD(2.5);
	}

	fmtd(0, 0, 0, x2a, 2, m5, 1);	/* 5 * 2^256 */
	GOOD(ldexp(5.0, 256));
	fmtd(0, 0, 0, x2b, 2, m5, 1);
	GOOD(ldexp(5.0, -256));
	fmtd(0, 0, 0, x2c, 2, m5, 1);
	GOOD(ldexp(5.0, 128));
	fmtd(0, 0, 0, x2d, 2, m5, 1);
	GOOD(ldexp(5.0, -129));

	/* X = 3 and 4: positive exponents of that size overflow */
	fmtd(0, 0, 0, x3a, 3, m5, 1);	/* 5 * 2^65536 */
	REFUSED(ERANGE);
	fmtd(0, 0, 0, x3c, 3, m5, 1);	/* 5 * 2^32768 */
	REFUSED(ERANGE);
	fmtd(0, 0, 0, x4a, 4, m5, 1);
	REFUSED(ERANGE);
	fmtd(0, 0, 0, x4c, 4, m5, 1);
	REFUSED(ERANGE);
	/* Negative ones underflow with a short N */
	fmtd(0, 0, 0, x3b, 3, m5, 1);	/* 5 * 2^-131072 */
	REFUSED(ERANGE);
	fmtd(0, 0, 0, x3d, 3, m5, 1);	/* 5 * 2^-32769 */
	REFUSED(ERANGE);
	fmtd(0, 0, 0, x4b, 4, m5, 1);
	REFUSED(ERANGE);
	fmtd(0, 0, 0, x4d, 4, m5, 1);
	REFUSED(ERANGE);
	/* The exponent is not a number to refuse when N is zero */
	fmtd(0, 0, 0, x3a, 3, mz, 1);
	GOOD(0.0);
	fmtd(0, 0, 0, x4c, 4, mz, 1);
	GOOD(0.0);
	(void)mm;
}

/*
 * X = 3 and X = 4 with the value in range. By the nine bits rule the
 * exponent magnitude is over 2^15 (X = 3) or 2^23 (X = 4), so only a very
 * long N, N = 2^k, brings the value 2^(k + F + baseF * E) back into range.
 */
static void
check_long_X_in_range(void) {
	static const int baseF[3] = { 1, 3, 4 };
	/* E = -32769 = ff 7f ff, E = -8388609 = ff 7f ff ff */
	static const uint8_t e3[] = { 0xff, 0x7f, 0xff };
	static const uint8_t e4[] = { 0xff, 0x7f, 0xff, 0xff };
	int base, F;

	for(base = 0; base < 3; base++)
	for(F = 0; F < 4; F++) {
		size_t X, k, nm;
		for(X = 3; X <= 4; X++) {
			long long E = X == 3 ? -32769LL : -8388609LL;
			long long k2 = -E * baseF[base] - F;	/* value is 2^0 */
			/* k = k2 + 10: value 2^10 */
			if(X == 4 && base != 0) continue;	/* Keeps N under 1 MB */
			k = (size_t)(k2 + 10);
			nm = k / 8 + 1;
			if(2 + X + nm > MAXLEN) continue;
			fmtd(base, F, 0, X == 3 ? e3 : e4, X, 0, nm);
			buf[buflen - 1 - k / 8] |= (uint8_t)(1 << (k % 8));
			GOOD(1024.0);
			buf[0] |= 0x40;
			GOOD(-1024.0);
			/* One bit above 2^k, and 2^k + 2^(k-60): rounds to 2^k */
			buf[0] &= (uint8_t)~0x40;
			buf[buflen - 1 - (k - 1) / 8] |= (uint8_t)(1 << ((k - 1) % 8));
			GOOD(1536.0);
			/* One more octet of N: value 2^11, E is the same */
			fmtd(base, F, 0, X == 3 ? e3 : e4, X, 0, nm + 1);
			buf[buflen - 1 - (k + 1) / 8] |= (uint8_t)(1 << ((k + 1) % 8));
			GOOD(2048.0);
			/* Too large by one, too small by 2^-1100: overflow */
			fmtd(base, F, 0, X == 3 ? e3 : e4, X, 0, nm + 200);
			buf[buflen - 1 - (k + 1014) / 8] |= (uint8_t)(1 << ((k + 1014) % 8));
			REFUSED(ERANGE);
		}
	}
}

static void
check_bases(void) {
	static const uint8_t e2[] = { 0x00, 0x7f };
	static const uint8_t m3[] = { 0x03 };
	static const uint8_t e[] = { 0x00, 0x80 };
	int base, F;
	static const int baseF[3] = { 1, 3, 4 };
	/* X = 2 is the first with the nine bit rule: 0x0000 is refused */
	(void)e2;
	for(base = 0; base < 3; base++)
	for(F = 0; F < 4; F++) {
		static const uint8_t ep[] = { 0x00, 0x80 };	/* 128 */
		static const uint8_t en[] = { 0xff, 0x7f };	/* -129 */
		static const uint8_t es[] = { 0x01 };		/* X = 1: 1 */
		int e2v;
		fmtd(base, F, 0, ep, 2, m3, 1);
		e2v = F + baseF[base] * 128;
		if(e2v + 2 > 1023) REFUSED(ERANGE);
		else GOOD(ldexp(3.0, e2v));
		fmtd(base, F, 1, en, 2, m3, 1);
		GOOD(-ldexp(3.0, F + baseF[base] * -129));
		fmtd(base, F, 0, es, 1, m3, 1);
		GOOD(ldexp(3.0, F + baseF[base]));
	}
	(void)e;
}

static void
check_refusals(void) {
	static const uint8_t m5[] = { 0x05 };
	static const uint8_t z2[] = { 0x00, 0x00 };
	static const uint8_t z2b[] = { 0x00, 0x7f };
	static const uint8_t o2[] = { 0xff, 0xff };
	static const uint8_t o2b[] = { 0xff, 0x80 };
	static const uint8_t ok2z[] = { 0x00, 0x80 };
	static const uint8_t ok2o[] = { 0xff, 0x7f };
	static const uint8_t z3[] = { 0x00, 0x00, 0x00 };
	static const uint8_t o3[] = { 0xff, 0xff, 0xff };
	static const uint8_t z3b[] = { 0x00, 0x00, 0x03 };
	static const uint8_t o3b[] = { 0xff, 0xff, 0xfd };
	static const uint8_t x5[] = { 0x01, 0x00, 0x00, 0x00, 0x00 };
	static const uint8_t x5z[] = { 0x00, 0x00, 0x00, 0x00, 0x01 };

	/* First nine bits all zeros or all ones */
	fmtd(0, 0, 0, z2, 2, m5, 1);
	REFUSED(EINVAL);
	fmtd(0, 0, 0, z2b, 2, m5, 1);
	REFUSED(EINVAL);
	fmtd(0, 0, 0, o2, 2, m5, 1);
	REFUSED(EINVAL);
	fmtd(0, 0, 0, o2b, 2, m5, 1);
	REFUSED(EINVAL);
	fmtd(0, 0, 0, ok2z, 2, m5, 1);	/* 0x0080: nine bits 0000 0000 1 */
	GOOD(ldexp(5.0, 128));
	fmtd(0, 0, 0, ok2o, 2, m5, 1);	/* 0xff7f: nine bits 1111 1111 0 */
	GOOD(ldexp(5.0, -129));
	fmtd(0, 0, 0, z3, 3, m5, 1);
	REFUSED(EINVAL);
	fmtd(0, 0, 0, o3, 3, m5, 1);
	REFUSED(EINVAL);
	fmtd(0, 0, 0, z3b, 3, m5, 1);
	REFUSED(EINVAL);
	fmtd(0, 0, 0, o3b, 3, m5, 1);
	REFUSED(EINVAL);
	/* X = 5: the value does not fit what a double holds */
	fmtd(0, 0, 0, x5, 5, m5, 1);
	REFUSED(ERANGE);
	fmtd(0, 0, 0, x5z, 5, m5, 1);
	REFUSED(EINVAL);

	/* X = 0 */
	buf[0] = 0x83;
	buf[1] = 0;
	buf[2] = 0x05;
	buflen = 3;
	REFUSED(EINVAL);
	/* X larger than what is left of the contents octets */
	buf[0] = 0x83;
	buf[1] = 3;
	buf[2] = 0x01;
	buf[3] = 0x00;
	buflen = 4;
	REFUSED(EINVAL);
	buf[1] = 200;
	buflen = 4;
	REFUSED(EINVAL);
	buf[1] = 255;
	REFUSED(EINVAL);
	/* The exponent fills the contents and N is empty: N is zero */
	buf[1] = 2;
	buf[2] = 0x00;
	buf[3] = 0x80;
	buflen = 4;
	GOOD(0.0);
	buf[1] = 3;
	buf[2] = 0x01;
	buf[3] = 0x00;
	buf[4] = 0x00;
	buflen = 5;
	GOOD(0.0);
	/* Too short for X */
	buflen = 1;
	REFUSED(EINVAL);
	buflen = 2;
	buf[1] = 1;
	REFUSED(EINVAL);
}

static void
check_overflow_through_d(void) {
	/* Row 153: a value that overflows or underflows is refused */
	static const uint8_t m1[] = { 0x01 };
	static const uint8_t m2[] = { 0x01, 0x01 };
	static const uint8_t e1023[] = { 0x03, 0xff };
	static const uint8_t e1024[] = { 0x04, 0x00 };
	static const uint8_t e1074[] = { 0xfb, 0xce };	/* -1074 */
	static const uint8_t e1075[] = { 0xfb, 0xcd };	/* -1075 */
	static const uint8_t e1076[] = { 0xfb, 0xcc };	/* -1076 */
	static const uint8_t m3[] = { 0x03 };

	fmtd(0, 0, 0, e1023, 2, m1, 1);
	GOOD(ldexp(1.0, 1023));
	fmtd(0, 0, 0, e1024, 2, m1, 1);
	REFUSED(ERANGE);
	fmtd(0, 0, 0, e1074, 2, m1, 1);
	GOOD(ldexp(1.0, -1074));
	fmtd(0, 0, 0, e1075, 2, m1, 1);	/* a tie to even zero: underflow */
	REFUSED(ERANGE);
	fmtd(0, 0, 0, e1076, 2, m3, 1);	/* 3/4 of the least: above the tie */
	GOOD(ldexp(1.0, -1074));
	fmtd(0, 0, 0, e1024, 2, m2, 2);
	REFUSED(ERANGE);
}

static void
check_a_to_c(void) {
	/* Formats a), b), c) are unchanged: 1, 2, 3 exponent octets */
	buf[0] = 0x80;
	buf[1] = 0x03;
	buf[2] = 0x05;
	buflen = 3;
	GOOD(40.0);
	buf[0] = 0x81;
	buf[1] = 0xff;
	buf[2] = 0xfe;
	buf[3] = 0x05;
	buflen = 4;
	GOOD(1.25);
	buf[0] = 0x82;
	buf[1] = 0x00;
	buf[2] = 0x00;
	buf[3] = 0x04;
	buf[4] = 0x05;
	buflen = 5;
	GOOD(80.0);
	/* c) 0xfffffd = -3: no nine bit rule in a) to c) */
	buf[0] = 0x82;
	buf[1] = 0xff;
	buf[2] = 0xff;
	buf[3] = 0xfd;
	buf[4] = 0x05;
	buflen = 5;
	GOOD(0.625);
	/* a) with an exponent 0 or -1: no nine bit rule */
	buf[0] = 0x80;
	buf[1] = 0x00;
	buf[2] = 0x05;
	buflen = 3;
	GOOD(5.0);
	buf[0] = 0x81;
	buf[1] = 0x00;
	buf[2] = 0x00;
	buf[3] = 0x05;
	buflen = 4;
	GOOD(5.0);
	/* Short ones */
	buf[0] = 0x80;
	buflen = 1;
	REFUSED(EINVAL);
	buf[0] = 0x82;
	buflen = 3;
	REFUSED(EINVAL);
}

static void
check_ber(void) {
	/* 09 04 83 01 01 03 through the BER decoder: 6 */
	static const uint8_t tlv[] = { 0x09, 0x04, 0x83, 0x01, 0x01, 0x03 };
	void *st = 0;
	asn_dec_rval_t rv;
	double v = 0;
	rv = asn_decode(0, ATS_BER, &asn_DEF_REAL, &st, tlv, sizeof(tlv));
	assert(rv.code == RC_OK);
	assert(asn_REAL2double((REAL_t *)st, &v) == 0);
	assert(v == 6.0);
	ASN_STRUCT_FREE(asn_DEF_REAL, st);
}

static void
check_encoder(void) {
	/* The encoder emits formats a) and b) only, base 2, F = 0 */
	REAL_t st;
	double v;
	memset(&st, 0, sizeof(st));
	assert(asn_double2REAL(&st, 6.0) == 0);
	assert(st.size == 3 && st.buf[0] == 0x80 && st.buf[1] == 0x01
	    && st.buf[2] == 0x03);
	assert(asn_REAL2double(&st, &v) == 0 && v == 6.0);
	assert(asn_double2REAL(&st, ldexp(1.0, 500)) == 0);
	assert(st.size == 4 && st.buf[0] == 0x81);
	assert(asn_REAL2double(&st, &v) == 0 && v == ldexp(1.0, 500));
	free(st.buf);
}

int
main(void) {
	check_example();
	check_X();
	check_long_X_in_range();
	check_bases();
	check_refusals();
	check_overflow_through_d();
	check_a_to_c();
	check_ber();
	check_encoder();
	printf("PASS: check-262\n");
	return 0;
}
