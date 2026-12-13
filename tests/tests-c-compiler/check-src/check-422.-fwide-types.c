/*
 * With -fwide-types a REAL DEFAULT { mantissa M, base 2, exponent E } with an
 * exponent of up to 17 digits is the exact value: a value equal to it is not
 * encoded in DER (X.690 11.5), the next one is, with the exponent in 8 octets
 * behind a length octet (X.690 8.5.7.4), and an absent member decodes to the
 * DEFAULT. See 422-real-default-base2-huge-exponent-wide-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>

static const uint8_t oa[] = { 0x83, 0x08, 0x00, 0xB1, 0xA2, 0xBC, 0x2E, 0xC5, 0x00, 0x00, 0x01 };
static const uint8_t oa1[] = { 0x83, 0x08, 0x00, 0xB1, 0xA2, 0xBC, 0x2E, 0xC5, 0x00, 0x01, 0x01 };
static const uint8_t ob[] = { 0x83, 0x06, 0xF6, 0xE7, 0xB1, 0x8D, 0x60, 0x00, 0x03 };
static const uint8_t oc[] = { 0x83, 0x06, 0x5A, 0xF3, 0x10, 0x7A, 0x40, 0x00, 0x01 };

static void
mk(REAL_t *r, const uint8_t *o, size_t n) {
	r->buf = MALLOC(n + 1);
	assert(r->buf);
	memcpy(r->buf, o, n);
	r->buf[n] = 0;
	r->size = n;
}
#define	MK(r, a)	mk(r, a, sizeof(a))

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

static int
has(const uint8_t *buf, size_t n, const uint8_t *o, size_t k) {
	size_t i;
	for(i = 0; i + k <= n; i++)
		if(memcmp(buf + i, o, k) == 0) return 1;
	return 0;
}

int
main(void) {
	T_t s;
	uint8_t none[256], same[256], other[256];
	size_t nnone, nsame, nother;
	T_t *dp = 0;
	asn_dec_rval_t rv;
	char eb[200];
	size_t el = sizeof(eb);

	memset(&s, 0, sizeof(s));
	asn_long2INTEGER(&s.d, 5);
	nnone = der(&s, none, sizeof(none));

	/* equal to the DEFAULT: not encoded */
	s.a = calloc(1, sizeof(*s.a)); MK(s.a, oa);
	s.b = calloc(1, sizeof(*s.b)); MK(s.b, ob);
	s.c = calloc(1, sizeof(*s.c)); MK(s.c, oc);
	nsame = der(&s, same, sizeof(same));
	assert(nsame == nnone && memcmp(none, same, nnone) == 0);
	assert(asn_check_constraints(&asn_DEF_T, &s, eb, &el) == 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_T, &s);

	/* 2^(5E16 + 1): encoded, its exponent field of 8 octets behind its length octet */
	memset(&s, 0, sizeof(s));
	asn_long2INTEGER(&s.d, 5);
	s.a = calloc(1, sizeof(*s.a)); MK(s.a, oa1);
	nother = der(&s, other, sizeof(other));
	assert(nother > nnone);
	assert(has(other, nother, oa1, sizeof(oa1)));
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_T, &s);

	/* absent members decode to their DEFAULT, exactly */
	rv = ber_decode(0, &asn_DEF_T, (void **)&dp, none, nnone);
	assert(rv.code == RC_OK);
	assert(is(dp->a, oa, sizeof(oa)) && is(dp->b, ob, sizeof(ob)));
	assert(is(dp->c, oc, sizeof(oc)));
	assert(asn_check_constraints(&asn_DEF_T, dp, eb, &el) == 0);
	ASN_STRUCT_FREE(asn_DEF_T, dp);
	return 0;
}
