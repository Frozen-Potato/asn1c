/*
 * BIT_STRING_compare(): a BIT STRING type without a NamedBitList compares
 * exactly, so '10'B and '100'B differ (their trailing 0 bits are part of the
 * value, X.680 22.7 and the example of 22.18); a type with a NamedBitList
 * ignores the trailing 0 bits. The unused bits of the last octet are never
 * value bits. See 238-bit-string-compare-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Plain.h>
#include <Named.h>

/* A BIT STRING of nbits bits from the octets in bits */
static void
mk(BIT_STRING_t *k, const char *bits, size_t size, int nbits) {
	k->buf = (uint8_t *)calloc(1, size + 1);
	assert(k->buf);
	memcpy(k->buf, bits, size);
	k->size = size;
	k->bits_unused = (int)(size * 8) - nbits;
}

static int
cmp(const asn_TYPE_descriptor_t *td, const char *a, size_t as, int an,
    const char *b, size_t bs, int bn) {
	BIT_STRING_t x, y;
	int r, r2;

	memset(&x, 0, sizeof(x));
	memset(&y, 0, sizeof(y));
	mk(&x, a, as, an);
	mk(&y, b, bs, bn);
	r = td->op->compare_struct(td, &x, &y);
	r2 = td->op->compare_struct(td, &y, &x);
	/* Antisymmetric */
	assert((r < 0) == (r2 > 0) && (r == 0) == (r2 == 0));
	free(x.buf);
	free(y.buf);
	return r < 0 ? -1 : (r > 0 ? 1 : 0);
}

int
main(void) {
	const asn_TYPE_descriptor_t *p = &asn_DEF_Plain;
	const asn_TYPE_descriptor_t *n = &asn_DEF_Named;

	/* Plain: '10'B vs '100'B differ, the shorter is the smaller */
	assert(cmp(p, "\x80", 1, 2, "\x80", 1, 3) == -1);
	assert(cmp(p, "\x80", 1, 3, "\x80", 1, 2) == 1);
	assert(cmp(p, "\x80", 1, 1, "\x80", 1, 8) == -1);
	assert(cmp(p, "\x80", 1, 8, "\x80\x00", 2, 16) == -1);
	assert(cmp(p, "", 0, 0, "\x00", 1, 1) == -1);
	assert(cmp(p, "", 0, 0, "", 0, 0) == 0);
	/* Equal values, also with different garbage in the unused bits */
	assert(cmp(p, "\x80", 1, 2, "\x80", 1, 2) == 0);
	assert(cmp(p, "\x80", 1, 2, "\xbf", 1, 2) == 0);
	assert(cmp(p, "\xa5\xc0", 2, 10, "\xa5\xff", 2, 10) == 0);
	assert(cmp(p, "\x00", 1, 8, "\x00", 1, 8) == 0);
	/* Ordering by the first differing bit, then by length */
	assert(cmp(p, "\x80", 1, 2, "\x40", 1, 2) == 1);
	assert(cmp(p, "\x40", 1, 2, "\x80", 1, 2) == -1);
	assert(cmp(p, "\x80", 1, 1, "\x40", 1, 2) == 1);
	assert(cmp(p, "\xff\x00", 2, 9, "\xff\x80", 2, 9) == -1);
	assert(cmp(p, "\xff\x80", 2, 9, "\xff", 1, 8) == 1);
	/* A longer string that differs in an early bit is not decided by length */
	assert(cmp(p, "\x00\x00", 2, 16, "\x01", 1, 8) == -1);

	/* Named: the trailing 0 bits are not part of the value */
	assert(cmp(n, "\x80", 1, 2, "\x80", 1, 3) == 0);
	assert(cmp(n, "\x80", 1, 1, "\x80\x00", 2, 16) == 0);
	assert(cmp(n, "", 0, 0, "\x00", 1, 3) == 0);
	assert(cmp(n, "\x80", 1, 2, "\x40", 1, 2) == 1);
	assert(cmp(n, "\x80", 1, 1, "\xc0", 1, 2) == -1);
	assert(cmp(n, "\x80", 1, 2, "\x80", 1, 2) == 0);

	printf("check-238: PASS\n");
	return 0;
}
