/*
 * Object sets with dummy objects and dummy object sets in settings
 * (2783-dummy-object-sets-OK.asn1, X.683 8.3).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <asn_random_fill.h>

int
main(void) {
	int a;
	for(a = 0; a < 12; a++) {
		T_t t;
		memset(&t, 0, sizeof(t));
		t.a = a;
		/* V is S2{b, {B}}: its own object, b and those of B */
		assert(!asn_check_constraints(&asn_DEF_T, &t, 0, 0)
		       == (a == 2 || a == 3 || a == 4));
	}
	return 0;
}
