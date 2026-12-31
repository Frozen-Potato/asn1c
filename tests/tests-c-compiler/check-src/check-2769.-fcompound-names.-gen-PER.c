/*
 * A class written with a module name as the actual parameter of a dummy
 * class, "P{N.D}" (X.683 9.5, X.681 8).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>

#define	OK(T, st)	(asn_check_constraints(&asn_DEF_##T, st, NULL, NULL) == 0)

int
main() {
	T1_t t1;
	T2_t t2;
	T3_t t3;
	T4_t t4;
	int v;

	memset(&t1, 0, sizeof(t1));
	memset(&t2, 0, sizeof(t2));
	memset(&t3, 0, sizeof(t3));
	memset(&t4, 0, sizeof(t4));

	for(v = -1; v <= 12; v++) {
		t1.t = v;
		t2.g = v;
		t3.g = v;
		t4.g = v;
		assert(OK(T1, &t1));
		assert(OK(T2, &t2) == (v >= 0 && v <= 4));
		assert(OK(T3, &t3) == (v >= 0 && v <= 7));
		assert(OK(T4, &t4) == (v == 4 || v == 5));
	}
	return 0;
}
