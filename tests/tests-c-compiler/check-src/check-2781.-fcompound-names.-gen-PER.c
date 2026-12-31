/*
 * The values of a value set field of a parameterized object set
 * (2781-value-set-field-instance-OK.asn1).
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
	int a, b;
	for(a = 0; a < 4; a++) {
		for(b = 0; b < 10; b++) {
			T_t t;
			int want = (a == 1 && (b == 1 || b == 2))
				|| (a == 2 && (b == 1 || b == 2 || b == 7));
			memset(&t, 0, sizeof(t));
			t.a = a;
			t.b = b;
			assert(!asn_check_constraints(&asn_DEF_T, &t, 0, 0)
			       == want);
		}
	}
	return 0;
}
