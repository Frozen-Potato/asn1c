/*
 * Random filling of 2644-relation-no-row-filled-OK.asn1 ends soon at each
 * depth, and makes a value which passes the check where there is one.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <None.h>
#include <One.h>

int
main() {
	int i;

	for(i = 0; i < 20; i++) {
		None_t *no = 0;
		One_t *one = 0;

		/* there is no value: what is made is refused */
		assert(asn_random_fill(&asn_DEF_None, (void **)&no, 400) == 0);
		assert(asn_check_constraints(&asn_DEF_None, no, 0, 0));
		ASN_STRUCT_FREE(asn_DEF_None, no);

		assert(asn_random_fill(&asn_DEF_One, (void **)&one, 400) == 0);
		assert(asn_check_constraints(&asn_DEF_One, one, 0, 0) == 0);
		assert(one->id == 7 && one->v == 7);
		ASN_STRUCT_FREE(asn_DEF_One, one);
	}
	return 0;
}
