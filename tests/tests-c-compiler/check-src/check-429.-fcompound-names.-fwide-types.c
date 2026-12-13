/*
 * WITH COMPONENTS (X.680 51.8) value constraints with -fwide-types: INTEGER_t
 * bounds beyond 64 bits, REAL_t, permitted alphabets with a table each (also
 * in one file), SIZE of BIT STRING and OCTET STRING. See
 * 429-inner-wide-strings-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <W1.h>
#include <W2.h>
#include <H.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
str(OCTET_STRING_t *s, const char *t) {
	s->buf = (uint8_t *)(uintptr_t)t;
	s->size = strlen(t);
}

int
main(void) {
	INTEGER_t n;
	IA5String_t s, t;
	UTF8String_t u;
	BIT_STRING_t bs;
	OCTET_STRING_t os;
	REAL_t r;
	W1_t w1;
	W2_t w2;
	H_t h;
	/* 2^64 = 18446744073709551616 and 2^64 + 1, two's complement */
	static uint8_t two64[] = { 0x01, 0, 0, 0, 0, 0, 0, 0, 0 };
	static uint8_t two64p1[] = { 0x01, 0, 0, 0, 0, 0, 0, 0, 1 };
	static uint8_t bits[] = { 0xA0 };
	uint8_t five = 5, six = 6;

	memset(&n, 0, sizeof(n));
	memset(&s, 0, sizeof(s)); memset(&t, 0, sizeof(t));
	memset(&u, 0, sizeof(u)); memset(&bs, 0, sizeof(bs));
	memset(&os, 0, sizeof(os)); memset(&r, 0, sizeof(r));

	memset(&w1, 0, sizeof(w1));
	assert(chk(&asn_DEF_W1, &w1) == 0);
	n.buf = two64; n.size = sizeof(two64);
	w1.n = &n;
	assert(chk(&asn_DEF_W1, &w1) == 0);
	n.buf = two64p1; n.size = sizeof(two64p1);
	assert(chk(&asn_DEF_W1, &w1) != 0);
	n.buf = &five; n.size = 1;
	assert(chk(&asn_DEF_W1, &w1) == 0);
	str(&s, "abcabc");
	w1.s = &s;
	assert(chk(&asn_DEF_W1, &w1) == 0);
	str(&s, "abcabca");		/* SIZE (1..6) */
	assert(chk(&asn_DEF_W1, &w1) != 0);
	str(&s, "abd");
	assert(chk(&asn_DEF_W1, &w1) != 0);
	str(&s, "a");
	str(&u, "xyz");
	w1.u = &u;
	assert(chk(&asn_DEF_W1, &w1) == 0);
	str(&u, "xyzx");		/* SIZE (1..3) */
	assert(chk(&asn_DEF_W1, &w1) != 0);
	str(&u, "x");
	bs.buf = bits; bs.size = 1; bs.bits_unused = 4;
	w1.bs = &bs;
	assert(chk(&asn_DEF_W1, &w1) == 0);
	bs.bits_unused = 3;
	assert(chk(&asn_DEF_W1, &w1) != 0);
	bs.bits_unused = 4;
	str(&os, "ab");
	w1.os = &os;
	assert(chk(&asn_DEF_W1, &w1) == 0);
	str(&os, "abcd");
	assert(chk(&asn_DEF_W1, &w1) != 0);

	memset(&w2, 0, sizeof(w2));
	n.buf = &five; n.size = 1;
	w2.n = &n;
	assert(chk(&asn_DEF_W2, &w2) == 0);
	n.buf = &six;
	assert(chk(&asn_DEF_W2, &w2) != 0);
	n.buf = &five;
	str(&t, "xyz");
	w2.t = &t;
	assert(chk(&asn_DEF_W2, &w2) == 0);
	str(&t, "xya");
	assert(chk(&asn_DEF_W2, &w2) != 0);
	str(&t, "x");
	{
		double d = 2.0;
		assert(asn_double2REAL(&r, d) == 0);
		w2.r = &r;
		assert(chk(&asn_DEF_W2, &w2) == 0);
		FREEMEM(r.buf);
		r.buf = 0; r.size = 0;
		assert(asn_double2REAL(&r, 3.0) == 0);
		assert(chk(&asn_DEF_W2, &w2) != 0);
		FREEMEM(r.buf);
	}

	memset(&h, 0, sizeof(h));
	str(&s, "ab");
	h.x.s = &s;
	assert(chk(&asn_DEF_H, &h) == 0);
	h.y.s = &s;
	assert(chk(&asn_DEF_H, &h) != 0);	/* y: c..d */
	str(&t, "cd");
	h.y.s = &t;
	h.x.s = NULL;
	assert(chk(&asn_DEF_H, &h) == 0);
	h.x.s = &t;
	assert(chk(&asn_DEF_H, &h) != 0);	/* x: a..b */

	printf("check-429 done\n");
	return 0;
}
