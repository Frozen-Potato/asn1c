/*
 * Chains of types and value sets which reach the next link by two names with
 * different values: each value of each link is permitted, no other.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>

#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>

static int
ok(const asn_TYPE_descriptor_t *td, long n) {
	A_t v = n;
	return asn_check_constraints(td, &v, NULL, NULL) == 0;
}

int
main(void) {
	long n;

	for(n = -2; n < 300; n++) {
		int a = n == 1 || n == 2 || (n > 101 && n < 124);
		int c = n == 3 || n == 4 || (n > 201 && n < 224);

		assert(ok(&asn_DEF_A, n) == a);
		assert(ok(&asn_DEF_B, n) == (a || n == 101));
		assert(ok(&asn_DEF_C, n) == c);
		assert(ok(&asn_DEF_D, n) == (c || n == 201));
	}

	return 0;
}
