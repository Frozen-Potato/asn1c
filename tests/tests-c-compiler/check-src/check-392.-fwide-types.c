/*
 * With -fwide-types two base 2 REAL values are ordered by their bits: 2^70
 * and 2^70 + 1 round to one double but are two numbers, and one number
 * written in base 2, base 8 or with a scaling factor is one value (X.690
 * 8.5.7, 11.3.1). See 392-real-binary-compare-exact-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Big.h>

static void
from_octets(Big_t *r, const uint8_t *o, size_t n) {
	memset(r, 0, sizeof(*r));
	r->buf = malloc(n + 1);
	assert(r->buf);
	memcpy(r->buf, o, n);
	r->buf[n] = 0;
	r->size = n;
}

#define	CMP(x, y) REAL_compare(&asn_DEF_REAL, &(x), &(y))

int
main(void) {
	static const uint8_t a_[] = { 0x80, 0x46, 0x01 };	/* 2^70 */
	static const uint8_t b_[] = { 0x80, 0x00, 0x40, 0, 0, 0, 0, 0, 0, 0, 1 };	/* 2^70 + 1 */
	static const uint8_t c_[] = { 0x80, 0x00, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 };	/* 2^70 */
	static const uint8_t d_[] = { 0x94, 0x17, 0x01 };	/* 8^23 x 2^1 = 2^70 */
	static const uint8_t e_[] = { 0xc0, 0x00, 0x40, 0, 0, 0, 0, 0, 0, 0, 1 };	/* -(2^70 + 1) */
	static const uint8_t f_[] = { 0xc0, 0x46, 0x01 };	/* -2^70 */
	Big_t a, b, c, d, e, f;

	from_octets(&a, a_, sizeof(a_));
	from_octets(&b, b_, sizeof(b_));
	from_octets(&c, c_, sizeof(c_));
	from_octets(&d, d_, sizeof(d_));
	from_octets(&e, e_, sizeof(e_));
	from_octets(&f, f_, sizeof(f_));
	assert(CMP(a, b) < 0 && CMP(b, a) > 0);
	assert(CMP(c, b) < 0 && CMP(b, c) > 0);
	assert(CMP(a, c) == 0 && CMP(c, a) == 0);
	assert(CMP(a, d) == 0 && CMP(d, a) == 0);
	assert(CMP(b, d) > 0);
	assert(CMP(e, f) < 0 && CMP(f, e) > 0);
	assert(CMP(e, a) < 0 && CMP(f, a) < 0 && CMP(b, e) > 0);
	free(a.buf); free(b.buf); free(c.buf); free(d.buf); free(e.buf);
	free(f.buf);
	return 0;
}
