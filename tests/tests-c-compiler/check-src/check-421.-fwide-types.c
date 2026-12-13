/*
 * With -fwide-types a DEFAULT of a constructed type whose inner REAL is beyond
 * the range of a double ({ r 1E400 }, { r { mantissa 1, base 10, exponent
 * 10^23 } }) is the exact value: a value equal to it is not encoded (X.690
 * 11.5), a value one digit away is, and an absent member decodes to the
 * DEFAULT. Without -fwide-types such a DEFAULT is refused with a message
 * (check-real-literal.sh), it is never dropped. See
 * 421-real-default-constructed-beyond-OK.asn1.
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

static void
with_s(S_t **sp, const char *text) {
	*sp = calloc(1, sizeof(**sp));
	assert(*sp);
	assert(asn_REAL_set_decimal(&(*sp)->r, text, strlen(text)) == 0);
}

int
main(void) {
	uint8_t none[256], same[256], other[256];
	size_t nnone, nsame, nother;
	asn_dec_rval_t rv;
	A_t a;
	B_t b;
	A_t *ap = 0;
	B_t *bp = 0;

	/* A: DEFAULT { r 1E400 } */
	memset(&a, 0, sizeof(a));
	asn_long2INTEGER(&a.x, 5);
	nnone = DER(asn_DEF_A, &a, none);
	with_s(&a.s, "1E400");
	nsame = DER(asn_DEF_A, &a, same);
	assert(nsame == nnone && memcmp(none, same, nnone) == 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_A, &a);
	memset(&a, 0, sizeof(a));
	asn_long2INTEGER(&a.x, 5);
	with_s(&a.s, "1E401");
	nother = DER(asn_DEF_A, &a, other);
	assert(nother > nnone);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_A, &a);
	memset(&a, 0, sizeof(a));
	asn_long2INTEGER(&a.x, 5);
	with_s(&a.s, "1.0000000000000000001E400");
	nother = DER(asn_DEF_A, &a, other);
	assert(nother > nnone);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_A, &a);
	rv = ber_decode(0, &asn_DEF_A, (void **)&ap, none, nnone);
	assert(rv.code == RC_OK && ap->s);
	assert(asn_REAL_equals_decimal(&ap->s->r, "1E400"));
	assert(!asn_REAL_equals_decimal(&ap->s->r, "1E401"));
	ASN_STRUCT_FREE(asn_DEF_A, ap);

	/* B: DEFAULT { r { mantissa 1, base 10, exponent 10^23 } } */
	memset(&b, 0, sizeof(b));
	asn_long2INTEGER(&b.x, 5);
	nnone = DER(asn_DEF_B, &b, none);
	with_s(&b.s, "1E100000000000000000000000");
	nsame = DER(asn_DEF_B, &b, same);
	assert(nsame == nnone && memcmp(none, same, nnone) == 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_B, &b);
	memset(&b, 0, sizeof(b));
	asn_long2INTEGER(&b.x, 5);
	with_s(&b.s, "1E100000000000000000000001");
	nother = DER(asn_DEF_B, &b, other);
	assert(nother > nnone);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_B, &b);
	rv = ber_decode(0, &asn_DEF_B, (void **)&bp, none, nnone);
	assert(rv.code == RC_OK && bp->s);
	assert(asn_REAL_equals_decimal(&bp->s->r, "1E100000000000000000000000"));
	ASN_STRUCT_FREE(asn_DEF_B, bp);
	return 0;
}
