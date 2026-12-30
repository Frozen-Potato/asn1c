/*
 * Random filling of 2643-relation-and-tables-filled-OK.asn1: the one value
 * which all three sets permit is made.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T.h>
#include <Nested.h>
#include <Last.h>

int
main() {
	int i;

	for(i = 0; i < 6; i++) {
		T_t *st = 0;
		assert(asn_random_fill(&asn_DEF_T, (void **)&st, 100) == 0);
		assert(asn_check_constraints(&asn_DEF_T, st, 0, 0) == 0);
		assert(st->id == 0 && st->v == 7);
		ASN_STRUCT_FREE(asn_DEF_T, st);
	}
	for(i = 0; i < 6; i++) {
		Nested_t *st = 0;
		assert(asn_random_fill(&asn_DEF_Nested, (void **)&st, 100) == 0);
		assert(asn_check_constraints(&asn_DEF_Nested, st, 0, 0) == 0);
		assert(st->id == 0 && st->in.v == 7);
		ASN_STRUCT_FREE(asn_DEF_Nested, st);
	}
	for(i = 0; i < 6; i++) {
		Last_t *st = 0;
		assert(asn_random_fill(&asn_DEF_Last, (void **)&st, 100) == 0);
		assert(asn_check_constraints(&asn_DEF_Last, st, 0, 0) == 0);
		assert(st->id == 0 && st->v == 7);
		ASN_STRUCT_FREE(asn_DEF_Last, st);
	}
	return 0;
}
