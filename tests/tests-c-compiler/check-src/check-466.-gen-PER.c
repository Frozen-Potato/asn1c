/*
 * Value set parameter used as a constraint (Row 328).
 * See 466-param-valueset-OK.asn1.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>

static int
check(asn_TYPE_descriptor_t *td, const void *sptr) {
	char errbuf[128];
	size_t len = sizeof(errbuf);
	return asn_check_constraints(td, sptr, errbuf, &len);
}

int
main(void) {
	A_t a = 0;
	B_t b;
	C_t c = 0;
	D_t d = 0;
	E_t e = 0;
	uint8_t buf[16];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	A_t *da = NULL;

	/* A ::= VS { {1..3} } */
	a = 1;
	assert(check(&asn_DEF_A, &a) == 0);
	a = 3;
	assert(check(&asn_DEF_A, &a) == 0);
	a = 0;
	assert(check(&asn_DEF_A, &a) != 0);
	a = 4;
	assert(check(&asn_DEF_A, &a) != 0);

	/* PER bounds: 1..3 fits in 2 bits (1 byte) */
	a = 2;
	er = uper_encode_to_buffer(&asn_DEF_A, NULL, &a, buf, sizeof(buf));
	assert(er.encoded == 2);
	rv = uper_decode(NULL, &asn_DEF_A, (void **)&da, buf, 1, 0, 0);
	assert(rv.code == RC_OK);
	assert(da != NULL && *da == 2);
	ASN_STRUCT_FREE(asn_DEF_A, da);

	/* B ::= VS2 { {1..3} } */
	b.a = 2;
	assert(check(&asn_DEF_B, &b) == 0);
	b.a = 4;
	assert(check(&asn_DEF_B, &b) != 0);

	/* C ::= VS3 { {1..3} } => (1..3 | 7) */
	c = 1;
	assert(check(&asn_DEF_C, &c) == 0);
	c = 7;
	assert(check(&asn_DEF_C, &c) == 0);
	c = 5;
	assert(check(&asn_DEF_C, &c) != 0);

	/* D ::= VS { {v} } where v = 2 */
	d = 2;
	assert(check(&asn_DEF_D, &d) == 0);
	d = 3;
	assert(check(&asn_DEF_D, &d) != 0);

	/* E ::= VS { NamedSet } where NamedSet = { 1..3 } */
	e = 3;
	assert(check(&asn_DEF_E, &e) == 0);
	e = 4;
	assert(check(&asn_DEF_E, &e) != 0);

	return 0;
}
