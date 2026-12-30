/*
 * Random filling takes every row of an object set, also one whose value set
 * has only SIZE or FROM (see 2621-value-set-size-rows-filled-OK.asn1), and
 * what it makes satisfies the constraints.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <A.h>
#include <U.h>
#include <O.h>
#include <B.h>
#include <Os.h>
#include <Ta.h>
#include <To.h>

/* 300 fills, all valid; the ids of the first member are collected */
static unsigned
fills(const asn_TYPE_descriptor_t *td) {
	unsigned ids = 0;
	int i;
	for(i = 0; i < 300; i++) {
		void *st = 0;
		char err[200];
		size_t len = sizeof(err);
		if(asn_random_fill(td, &st, 64)) {
			fprintf(stderr, "%s: cannot fill\n", td->name);
			abort();
		}
		if(asn_check_constraints(td, st, err, &len)) {
			fprintf(stderr, "%s: %s\n", td->name, err);
			abort();
		}
		if(td->elements_count == 2) {
			long id = *(asn_int_t *)((char *)st
				+ td->elements[0].memb_offset);
			assert(id >= 1 && id <= 4);
			ids |= 1u << id;
		}
		ASN_STRUCT_FREE(*td, st);
	}
	return ids;
}

int
main() {
	assert(fills(&asn_DEF_A) == (2 | 4 | 8 | 16));
	assert(fills(&asn_DEF_U) == (2 | 4));
	assert(fills(&asn_DEF_O) == (2 | 4 | 8));
	assert(fills(&asn_DEF_B) == (2 | 4 | 8));
	fills(&asn_DEF_Os);
	fills(&asn_DEF_Ta);
	fills(&asn_DEF_To);
	return 0;
}
