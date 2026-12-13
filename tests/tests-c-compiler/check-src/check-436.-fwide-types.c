/*
 * A base 2 REAL value is a bound or a single value of a REAL subtype (X.680
 * 51.4.2): the fixer reads it, written in braces or through a value
 * reference, and the check compares the value with it exactly, also beyond a
 * double. A range is by number, a single value { mantissa M, base 2,
 * exponent E } is the base 2 value only (21.3 NOTE). See
 * 436-real-base2-bound-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <R1.h>
#include <R2.h>
#include <R3.h>
#include <R4.h>
#include <R5.h>
#include <R6.h>
#include <R7.h>
#include <R8.h>
#include <R9.h>
#include <S.h>

static REAL_t *
b2(double d) {
	REAL_t *r = calloc(1, sizeof(*r));
	assert(r && asn_double2REAL(r, d) == 0);
	return r;
}

/* the base 2 value M x 2^E, M of at most 4 octets */
static REAL_t *
b2me(int neg, long long e, uint32_t m) {
	REAL_t *r = calloc(1, sizeof(*r));
	uint8_t o[16];
	size_t n = 0, el = 2, i;
	assert(r);
	o[n++] = (uint8_t)(0x80 | (neg ? 0x40 : 0) | 1);	/* two octets of exponent */
	assert(e >= -32768 && e < 32768);
	o[n++] = (uint8_t)((e >> 8) & 0xff);
	o[n++] = (uint8_t)(e & 0xff);
	(void)el;
	for(i = 4; i > 0; i--) {
		uint8_t b = (uint8_t)((m >> (8 * (i - 1))) & 0xff);
		if(n > 3 || b) o[n++] = b;
	}
	r->buf = malloc(n + 1);
	assert(r->buf);
	memcpy(r->buf, o, n);
	r->buf[n] = 0;
	r->size = n;
	return r;
}

static REAL_t *
b10(const char *t) {
	REAL_t *r = calloc(1, sizeof(*r));
	assert(r && asn_REAL_set_decimal(r, t, strlen(t)) == 0);
	return r;
}

#define	OK(td, r)	(asn_check_constraints(&asn_DEF_##td, r, 0, 0) == 0)

#define	CHECK(td, r, expect) do {					\
		REAL_t *v_ = (r);					\
		assert(OK(td, v_) == (expect));				\
		ASN_STRUCT_FREE(asn_DEF_REAL, v_);			\
	} while(0)

int
main(void) {
	/* R1 = (0 .. 32 as base 2), R2 the same through a value reference */
	CHECK(R1, b2(0.0), 1);
	CHECK(R1, b2(32.0), 1);
	CHECK(R1, b10("32"), 1);	/* by number */
	CHECK(R1, b10("32.0000000000000000000001"), 0);
	CHECK(R1, b2(33.0), 0);
	CHECK(R1, b2(-1.0), 0);
	CHECK(R2, b2(32.0), 1);
	CHECK(R2, b2(33.0), 0);
	CHECK(R2, b10("32.5"), 0);
	/* R3: the single base 2 value 32 */
	CHECK(R3, b2(32.0), 1);
	CHECK(R3, b2me(0, 0, 32), 1);
	CHECK(R3, b2me(0, 2, 8), 1);
	CHECK(R3, b10("32"), 0);	/* the base 10 value is another value */
	CHECK(R3, b2(33.0), 0);
	/* R4: above 32, R5: below 32 */
	CHECK(R4, b2(32.0), 0);
	CHECK(R4, b10("32.000000001"), 1);
	CHECK(R4, b2(33.0), 1);
	CHECK(R5, b2(31.0), 1);
	CHECK(R5, b2(32.0), 0);
	CHECK(R5, b10("-1E400"), 1);
	/* R6: -5000 .. 3 x 2^5000, beyond a double */
	CHECK(R6, b2(-5000.0), 1);
	CHECK(R6, b2(-5001.0), 0);
	CHECK(R6, b2me(0, 5000, 3), 1);
	CHECK(R6, b2me(0, 4999, 3), 1);
	CHECK(R6, b2me(0, 5000, 5), 0);
	CHECK(R6, b2me(0, 5001, 3), 0);
	CHECK(R6, b2me(1, 5000, 3), 0);	/* -3 x 2^5000 is below -5000 */
	CHECK(R6, b10("1E1000"), 1);
	CHECK(R6, b10("1E1505"), 1);	/* 2^5000 is about 1.4E1505 */
	CHECK(R6, b10("5E1505"), 0);
	CHECK(R6, b10("-4999.5"), 1);
	CHECK(R6, b10("-5000.5"), 0);
	/* R7: a base 10 bound in braces, 30 .. 40 */
	CHECK(R7, b10("30"), 1);
	CHECK(R7, b2(29.0), 0);
	CHECK(R7, b2(40.0), 1);
	CHECK(R7, b10("40.1"), 0);
	/* R8: both ranges */
	CHECK(R8, b2(5.0), 1);
	CHECK(R8, b2(20.0), 0);
	CHECK(R8, b2(0.5), 0);
	/* R9: 1 (base 10), the base 2 value 32 and the base 2 value -1.5 */
	CHECK(R9, b10("1"), 1);
	CHECK(R9, b2(32.0), 1);
	CHECK(R9, b2(-1.5), 1);
	CHECK(R9, b10("32"), 0);
	CHECK(R9, b2(2.0), 0);
	/* a member: an optional one with a bound */
	{
		S_t s;
		memset(&s, 0, sizeof(s));
		assert(asn_double2REAL(&s.a, 7.0) == 0);
		assert(asn_check_constraints(&asn_DEF_S, &s, 0, 0) == 0);
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_S, &s);
		memset(&s, 0, sizeof(s));
		assert(asn_double2REAL(&s.a, 70.0) == 0);
		assert(asn_check_constraints(&asn_DEF_S, &s, 0, 0) != 0);
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_S, &s);
	}
	return 0;
}
