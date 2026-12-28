/*
 * A dummy reference of an object which starts an object set written in place:
 * the set has the actual parameter (X.683 9.7).
 * See 2472-dummy-object-set-first-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>

static int
permitted(const asn_TYPE_descriptor_t *td, unsigned char v) {
	/* SEQUENCE { i [0] INTEGER } */
	unsigned char ber[5] = {0x30, 0x03, 0x80, 0x01, 0};
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	void *st = 0;
	asn_dec_rval_t rv;
	int ret;

	ber[4] = v;
	rv = ber_decode(0, td, &st, ber, sizeof(ber));
	assert(rv.code == RC_OK);
	ret = asn_check_constraints(td, st, errbuf, &errlen) == 0;
	ASN_STRUCT_FREE(*td, st);
	return ret;
}

int
main(void) {
	assert(permitted(&asn_DEF_A, 1));
	assert(!permitted(&asn_DEF_A, 2));
	assert(permitted(&asn_DEF_B, 1));
	assert(permitted(&asn_DEF_B, 2));
	assert(!permitted(&asn_DEF_B, 3));
	assert(permitted(&asn_DEF_C, 2));
	assert(permitted(&asn_DEF_C, 7));
	assert(!permitted(&asn_DEF_C, 1));
	assert(permitted(&asn_DEF_D, 7));
	assert(!permitted(&asn_DEF_D, 1));
	assert(permitted(&asn_DEF_E, 2));
	assert(!permitted(&asn_DEF_E, 1));
	return 0;
}
