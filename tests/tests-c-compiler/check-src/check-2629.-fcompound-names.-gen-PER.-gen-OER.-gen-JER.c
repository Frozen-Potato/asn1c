/*
 * Random filling takes the id of every row, also of one whose value set of a
 * SEQUENCE OF or SET OF has only SIZE, see
 * 2629-value-set-list-rows-filled-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <A.h>

int
main(void) {
	int i, k;
	unsigned seen[4] = { 0, 0, 0, 0 };	/* a bit for each id */

	for(i = 0; i < 200; i++) {
		A_t *a = 0;
		if(asn_random_fill(&asn_DEF_A, (void **)&a, 400)) {
			ASN_STRUCT_FREE(asn_DEF_A, a);
			continue;
		}
		assert(!asn_check_constraints(&asn_DEF_A, a, 0, 0));
		seen[0] |= 1u << a->a.id;
		seen[1] |= 1u << a->b.id;
		seen[2] |= 1u << a->c.id;
		seen[3] |= 1u << a->d.id;
		ASN_STRUCT_FREE(asn_DEF_A, a);
	}
	for(k = 0; k < 4; k++) {
		if(seen[k] != ((1u << 1) | (1u << 2) | (1u << 3))) {
			fprintf(stderr, "member %d: ids drawn %x\n", k, seen[k]);
			assert(!"a row was never drawn");
		}
	}
	return 0;
}
