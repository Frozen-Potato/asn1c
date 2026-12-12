/*
 * With -fwide-types a value range of a REAL is checked also for a base 2
 * value beyond the range of a double: 2^5000 is above every double, 2^-5000
 * is above zero and below every positive double. Such a value was refused
 * with "value too large". See 371-real-binary-beyond-double-range-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <assert.h>

#include <asn_application.h>
#include <Pos.h>
#include <Cap.h>
#include <NegC.h>

/* 0 if the value passes the constraint, else the message is in eb */
static int
check(const asn_TYPE_descriptor_t *td, const uint8_t *oct, size_t n,
      char *eb, size_t ebsz) {
	REAL_t r;
	size_t el = ebsz;
	int ret;

	memset(&r, 0, sizeof(r));
	r.buf = malloc(n + 1);
	assert(r.buf);
	memcpy(r.buf, oct, n);
	r.buf[n] = 0;
	r.size = n;
	eb[0] = '\0';
	ret = asn_check_constraints(td, &r, eb, &el);
	free(r.buf);
	return ret;
}

int
main(void) {
	/* 2^5000, -2^5000, 2^-5000, -2^-5000: binary, base 2, 2 exponent octets */
	static const uint8_t big[]   = { 0x81, 0x13, 0x88, 0x01 };
	static const uint8_t nbig[]  = { 0xc1, 0x13, 0x88, 0x01 };
	static const uint8_t tiny[]  = { 0x81, 0xec, 0x78, 0x01 };
	static const uint8_t ntiny[] = { 0xc1, 0xec, 0x78, 0x01 };
	char eb[256];
	REAL_t r;
	double d;

	/* what the check sees */
	memset(&r, 0, sizeof(r));
	r.buf = malloc(sizeof(big) + 1);
	assert(r.buf);
	memcpy(r.buf, big, sizeof(big));
	r.buf[sizeof(big)] = 0;
	r.size = sizeof(big);
	assert(asn_REAL2double(&r, &d) != 0);
	assert(asn_REAL_nearest_double(&r, &d) == 1 && d == DBL_MAX);
	free(r.buf);

	assert(check(&asn_DEF_Pos, big, sizeof(big), eb, sizeof(eb)) == 0);
	assert(check(&asn_DEF_Pos, tiny, sizeof(tiny), eb, sizeof(eb)) == 0);
	assert(check(&asn_DEF_Pos, nbig, sizeof(nbig), eb, sizeof(eb)) != 0);
	assert(strstr(eb, "value too large") == 0);
	assert(check(&asn_DEF_Pos, ntiny, sizeof(ntiny), eb, sizeof(eb)) != 0);
	assert(strstr(eb, "value too large") == 0);

	assert(check(&asn_DEF_Cap, nbig, sizeof(nbig), eb, sizeof(eb)) == 0);
	assert(check(&asn_DEF_Cap, tiny, sizeof(tiny), eb, sizeof(eb)) == 0);
	assert(check(&asn_DEF_Cap, big, sizeof(big), eb, sizeof(eb)) != 0);
	assert(strstr(eb, "value too large") == 0);

	assert(check(&asn_DEF_NegC, ntiny, sizeof(ntiny), eb, sizeof(eb)) == 0);
	assert(check(&asn_DEF_NegC, nbig, sizeof(nbig), eb, sizeof(eb)) == 0);
	assert(check(&asn_DEF_NegC, tiny, sizeof(tiny), eb, sizeof(eb)) != 0);
	assert(strstr(eb, "value too large") == 0);
	assert(check(&asn_DEF_NegC, big, sizeof(big), eb, sizeof(eb)) != 0);

	/* the order and the equality of base 2 values beyond a double */
	{
		static const uint8_t big6[]  = { 0x81, 0x17, 0x70, 0x01 };	/* 2^6000 */
		static const uint8_t big3[]  = { 0x81, 0x13, 0x88, 0x03 };	/* 3 x 2^5000 */
		static const uint8_t big2[]  = { 0x81, 0x13, 0x87, 0x02 };	/* 2 x 2^4999 */
		static const uint8_t nbig6[] = { 0xc1, 0x17, 0x70, 0x01 };
		static const uint8_t tiny6[] = { 0x81, 0xe8, 0x90, 0x01 };	/* 2^-6000 */
		REAL_t a, b;
#define	SET(x, o) do { memset(&(x), 0, sizeof(x)); (x).buf = malloc(sizeof(o) + 1); \
	assert((x).buf); memcpy((x).buf, (o), sizeof(o)); (x).buf[sizeof(o)] = 0; \
	(x).size = sizeof(o); } while(0)
#define	CMP(x, y) REAL_compare(&asn_DEF_REAL, &(x), &(y))
		SET(a, big); SET(b, big6);
		assert(CMP(a, b) < 0 && CMP(b, a) > 0 && CMP(a, a) == 0);
		free(b.buf); SET(b, big3);
		assert(CMP(a, b) < 0 && CMP(b, a) > 0);
		free(b.buf); SET(b, big2);
		assert(CMP(a, b) == 0 && CMP(b, a) == 0);
		free(b.buf); SET(b, nbig6);
		assert(CMP(b, a) < 0 && CMP(a, b) > 0);
		free(b.buf); SET(b, tiny);
		assert(CMP(b, a) < 0);
		free(a.buf); SET(a, tiny6);
		assert(CMP(a, b) < 0 && CMP(b, a) > 0);
		free(a.buf); free(b.buf);
		/* against a literal: the digits of a literal beyond a double too */
		SET(a, tiny);
		assert(asn_REAL_cmp_literal(&a, "1E-400") < 0);
		assert(asn_REAL_cmp_literal(&a, "1E-2000") > 0);
		assert(asn_REAL_cmp_literal(&a, "1E-300") < 0);
		assert(asn_REAL_cmp_literal(&a, "-1E-400") > 0);
		free(a.buf); SET(a, big);
		assert(asn_REAL_cmp_literal(&a, "1E400") > 0);
		assert(asn_REAL_cmp_literal(&a, "1E2000") < 0);
		assert(asn_REAL_cmp_literal(&a, "1E300") > 0);
		assert(asn_REAL_cmp_literal(&a, "-1E2000") > 0);
		free(a.buf);
	}
	return 0;
}
