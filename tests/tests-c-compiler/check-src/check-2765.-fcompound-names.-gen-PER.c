/*
 * A field of a dummy object at the top of a parameterized definition,
 * "P{C:ob} ::= INTEGER (0..ob.&v)", and in actual parameters,
 * "Q{C:ob} ::= N{ob.&v}" (X.681 15.1, X.683 8.3).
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
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <T10.h>
#include <T11.h>
#include <T12.h>

/* Of -1..120, v is accepted when lo..hi, or also */
static void
only(const asn_TYPE_descriptor_t *td, const void *st, asn_int_t *g,
		int lo, int hi, int also) {
	int v;
	for(v = -1; v <= 120; v++) {
		*g = v;
		assert((asn_check_constraints(td, st, NULL, NULL) == 0)
			== ((v >= lo && v <= hi) || v == also));
	}
}
#define	ONLY(T, lo, hi, also) do {				\
	T##_t t = 0;						\
	only(&asn_DEF_##T, &t, &t, (lo), (hi), (also));		\
} while(0)

int
main() {
	T3_t t3;
	T9_t t9;
	BOOLEAN_t b = 1;
	int n;

	ONLY(T1, 0, 9, 9);
	ONLY(T2, 9, 9, 100);
	ONLY(T5, 1, 2, 2);
	ONLY(T6, 0, 9, 9);
	ONLY(T7, 0, 9, 9);
	ONLY(T8, 0, 5, 5);
	ONLY(T10, 1, 1, 1);
	ONLY(T11, 0, 3, 3);
	ONLY(T12, 0, 4, 4);

	memset(&t9, 0, sizeof(t9));
	only(&asn_DEF_T9, &t9, &t9.a, 0, 6, 6);

	/* SIZE(ob.&v) is 9 elements */
	memset(&t3, 0, sizeof(t3));
	for(n = 0; n <= 10; n++) {
		assert((asn_check_constraints(&asn_DEF_T3, &t3, NULL, NULL)
			== 0) == (n == 9));
		assert(ASN_SEQUENCE_ADD(&t3, &b) == 0);
	}
	t3.list.free = 0;
	asn_sequence_empty(&t3);

	/* "ob.&TY" is the BOOLEAN of o1 */
	assert(sizeof(T4_t) == sizeof(BOOLEAN_t));
	return 0;
}
