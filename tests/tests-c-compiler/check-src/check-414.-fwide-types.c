/*
 * With -fwide-types a REAL DEFAULT { mantissa M, base 10, exponent E } whose
 * exponent has more than 18 digits is a DEFAULT as exact as its digits: a value
 * equal to it is not encoded (X.690 11.5), a value that differs from it by one
 * in the last digit is, and the DEFAULT is the value of an absent member.
 * See 414-real-default-huge-exponent-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Dflt.h>

static REAL_t *
dec(const char *text) {
	REAL_t *r = calloc(1, sizeof(*r));
	assert(r);
	assert(asn_REAL_set_decimal(r, text, strlen(text)) == 0);
	return r;
}

static size_t
der(const Dflt_t *s, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = der_encode_to_buffer(&asn_DEF_Dflt, s, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return (size_t)er.encoded;
}

int
main(void) {
	Dflt_t s;
	uint8_t none[256], same[256], other[256];
	size_t nnone, nsame, nother;
	Dflt_t *dp = 0;
	asn_dec_rval_t rv;

	memset(&s, 0, sizeof(s));
	asn_long2INTEGER(&s.d, 5);
	nnone = der(&s, none, sizeof(none));

	/* each member equal to its DEFAULT: not encoded */
	s.a = dec("1E100000000000000000000000");
	s.b = dec("7E-100000000000000000000000");
	s.c = dec("12345678901234567890123456789E1000000000000000000");
	nsame = der(&s, same, sizeof(same));
	assert(nsame == nnone && memcmp(none, same, nnone) == 0);

	/* the same number written another way is the same value */
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Dflt, &s);
	memset(&s, 0, sizeof(s));
	asn_long2INTEGER(&s.d, 5);
	s.a = dec("10E99999999999999999999999");
	nsame = der(&s, same, sizeof(same));
	assert(nsame == nnone && memcmp(none, same, nnone) == 0);

	/* one digit of the exponent more or less: another value, encoded */
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Dflt, &s);
	memset(&s, 0, sizeof(s));
	asn_long2INTEGER(&s.d, 5);
	s.a = dec("1E100000000000000000000001");
	nother = der(&s, other, sizeof(other));
	assert(nother > nnone);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Dflt, &s);
	memset(&s, 0, sizeof(s));
	asn_long2INTEGER(&s.d, 5);
	s.c = dec("12345678901234567890123456788E1000000000000000000");
	nother = der(&s, other, sizeof(other));
	assert(nother > nnone);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Dflt, &s);

	/* absent members decode to their DEFAULT values */
	rv = ber_decode(0, &asn_DEF_Dflt, (void **)&dp, none, nnone);
	assert(rv.code == RC_OK);
	assert(dp->a && asn_REAL_equals_decimal(dp->a, "1E100000000000000000000000"));
	assert(dp->b && asn_REAL_equals_decimal(dp->b, "7E-100000000000000000000000"));
	assert(dp->c && asn_REAL_equals_decimal(dp->c,
		"12345678901234567890123456789E1000000000000000000"));
	assert(!asn_REAL_equals_decimal(dp->a, "1E100000000000000000000001"));
	ASN_STRUCT_FREE(asn_DEF_Dflt, dp);
	return 0;
}
