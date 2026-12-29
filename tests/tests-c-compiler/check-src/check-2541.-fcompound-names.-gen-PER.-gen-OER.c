/*
 * A parameterized type given a value set which is a C type of its own has a
 * name of its own, and checks the values of the set (X.683 9.7).
 */
#undef	NDEBUG
#include <stdio.h>
#include <assert.h>

#include <V.h>
#include <R.h>
#include <R2.h>
#include <R3.h>
#include <All.h>

static int
check(const asn_TYPE_descriptor_t *td, const void *sptr) {
	char err[200];
	size_t len = sizeof(err);
	return asn_check_constraints(td, sptr, err, &len);
}

int
main() {
	R_t r = {0};
	R2_t r2 = {0};
	R3_t r3 = {0};
	V_t v = 5;

	assert(check(&asn_DEF_V, &v) == 0);
	r.a = 5;
	assert(check(&asn_DEF_R, &r) == 0);
	r.a = 2;
	assert(check(&asn_DEF_R, &r) != 0);
	r2.a = 6;
	assert(check(&asn_DEF_R2, &r2) == 0);
	r2.a = 5;
	assert(check(&asn_DEF_R2, &r2) != 0);
	r3.a = 1;
	assert(check(&asn_DEF_R3, &r3) == 0);
	r3.a = 2;
	assert(check(&asn_DEF_R3, &r3) != 0);
	assert(asn_DEF_All.elements_count == 5);

	return 0;
}
