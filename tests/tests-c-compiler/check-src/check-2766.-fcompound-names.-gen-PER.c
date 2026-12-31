/*
 * The governor of a dummy reference is a dummy reference which stands
 * after it, "P{CL:o, CL}" (X.683 8.4).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>

#define	OK(T, st)	(asn_check_constraints(&asn_DEF_##T, st, NULL, NULL) == 0)

int
main() {
	T1_t t1;
	T2_t t2;
	T3_t t3;
	T4_t t4;
	T5_t t5;
	T6_t t6;
	int v;

	memset(&t1, 0, sizeof(t1));
	memset(&t2, 0, sizeof(t2));
	memset(&t3, 0, sizeof(t3));
	memset(&t4, 0, sizeof(t4));
	memset(&t5, 0, sizeof(t5));
	memset(&t6, 0, sizeof(t6));

	for(v = -1; v <= 12; v++) {
		t1.g = v;
		t2.g = v;
		t3.g = v;
		t4.a = v;
		t6.a = v;
		assert(OK(T1, &t1) == (v >= 0 && v <= 4));
		assert(OK(T2, &t2) == (v >= 0 && v <= 4));
		assert(OK(T3, &t3) == (v == 2 || v == 4));
		assert(OK(T4, &t4) == (v >= 0 && v <= 7));
		assert(OK(T6, &t6) == (v == 1 || v == 3));
	}

	/* DEFAULT n: an absent member is the value 5 */
	assert(t5.a == NULL);
	assert(OK(T5, &t5));
	return 0;
}
