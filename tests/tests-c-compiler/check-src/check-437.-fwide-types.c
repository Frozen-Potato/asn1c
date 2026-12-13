/*
 * With -fwide-types a DEFAULT of a constructed type whose inner REAL is
 * written in base 2 keeps its base (X.680 21.3 NOTE): a base 2 value equal to
 * the DEFAULT is not encoded (X.690 11.5), a base 10 value of the same number
 * is, and an absent member decodes to the base 2 value, also beyond a
 * double. See 437-real-default-constructed-base2-wide-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>

static size_t
der(const asn_TYPE_descriptor_t *td, const void *s, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = der_encode_to_buffer(td, s, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return (size_t)er.encoded;
}
#define	DER(td, s, buf)	der(&td, s, buf, sizeof(buf))

static S_t *
with_b2(double d) {
	S_t *s = calloc(1, sizeof(*s));
	assert(s && asn_double2REAL(&s->r, d) == 0);
	return s;
}

static S_t *
with_b10(const char *text) {
	S_t *s = calloc(1, sizeof(*s));
	assert(s && asn_REAL_set_decimal(&s->r, text, strlen(text)) == 0);
	return s;
}

int
main(void) {
	uint8_t none[256], other[256];
	size_t nnone, nother;
	asn_dec_rval_t rv;
	A_t a, *ap = 0;
	B_t b, *bp = 0;
	/* 3 x 2^5000 */
	static const uint8_t m3e5000[] = { 0x81, 0x13, 0x88, 0x03 };

	/* A: DEFAULT { r { mantissa 1, base 2, exponent 5 } } */
	memset(&a, 0, sizeof(a));
	asn_long2INTEGER(&a.x, 5);
	nnone = DER(asn_DEF_A, &a, none);
	a.s = with_b2(32.0);
	nother = DER(asn_DEF_A, &a, other);
	assert(nother == nnone && memcmp(none, other, nnone) == 0);
	ASN_STRUCT_FREE(asn_DEF_S, a.s);
	a.s = with_b10("32");	/* the same number, another value: encoded */
	nother = DER(asn_DEF_A, &a, other);
	assert(nother > nnone);
	ASN_STRUCT_FREE(asn_DEF_S, a.s);
	a.s = with_b2(33.0);
	nother = DER(asn_DEF_A, &a, other);
	assert(nother > nnone);
	ASN_STRUCT_FREE(asn_DEF_S, a.s);
	a.s = 0;
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_A, &a);
	rv = ber_decode(0, &asn_DEF_A, (void **)&ap, none, nnone);
	assert(rv.code == RC_OK && ap->s);
	assert(asn_REAL_is_base2(&ap->s->r));
	{
		REAL_t *w = calloc(1, sizeof(*w));
		assert(w && asn_double2REAL(w, 32.0) == 0);
		assert(REAL_compare(&asn_DEF_REAL, &ap->s->r, w) == 0);
		ASN_STRUCT_FREE(asn_DEF_REAL, w);
	}
	ASN_STRUCT_FREE(asn_DEF_A, ap);

	/* B: DEFAULT { r { mantissa 3, base 2, exponent 5000 } }, beyond a double */
	memset(&b, 0, sizeof(b));
	asn_long2INTEGER(&b.x, 5);
	nnone = DER(asn_DEF_B, &b, none);
	b.s = calloc(1, sizeof(*b.s));
	assert(b.s);
	b.s->r.buf = malloc(sizeof(m3e5000) + 1);
	assert(b.s->r.buf);
	memcpy(b.s->r.buf, m3e5000, sizeof(m3e5000));
	b.s->r.buf[sizeof(m3e5000)] = 0;
	b.s->r.size = sizeof(m3e5000);
	nother = DER(asn_DEF_B, &b, other);
	assert(nother == nnone && memcmp(none, other, nnone) == 0);
	b.s->r.buf[3] = 0x05;	/* 5 x 2^5000 */
	nother = DER(asn_DEF_B, &b, other);
	assert(nother > nnone);
	ASN_STRUCT_FREE(asn_DEF_S, b.s);
	b.s = 0;
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_B, &b);
	rv = ber_decode(0, &asn_DEF_B, (void **)&bp, none, nnone);
	assert(rv.code == RC_OK && bp->s);
	assert(asn_REAL_is_base2(&bp->s->r));
	assert(bp->s->r.size == sizeof(m3e5000)
	       && memcmp(bp->s->r.buf, m3e5000, sizeof(m3e5000)) == 0);
	ASN_STRUCT_FREE(asn_DEF_B, bp);
	return 0;
}
