/*
 * Parameterized instances with two or more plain numbers (Row 332).
 * See 467-param-actual-numbers-OK.asn1.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <I1.h>
#include <I2.h>
#include <I3.h>
#include <I4.h>
#include <R1.h>
#include <B1.h>
#include <S1.h>
#include <M1.h>

static int
check(asn_TYPE_descriptor_t *td, const void *sptr) {
	char errbuf[128];
	size_t len = sizeof(errbuf);
	return asn_check_constraints(td, sptr, errbuf, &len);
}

int
main(void) {
	I1_t i1 = 0;
	I2_t i2;
	I3_t i3 = 0;
	I4_t i4 = 0;
	R1_t r1 = 0.0;
	B1_t b1;
	S1_t s1;
	M1_t m1;
	uint8_t buf[16];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	I1_t *di1 = NULL;

	/* I1 ::= W { 2, 4 } => INTEGER (2..4) */
	i1 = 2;
	assert(check(&asn_DEF_I1, &i1) == 0);
	i1 = 4;
	assert(check(&asn_DEF_I1, &i1) == 0);
	i1 = 1;
	assert(check(&asn_DEF_I1, &i1) != 0);
	i1 = 5;
	assert(check(&asn_DEF_I1, &i1) != 0);

	i1 = 3;
	er = uper_encode_to_buffer(&asn_DEF_I1, NULL, &i1, buf, sizeof(buf));
	assert(er.encoded == 2);
	rv = uper_decode(NULL, &asn_DEF_I1, (void **)&di1, buf, 1, 0, 0);
	assert(rv.code == RC_OK);
	assert(di1 != NULL && *di1 == 3);
	ASN_STRUCT_FREE(asn_DEF_I1, di1);

	/* I2 ::= W4 { 1, 2, 3, 4 } */
	i2.x = 1;
	i2.y = 4;
	assert(check(&asn_DEF_I2, &i2) == 0);
	i2.x = 3;
	assert(check(&asn_DEF_I2, &i2) != 0);

	/* I3 ::= W { -5, -1 } */
	i3 = -3;
	assert(check(&asn_DEF_I3, &i3) == 0);
	i3 = 0;
	assert(check(&asn_DEF_I3, &i3) != 0);

	/* I4 ::= W { -2, 4 } */
	i4 = 0;
	assert(check(&asn_DEF_I4, &i4) == 0);
	i4 = -3;
	assert(check(&asn_DEF_I4, &i4) != 0);

	/* R1 ::= R { 1.5, 2.5 } */
	r1 = 2.0;
	assert(check(&asn_DEF_R1, &r1) == 0);

	memset(&b1, 0, sizeof(b1));
	memset(&s1, 0, sizeof(s1));
	memset(&m1, 0, sizeof(m1));
	assert(check(&asn_DEF_B1, &b1) == 0);
	assert(check(&asn_DEF_S1, &s1) == 0);
	assert(check(&asn_DEF_M1, &m1) == 0);

	return 0;
}
