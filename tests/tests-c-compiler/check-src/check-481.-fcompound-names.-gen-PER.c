/*
 * Random fill must redraw for open types (SEQUENCE_open_alt_fill) and
 * outer-referenced members (SEQUENCE__outer_fill) so WITH COMPONENTS on the
 * alternative type is honoured. See 481-open-outer-random-fill-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <OpenSeq.h>
#include <OuterSeq.h>
#include <OpenListSeq.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
fill_many(const asn_TYPE_descriptor_t *td) {
	int i;
	for(i = 0; i < 100; i++) {
		void *p = NULL;
		assert(asn_random_fill(td, &p, 200) == 0);
		assert(p != NULL);
		assert(chk(td, p) == 0);
		ASN_STRUCT_FREE(*td, p);
	}
}

int
main(void) {
	srand(12345);
	fill_many(&asn_DEF_OpenSeq);
	fill_many(&asn_DEF_OuterSeq);
	fill_many(&asn_DEF_OpenListSeq);
	return 0;
}
