/*
 * With -fwide-types a REAL { mantissa M, base 10, exponent E } of a
 * constructed DEFAULT is the base 10 value of M and E as written, also when
 * it is beyond the range of a double (X.680 21.3, 21.8). See
 * 372-default-real-braces-beyond-double-OK.asn1.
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
	Rec_t *rec = 0;
	const char *empty = "<Rec></Rec>";
	asn_dec_rval_t rv;
	uint8_t der[64];
	asn_enc_rval_t er;

	rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_Rec, (void **)&rec, empty,
	                strlen(empty));
	assert(rv.code == RC_OK && rec && rec->a && rec->b);
	assert(asn_REAL_equals_decimal(&rec->a->r, "1E400"));
	assert(!asn_REAL_equals_decimal(&rec->a->r, "1E401"));
	assert(asn_REAL_equals_decimal(&rec->b->r, "25E-1000"));
	/* both are their DEFAULTs: nothing is encoded */
	er = der_encode_to_buffer(&asn_DEF_Rec, rec, der, sizeof(der));
	assert(er.encoded == 2 && der[0] == 0x30 && der[1] == 0);
	assert(asn_REAL_set_decimal(&rec->a->r, "1E401", 5) == 0);
	er = der_encode_to_buffer(&asn_DEF_Rec, rec, der, sizeof(der));
	assert(er.encoded > 2);
	ASN_STRUCT_FREE(asn_DEF_Rec, rec);
	return 0;
}
