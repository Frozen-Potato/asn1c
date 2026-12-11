/*
 * The id and the open type constrained by one object set, in the shapes of
 * 327-table-relation-same-set-OK.asn1 (X.682 10.15).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Plain.h>
#include <ByType.h>
#include <SameObjects.h>
#include <ByParam.h>
#include <Nested.h>

#define NFILL 300

static int
ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

static void
fill(const asn_TYPE_descriptor_t *td) {
	int k;
	for(k = 0; k < NFILL; k++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 64) == 0);
		assert(ok(td, st) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	Plain_t p;
	fill(&asn_DEF_Plain);
	fill(&asn_DEF_ByType);
	fill(&asn_DEF_SameObjects);
	fill(&asn_DEF_ByParam);
	fill(&asn_DEF_Nested);
	/* the id selects the type of the open type */
	memset(&p, 0, sizeof(p));
	p.id = 2;
	p.v.present = Plain__v_PR_INTEGER_0_9_;
	p.v.choice.INTEGER_0_9_ = 10;
	assert(ok(&asn_DEF_Plain, &p) != 0);
	p.v.choice.INTEGER_0_9_ = 9;
	assert(ok(&asn_DEF_Plain, &p) == 0);
	printf("OK\n");
	return 0;
}
