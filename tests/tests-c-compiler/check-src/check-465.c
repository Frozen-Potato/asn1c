/*
 * Constructed and constrained Type as parameter governor (Row 327).
 * See 465-param-gov-type-OK.asn1.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <I2.h>
#include <I4.h>

static int
check(asn_TYPE_descriptor_t *td, const void *sptr) {
	char errbuf[128];
	size_t len = sizeof(errbuf);
	return asn_check_constraints(td, sptr, errbuf, &len);
}

int
main(void) {
	I2_t v2;
	I4_t v4;

	/* I2 ::= F2 { 3 } => INTEGER (3..5) */
	v2 = 3;
	assert(check(&asn_DEF_I2, &v2) == 0);
	v2 = 5;
	assert(check(&asn_DEF_I2, &v2) == 0);
	v2 = 2;
	assert(check(&asn_DEF_I2, &v2) != 0);
	v2 = 6;
	assert(check(&asn_DEF_I2, &v2) != 0);

	/* I4 ::= F4 { 2 } => INTEGER (2..10) */
	v4 = 2;
	assert(check(&asn_DEF_I4, &v4) == 0);
	v4 = 10;
	assert(check(&asn_DEF_I4, &v4) == 0);
	v4 = 1;
	assert(check(&asn_DEF_I4, &v4) != 0);

	return 0;
}
