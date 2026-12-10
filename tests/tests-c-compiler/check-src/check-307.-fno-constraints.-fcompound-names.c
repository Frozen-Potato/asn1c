/*
 * The random fill of a defined type with a simple table constraint, and of
 * an alias of it, takes the value from the table with -fno-constraints too
 * (see 307-table-alias-no-constraints-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Dt.h>

int
main(void) {
	int k, c[2][2] = {{0, 0}, {0, 0}};
	for(k = 0; k < 1500; k++) {
		void *st = 0;
		const Dt_t *s;
		int r0, r1;
		assert(asn_random_fill(&asn_DEF_Dt, &st, 64) == 0);
		s = (const Dt_t *)st;
		r0 = s->t == 7 ? 0 : s->t == 1500000000 ? 1 : -1;
		r1 = s->a == 7 ? 0 : s->a == 1500000000 ? 1 : -1;
		assert(r0 >= 0 && r1 >= 0);
		c[0][r0]++;
		c[1][r1]++;
		ASN_STRUCT_FREE(asn_DEF_Dt, st);
	}
	assert(c[0][0] && c[0][1] && c[1][0] && c[1][1]);
	printf("OK\n");
	return 0;
}
