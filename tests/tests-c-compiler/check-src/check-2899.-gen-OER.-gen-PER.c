/*
 * X.696 12.1: the OER format of a REAL type follows the effective value
 * constraints of its mantissa, base and exponent.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <R2.h>
#include <R3.h>
#include <R4.h>
#include <R9.h>
#include <R10.h>
#include <R12.h>
#include <R19.h>
#include <S.h>

/* octets: 4 binary32, 8 binary64, 0 length and DER content (12.4) */
static int
check(const asn_TYPE_descriptor_t *td, const void *st, int octets) {
	unsigned char buf[64];
	void *dec = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, td, st,
		buf, sizeof(buf));
	int ok;

	if(er.encoded <= 0) return 0;
	rv = asn_decode(0, ATS_CANONICAL_OER, td, &dec, buf, er.encoded);
	ok = rv.code == RC_OK && (size_t)rv.consumed == (size_t)er.encoded
	     && !td->op->compare_struct(td, st, dec)
	     && (octets ? er.encoded == octets : buf[0] == er.encoded - 1);
	if(!ok)
		fprintf(stderr, "%s: %d octets\n", td->name, (int)er.encoded);
	ASN_STRUCT_FREE(*td, dec);
	return ok;
}

int
main(void) {
	int m, e;
	int ok = 1;

	/* every value of the types is a value of them */
	for(m = -9; m <= 9; m++) {
		for(e = -2; e <= 2; e++) {
			double d = e < 0 ? m / (double)(1 << -e)
					 : m * (double)(1 << e);
			float f = (float)d;
			S_t s;

			memset(&s, 0, sizeof(s));
			s.b = d;	/* a float: binary32, as its constraints */
			s.c = d;	/* R8 is a double, sent as binary32 */
			s.f = f;
			ok &= check(&asn_DEF_R2, &f, 4);
			ok &= check(&asn_DEF_R3, &d, 8);
			ok &= check(&asn_DEF_R4, &f, 4);
			ok &= check(&asn_DEF_R9, &f, 4);
			ok &= check(&asn_DEF_R19, &f, 4);
			ok &= check(&asn_DEF_R10, &d, 0);
			ok &= check(&asn_DEF_R12, &d, 0);
			ok &= check(&asn_DEF_S, &s, 12);
		}
	}
	assert(ok);
	return 0;
}
