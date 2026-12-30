/*
 * Chains of types which reach the next link by two names, where the links
 * hold EXCEPT (X.680 50.2 d) or a serial application: each value of each
 * link is permitted, no other.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>

#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>

static int
ok(const asn_TYPE_descriptor_t *td, asn_int_t n) {
	A_t v = n;
	return asn_check_constraints(td, &v, NULL, NULL) == 0;
}

int
main(void) {
	asn_int_t n;

	for(n = -2; n < 400; n++) {
		int a = (n >= 0 && n <= 120) || n == 150
			|| (n >= 180 && n <= 300);

		assert(ok(&asn_DEF_A, n) == a);
		/* the ends of "103<..<149" are not cut out */
		assert(ok(&asn_DEF_B, n) == (a && !(n > 103 && n < 149)));
		assert(ok(&asn_DEF_C, n) == a);
		assert(ok(&asn_DEF_D, n) == (a && n <= 200));
	}

	return 0;
}
