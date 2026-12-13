/*
 * Minus zero vs plus zero in REAL ValueRange (X.680 51.4.2 NOTE).
 * See 493-real-neg-zero-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <RTwoZero.h>
#include <RNegZeroOnly.h>
#include <RPosZeroToOne.h>
#include <RB2.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	RTwoZero_t r2;
	RNegZeroOnly_t rn;
	RPosZeroToOne_t rp;
	RB2_t rb2;

	r2 = -0.0; assert(chk(&asn_DEF_RTwoZero, &r2) == 0);
	r2 = +0.0; assert(chk(&asn_DEF_RTwoZero, &r2) == 0);
	r2 = -0.5; assert(chk(&asn_DEF_RTwoZero, &r2) != 0);
	r2 = +0.5; assert(chk(&asn_DEF_RTwoZero, &r2) != 0);

	rn = -0.0; assert(chk(&asn_DEF_RNegZeroOnly, &rn) == 0);
	rn = +0.0; assert(chk(&asn_DEF_RNegZeroOnly, &rn) != 0);

	rp = +0.0; assert(chk(&asn_DEF_RPosZeroToOne, &rp) == 0);
	rp = +0.5; assert(chk(&asn_DEF_RPosZeroToOne, &rp) == 0);
	rp = -0.0; assert(chk(&asn_DEF_RPosZeroToOne, &rp) != 0);

	rb2 = +0.0; assert(chk(&asn_DEF_RB2, &rb2) == 0);
	rb2 = +0.5; assert(chk(&asn_DEF_RB2, &rb2) == 0);

	return 0;
}
