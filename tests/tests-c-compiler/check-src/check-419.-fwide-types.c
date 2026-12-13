/*
 * With -fwide-types a REAL DEFAULT { mantissa M, base 2, exponent E } with any
 * exponent (2^50000, 2^-50000, 2^(10^16) and their kind) is the exact value:
 * the subtype of its member (X.680 21.5, 51.4.2) is judged by M and E, a value
 * equal to it is not encoded in DER (X.690 11.5), another one is, and an
 * absent member decodes to its DEFAULT. See 419-real-default-base2-huge-
 * exponent-OK.asn1 and 419b to 419e (the fixer refuses those).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>

/* the content octets of a base 2 value */
static const uint8_t oa[] = { 0x82, 0x00, 0xC3, 0x50, 0x01 };		/* 2^50000 */
static const uint8_t ob[] = { 0x82, 0xFF, 0x3C, 0xB0, 0x01 };		/* 2^-50000 */
static const uint8_t oc[] = { 0x83, 0x07, 0x23, 0x86, 0xF2, 0x6F, 0xC1, 0x00, 0x00, 0x01 };	/* 2^(10^16) */
static const uint8_t od[] = { 0xC2, 0x00, 0xC3, 0x50, 0x03 };		/* -3 x 2^50000 */
static const uint8_t oe[] = { 0x80, 0x14, 0x56, 0xBC, 0x75, 0xE2, 0xD6, 0x31 };	/* 1.25E19 x 2^3 */
static const uint8_t of[] = { 0x83, 0x07, 0xDC, 0x79, 0x0D, 0x90, 0x3F, 0x00, 0x00, 0x07 };	/* 7 x 2^-(10^16) */

static REAL_t *
mk(const uint8_t *o, size_t n) {
	REAL_t *r = calloc(1, sizeof(*r));
	assert(r);
	r->buf = MALLOC(n + 1);
	assert(r->buf);
	memcpy(r->buf, o, n);
	r->buf[n] = 0;
	r->size = n;
	return r;
}
#define	MK(a)	mk(a, sizeof(a))

static size_t
der(const T_t *s, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = der_encode_to_buffer(&asn_DEF_T, s, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return (size_t)er.encoded;
}

static int
is(const REAL_t *r, const uint8_t *o, size_t n) {
	return r && r->size == n && memcmp(r->buf, o, n) == 0;
}

static void
fresh(T_t *s) {
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_T, s);
	memset(s, 0, sizeof(*s));
	asn_long2INTEGER(&s->g, 5);
}

int
main(void) {
	T_t s;
	uint8_t none[512], same[512], other[512];
	size_t nnone, nsame, nother;
	T_t *dp = 0;
	asn_dec_rval_t rv;
	char eb[200];
	size_t el = sizeof(eb);

	memset(&s, 0, sizeof(s));
	asn_long2INTEGER(&s.g, 5);
	nnone = der(&s, none, sizeof(none));

	/* each member equal to its DEFAULT: not encoded */
	s.a = MK(oa); s.b = MK(ob); s.c = MK(oc);
	s.d = MK(od); s.e = MK(oe); s.f = MK(of);
	nsame = der(&s, same, sizeof(same));
	assert(nsame == nnone && memcmp(none, same, nnone) == 0);
	assert(asn_check_constraints(&asn_DEF_T, &s, eb, &el) == 0);

	/* the value one step away (2^50001, 3 x 2^50000 ...) is not the DEFAULT */
	{
		static const uint8_t a1[] = { 0x82, 0x00, 0xC3, 0x51, 0x01 };
		static const uint8_t c1[] = { 0x83, 0x07, 0x23, 0x86, 0xF2, 0x6F, 0xC1, 0x00, 0x01, 0x01 };
		static const uint8_t f1[] = { 0x83, 0x07, 0xDC, 0x79, 0x0D, 0x90, 0x3F, 0x00, 0x00, 0x09 };
		fresh(&s); s.a = MK(a1);
		nother = der(&s, other, sizeof(other));
		assert(nother > nnone);
		fresh(&s); s.c = MK(c1);
		nother = der(&s, other, sizeof(other));
		assert(nother > nnone);
		fresh(&s); s.f = MK(f1);
		nother = der(&s, other, sizeof(other));
		assert(nother > nnone);
	}

	/* absent members decode to their DEFAULT values, exactly */
	rv = ber_decode(0, &asn_DEF_T, (void **)&dp, none, nnone);
	assert(rv.code == RC_OK);
	assert(is(dp->a, oa, sizeof(oa)) && is(dp->b, ob, sizeof(ob)));
	assert(is(dp->c, oc, sizeof(oc)) && is(dp->d, od, sizeof(od)));
	assert(is(dp->e, oe, sizeof(oe)) && is(dp->f, of, sizeof(of)));
	assert(asn_check_constraints(&asn_DEF_T, dp, eb, &el) == 0);
	ASN_STRUCT_FREE(asn_DEF_T, dp);

	/* a value outside the subtype of its member is refused at run time */
	{
		static const uint8_t out[] = { 0x82, 0x00, 0xEA, 0x61, 0x01 };	/* 2^60001 */
		fresh(&s); s.a = MK(out);
		el = sizeof(eb);
		assert(asn_check_constraints(&asn_DEF_T, &s, eb, &el) != 0);
	}
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_T, &s);
	return 0;
}
