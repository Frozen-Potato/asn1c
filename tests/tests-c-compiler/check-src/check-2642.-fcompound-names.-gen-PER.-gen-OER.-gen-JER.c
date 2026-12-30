/*
 * Random filling of 2642-relation-keys-at-levels-filled-OK.asn1: every call
 * makes a value which passes the check, and all rows are drawn.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Levels.h>
#include <Lists.h>
#include <Optionals.h>
#include <Mixed.h>

static void
check(const asn_TYPE_descriptor_t *td) {
	int i;

	for(i = 0; i < 300; i++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 200) == 0);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main() {
	char seen[40] = {0};
	int i, rows = 0, differ = 0;

	check(&asn_DEF_Levels);
	check(&asn_DEF_Lists);
	check(&asn_DEF_Optionals);
	check(&asn_DEF_Mixed);
	for(i = 0; i < 400; i++) {
		Levels_t *st = 0;
		assert(asn_random_fill(&asn_DEF_Levels, (void **)&st, 200) == 0);
		assert(st->a >= 0 && st->a < 40);
		if(!seen[st->a]) rows++;
		seen[st->a] = 1;
		ASN_STRUCT_FREE(asn_DEF_Levels, st);
	}
	assert(rows == 40);
	for(i = 0; i < 100; i++) {
		Mixed_t *st = 0;
		assert(asn_random_fill(&asn_DEF_Mixed, (void **)&st, 200) == 0);
		assert(st->in.items.list.count == 3);
		if(st->in.items.list.array[0]->id != st->in.items.list.array[1]->id)
			differ++;
		ASN_STRUCT_FREE(asn_DEF_Mixed, st);
	}
	assert(differ > 50);
	return 0;
}
