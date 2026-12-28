/*
 * WITH COMPONENTS of REAL: which values are permitted (X.680 21.5, 50.2,
 * 51.8). See 2470-real-inner-parts-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <math.h>
#include <assert.h>

#include <asn_application.h>
#include <Contained.h>
#include <Gaps.h>
#include <AllExcept.h>
#include <Except.h>
#include <Numbers.h>
#include <Both.h>
#include <NotBase10.h>

static void
check(const asn_TYPE_descriptor_t *td, double d, int permitted) {
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	int got = asn_check_constraints(td, &d, errbuf, &errlen) == 0;

	if(got != permitted) {
		fprintf(stderr, "%s %g: %d, expected %d\n",
			td->name, d, got, permitted);
		assert(got == permitted);
	}
}

int
main(void) {
	check(&asn_DEF_Contained, 5, 1);
	check(&asn_DEF_Contained, 40, 1);	/* 5 x 2^3 */
	check(&asn_DEF_Contained, 11, 0);
	check(&asn_DEF_Contained, 0, 0);
	check(&asn_DEF_Contained, INFINITY, 0);

	check(&asn_DEF_Gaps, 3, 1);
	check(&asn_DEF_Gaps, 9, 1);
	check(&asn_DEF_Gaps, 7, 0);

	check(&asn_DEF_AllExcept, 11, 0);
	/* a double has no base: 22 may be the base 10 value, mantissa 22 */
	check(&asn_DEF_AllExcept, 22, 1);
	check(&asn_DEF_AllExcept, 13, 1);
	check(&asn_DEF_AllExcept, 0.0, 1);
	check(&asn_DEF_AllExcept, -0.0, 1);
	check(&asn_DEF_AllExcept, INFINITY, 1);
	check(&asn_DEF_AllExcept, -INFINITY, 1);
	check(&asn_DEF_AllExcept, NAN, 1);

	check(&asn_DEF_Except, 9, 1);
	check(&asn_DEF_Except, 11, 0);
	check(&asn_DEF_Except, 23, 0);
	check(&asn_DEF_Except, 0, 0);

	check(&asn_DEF_Numbers, 10, 1);
	check(&asn_DEF_Numbers, 101, 1);
	check(&asn_DEF_Numbers, 100.5, 1);
	check(&asn_DEF_Numbers, 201, 0);	/* mantissa 201 */
	check(&asn_DEF_Numbers, 11, 0);

	/* 2^3 is 1 x 2^3 and 8 x 2^0: a value of both sets */
	check(&asn_DEF_Both, 4, 1);
	check(&asn_DEF_Both, 8, 1);
	check(&asn_DEF_Both, 3, 0);

	/* a double has no base: it may be the base 2 value */
	check(&asn_DEF_NotBase10, 5, 1);
	check(&asn_DEF_NotBase10, 0, 1);

	return 0;
}
