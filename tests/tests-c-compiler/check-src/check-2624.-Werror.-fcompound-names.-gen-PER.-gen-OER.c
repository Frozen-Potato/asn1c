/*
 * Random filling draws values between the bounds of the ranges of a value set
 * field, not one of each only (see 2624-value-set-field-drawn-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <A.h>
#include <B.h>
#include <L.h>
#include <Td.h>

int
main() {
	int low = 0, inside = 0, high = 0, i;
	for(i = 0; i < 300; i++) {
		A_t *a = 0;
		void *b = 0, *l = 0, *t = 0;
		assert(!asn_random_fill(&asn_DEF_A, (void **)&a, 64));
		assert(!asn_check_constraints(&asn_DEF_A, a, 0, 0));
		if(a->v == 1) low++;
		if(a->v == 9) high++;
		if(a->v > 1 && a->v < 9) inside++;
		ASN_STRUCT_FREE(asn_DEF_A, a);

		assert(!asn_random_fill(&asn_DEF_B, &b, 64));
		assert(!asn_check_constraints(&asn_DEF_B, b, 0, 0));
		ASN_STRUCT_FREE(asn_DEF_B, b);
		assert(!asn_random_fill(&asn_DEF_L, &l, 64));
		assert(!asn_check_constraints(&asn_DEF_L, l, 0, 0));
		ASN_STRUCT_FREE(asn_DEF_L, l);
		assert(!asn_random_fill(&asn_DEF_Td, &t, 64));
		assert(!asn_check_constraints(&asn_DEF_Td, t, 0, 0));
		ASN_STRUCT_FREE(asn_DEF_Td, t);
	}
	assert(low && high && inside);
	return 0;
}
