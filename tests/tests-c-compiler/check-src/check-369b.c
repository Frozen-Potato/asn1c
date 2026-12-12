/*
 * Without -fwide-types a REAL is a C double. A range end beyond the range of
 * a double is above every double (X.680 12.9, 51.4.2 NOTE): PLUS-INFINITY is
 * the one value that is not below 1E400, MINUS-INFINITY the one that is not
 * above -1E400; and a single value beyond a double is the value of none.
 * See 369b-real-beyond-double-doubles-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <assert.h>

#include <asn_application.h>
#include <Single.h>
#include <Upper.h>
#include <Lower.h>
#include <NegLow.h>
#include <NegUp.h>
#include <TinyLo.h>
#include <TinyUp.h>

static int
ok(const asn_TYPE_descriptor_t *td, double v) {
	char eb[256];
	size_t el = sizeof(eb);
	double d = v;
	return asn_check_constraints(td, &d, eb, &el) == 0;
}

int
main(void) {
	assert(ok(&asn_DEF_Single, 5.0));
	assert(!ok(&asn_DEF_Single, DBL_MAX));	/* 1E400 is no double */
	assert(!ok(&asn_DEF_Single, INFINITY));

	assert(ok(&asn_DEF_Upper, 0.0));
	assert(ok(&asn_DEF_Upper, DBL_MAX));
	assert(!ok(&asn_DEF_Upper, INFINITY));
	assert(!ok(&asn_DEF_Upper, -1.0));

	assert(!ok(&asn_DEF_Lower, DBL_MAX));
	assert(!ok(&asn_DEF_Lower, 0.0));
	assert(ok(&asn_DEF_Lower, INFINITY));

	assert(ok(&asn_DEF_NegLow, -DBL_MAX));
	assert(ok(&asn_DEF_NegLow, 0.0));
	assert(!ok(&asn_DEF_NegLow, -INFINITY));
	assert(!ok(&asn_DEF_NegLow, 1.0));

	assert(ok(&asn_DEF_NegUp, -INFINITY));
	assert(!ok(&asn_DEF_NegUp, -DBL_MAX));
	assert(!ok(&asn_DEF_NegUp, 0.0));

	/* 1E-400 is above zero and below every positive double */
	assert(!ok(&asn_DEF_TinyLo, 0.0));
	assert(ok(&asn_DEF_TinyLo, 4.9406564584124654e-324));
	assert(ok(&asn_DEF_TinyLo, 1.0));
	assert(!ok(&asn_DEF_TinyLo, 2.0));
	assert(!ok(&asn_DEF_TinyLo, -1.0));

	assert(ok(&asn_DEF_TinyUp, 0.0));
	assert(ok(&asn_DEF_TinyUp, -1.0));
	assert(!ok(&asn_DEF_TinyUp, 4.9406564584124654e-324));
	return 0;
}
