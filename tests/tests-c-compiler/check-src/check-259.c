/*
 * X.690 8.5.7.5: the integer N of a binary REAL is an unsigned binary number
 * of any length (8.5.7: value = S * N * 2^F * B^E, the octets of N may have
 * leading zeros and N may have more bits than a double holds). The decoder
 * must accept it when the VALUE is a double, rounding once to nearest even,
 * and refuse a value that overflows or underflows a double. See
 * 259-real-binary-long-mantissa-OK.asn1.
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

#ifndef DBL_TRUE_MIN
#define DBL_TRUE_MIN    4.9406564584124654E-324
#endif

#define MAXLEN 400

static uint8_t buf[MAXLEN];
static size_t buflen;

/*
 * Start a binary REAL: base 0..2 (2, 8, 16), scaling factor F, sign and a
 * two-octet exponent. The mantissa is nmant octets, all zero, to be set
 * with setbit().
 */
static void
begin(int base, int F, int sign, int exponent, size_t nmant) {
	buf[0] = 0x80 | (sign ? 0x40 : 0) | (base << 4) | (F << 2) | 1;
	buf[1] = (uint8_t)((exponent >> 8) & 0xff);
	buf[2] = (uint8_t)(exponent & 0xff);
	assert(3 + nmant <= MAXLEN);
	memset(buf + 3, 0, nmant);
	buflen = 3 + nmant;
}

/* Bit number "bit" of N, counted from the least significant bit */
static void
setbit(int bit) {
	buf[buflen - 1 - bit / 8] |= (uint8_t)(1 << (bit % 8));
}

/* Returns 0 and the value, or -1 and errno */
static int
decode(double *v) {
	REAL_t st;
	int ret;
	st.buf = buf;
	st.size = buflen;
	*v = 123.0;
	errno = 0;
	ret = asn_REAL2double(&st, v);
	if(ret) assert(errno == ERANGE);
	return ret;
}

static void
good(double expect, int lineno) {
	double v;
	if(decode(&v) != 0 || v != expect) {
		fprintf(stderr, "line %d: refused or %g, expected %g\n", lineno,
		    v, expect);
		exit(EXIT_FAILURE);
	}
}

static void
refused(int lineno) {
	double v;
	if(decode(&v) == 0) {
		fprintf(stderr, "line %d: read as %g, expected a refusal\n",
		    lineno, v);
		exit(EXIT_FAILURE);
	}
}

#define GOOD(e)	good((e), __LINE__)
#define REFUSED()	refused(__LINE__)

static void
check_long_in_range(void) {
	/* N has 1100 bits (138 octets, the top one is 0x08), N = 2^1099 */
	begin(0, 0, 0, -1099, 138);
	setbit(1099);
	GOOD(1.0);
	buf[0] |= 0x40;
	GOOD(-1.0);

	/* N = 3 * 2^1098, E = -1099 */
	begin(0, 0, 0, -1099, 138);
	setbit(1099);
	setbit(1098);
	GOOD(1.5);

	/* The value 2^1023 is the largest power of two, 2^1024 overflows */
	begin(0, 0, 0, -76, 138);
	setbit(1099);
	GOOD(ldexp(1.0, 1023));
	begin(0, 0, 0, -75, 138);
	setbit(1099);
	REFUSED();
	begin(0, 0, 0, -1, 138);
	setbit(1099);
	REFUSED();
	/* The largest double, 2^1024 - 2^971, from a long mantissa */
	{
		int i;
		begin(0, 0, 0, -1099 + 1023, 138);
		for(i = 1099; i > 1099 - 53; i--) setbit(i);
		GOOD(ldexp(9007199254740991.0, 971));
		/* Ties to even would round up to 2^1024: overflow */
		setbit(1099 - 53);
		REFUSED();
	}
}

static void
check_long_rounding(void) {
	/* 1 + 2^-52 is the next double after 1: bit 1047 is its last bit */
	/* Below the tie: 1 */
	begin(0, 0, 0, -1099, 138);
	setbit(1099);
	setbit(1045);
	GOOD(1.0);
	/* The tie, 1 + 2^-53: even, so 1 */
	begin(0, 0, 0, -1099, 138);
	setbit(1099);
	setbit(1046);
	GOOD(1.0);
	/* The tie and a bit far below it: up */
	setbit(0);
	GOOD(1.0 + ldexp(1.0, -52));
	/* The tie and a bit far below the 64 leading bits: up */
	begin(0, 0, 0, -1099, 138);
	setbit(1099);
	setbit(1046);
	setbit(3);
	GOOD(1.0 + ldexp(1.0, -52));
	/* The tie at an odd double: up to even */
	begin(0, 0, 0, -1099, 138);
	setbit(1099);
	setbit(1047);
	setbit(1046);
	GOOD(1.0 + ldexp(1.0, -51));
	/* An odd double, no tie: exact */
	begin(0, 0, 0, -1099, 138);
	setbit(1099);
	setbit(1047);
	GOOD(1.0 + ldexp(1.0, -52));
}

static void
check_long_subnormal(void) {
	/* The least subnormal 2^-1074 */
	begin(0, 0, 0, -1099 - 1074, 138);
	setbit(1099);
	GOOD(DBL_TRUE_MIN);
	begin(0, 0, 0, -1099 - 1073, 138);
	setbit(1099);
	GOOD(2 * DBL_TRUE_MIN);
	/* Half of it is a tie to even zero: the value underflows */
	begin(0, 0, 0, -1099 - 1075, 138);
	setbit(1099);
	REFUSED();
	/* Far below it, too */
	begin(0, 0, 0, -1099 - 1200, 138);
	setbit(1099);
	REFUSED();
	begin(0, 0, 0, -1099 - 20000, 138);
	setbit(1099);
	REFUSED();
	/* Above half of it, by a bit far below, rounds up: not zero */
	begin(0, 0, 0, -1099 - 1075, 138);
	setbit(1099);
	setbit(0);
	GOOD(DBL_TRUE_MIN);
	begin(0, 0, 0, -1099 - 1075, 138);
	setbit(1099);
	setbit(1099 - 60);
	GOOD(DBL_TRUE_MIN);
	/* 1.5 * 2^-1075 is not a tie */
	begin(0, 0, 0, -1099 - 1075, 138);
	setbit(1099);
	setbit(1098);
	GOOD(DBL_TRUE_MIN);
	/* 2.5 * 2^-1074 is a tie between 2 and 3 units: even, 2 */
	begin(0, 0, 0, -1099 - 1073, 138);
	setbit(1099);
	setbit(1097);
	GOOD(2 * DBL_TRUE_MIN);
	/* 3.5 * 2^-1074 is a tie between 3 and 4 units: even, 4 */
	begin(0, 0, 0, -1099 - 1073, 138);
	setbit(1099);
	setbit(1098);
	setbit(1097);
	GOOD(4 * DBL_TRUE_MIN);
	/* 2^-1022 * (1 + 2^-52) next to the smallest normal is exact */
	begin(0, 0, 0, -1099 - 1022, 138);
	setbit(1099);
	setbit(1047);
	GOOD(ldexp(1.0, -1022) * (1.0 + ldexp(1.0, -52)));
}

static void
check_64bit(void) {
	/* 8-octet N, 64 bits: 2^63 plus lower bits; E = -63 */
	begin(0, 0, 0, -63, 8);
	setbit(63);
	setbit(10);
	GOOD(1.0);	/* tie, even */
	setbit(0);
	GOOD(1.0 + ldexp(1.0, -52));
	begin(0, 0, 0, -63, 8);
	setbit(63);
	setbit(11);
	setbit(10);
	GOOD(1.0 + ldexp(1.0, -51));	/* tie, odd: up */
	begin(0, 0, 0, -63, 8);
	setbit(63);
	setbit(9);
	setbit(0);
	GOOD(1.0);
	/* 60 bits (8 octets, top nibble zero) */
	begin(0, 0, 0, -59, 8);
	setbit(59);
	setbit(6);
	GOOD(1.0);	/* 60 bits: half bit is bit 6 */
	setbit(0);
	GOOD(1.0 + ldexp(1.0, -52));
	/* 9 octets, the top one zero: the same */
	begin(0, 0, 0, -59, 9);
	setbit(59);
	setbit(6);
	GOOD(1.0);
	setbit(5);
	GOOD(1.0 + ldexp(1.0, -52));
	/* All 64 bits set: 2^64 - 1 rounds to 2^64 */
	begin(0, 0, 0, 0, 8);
	{
		int i;
		for(i = 0; i < 64; i++) setbit(i);
	}
	GOOD(18446744073709551616.0);
}

static void
check_leading_zeros(void) {
	/* Leading zero octets of N do not change the value */
	begin(0, 0, 0, 0, 3);
	setbit(1);
	setbit(0);
	GOOD(3.0);
	begin(0, 0, 0, 0, 200);
	setbit(1);
	setbit(0);
	GOOD(3.0);
	begin(0, 0, 0, -1, 200);
	setbit(70);
	GOOD(ldexp(1.0, 69));
	/* N is zero */
	begin(0, 0, 0, 5, 3);
	GOOD(0.0);
	begin(0, 0, 0, 5, 200);
	GOOD(0.0);
	begin(0, 0, 1, 5, 200);
	{
		double v;
		assert(decode(&v) == 0);
		assert(v == 0.0);
	}
}

static void
check_bases(void) {
	int base, F, E, i;
	static const int baseF[3] = { 1, 3, 4 };

	for(base = 0; base < 3; base++)
	for(F = 0; F < 4; F++)
	for(E = -1000; E <= 1000; E += 7) {
		/* 1100 bits: N = 2^1099 (i = 1) or 2^1099 + 2^1000 (i = 0) */
		for(i = 0; i < 2; i++) {
			int e2 = 1099 + F + baseF[base] * E;
			begin(base, F, 0, E, 138);
			setbit(1099);
			if(!i) setbit(1000);
			if(e2 > 1023 || e2 < -1075) {
				REFUSED();
			} else if(e2 == -1075) {
				/* Half of the least subnormal: a tie, or above it */
				if(i) REFUSED();
				else GOOD(DBL_TRUE_MIN);
			} else {
				/* 2^-99 is below the 53 bits, or the subnormals */
				GOOD(ldexp(1.0, e2));
			}
		}
	}

	/* A short N, all the bases and scaling factors */
	for(base = 0; base < 3; base++)
	for(F = 0; F < 4; F++)
	for(E = -20; E <= 20; E++) {
		begin(base, F, 0, E, 2);
		setbit(8);
		setbit(0);	/* N = 257 */
		GOOD(ldexp(257.0, F + baseF[base] * E));
		buf[0] |= 0x40;
		GOOD(-ldexp(257.0, F + baseF[base] * E));
	}
}

static void
check_ber(void) {
	/* The same through the BER decoder: tag 9, long length form */
	uint8_t tlv[MAXLEN + 8];
	void *st = 0;
	asn_dec_rval_t rv;
	double v = 0;

	begin(0, 0, 0, -1099, 138);
	setbit(1099);
	setbit(1046);
	setbit(0);
	tlv[0] = 0x09;
	tlv[1] = 0x81;
	tlv[2] = (uint8_t)buflen;
	assert(buflen < 256);
	memcpy(tlv + 3, buf, buflen);
	rv = asn_decode(0, ATS_BER, &asn_DEF_REAL, &st, tlv, 3 + buflen);
	assert(rv.code == RC_OK);
	assert(asn_REAL2double((REAL_t *)st, &v) == 0);
	assert(v == 1.0 + ldexp(1.0, -52));
	ASN_STRUCT_FREE(asn_DEF_REAL, st);
}

int
main(void) {
	check_long_in_range();
	check_long_rounding();
	check_long_subnormal();
	check_64bit();
	check_leading_zeros();
	check_bases();
	check_ber();
	printf("PASS: check-259\n");
	return 0;
}
