/*
 * With -fwide-types the REAL { mantissa 1000000000000000055, base 10,
 * exponent -19 } in a constructed DEFAULT (see
 * 357-default-real-mantissa-digits-OK.asn1) is the base 10 value of those
 * digits, not the double they round to: a value of the digits 0.1 is not the
 * default and is written, the value of the digits of the default is
 * omitted (X.690 11.5).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Rec.h>

int
main(void) {
	Rec_t *r = 0;
	uint8_t out[128];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	/* an empty SEQUENCE: the DEFAULT is the value of the member */
	rv = asn_decode(0, ATS_DER, &asn_DEF_Rec, (void **)&r, "\x30\x00", 2);
	assert(rv.code == RC_OK && r && r->a);
	assert(asn_REAL_equals_decimal(&r->a->r, "0.1000000000000000055"));
	assert(!asn_REAL_equals_decimal(&r->a->r, "0.1"));

	/* the default is left out */
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_Rec, r, out, sizeof(out));
	assert(er.encoded == 2 && !memcmp(out, "\x30\x00", 2));

	/* another number of the same double is not the default */
	assert(asn_REAL_set_decimal(&r->a->r, "0.1", 3) == 0);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_Rec, r, out, sizeof(out));
	assert(er.encoded > 2);
	ASN_STRUCT_FREE(asn_DEF_Rec, r);
	return 0;
}
