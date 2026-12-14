/*
 * Random filling draws a value that breaks a WITH COMPONENTS or WITH
 * COMPONENT constraint again (X.680 51.8.2), a bounded number of times: the
 * values that it makes satisfy the constraints, and a type that no value
 * satisfies fails cleanly. See 448-inner-random-fill-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <R1.h>
#include <R2.h>
#include <R3.h>
#include <R4.h>
#include <N.h>
#include <Flags.h>
#include <Small.h>
#include <R1Alias.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

/* Fills many values of `td`, every one has to satisfy it. */
static void
fill_ok(const asn_TYPE_descriptor_t *td) {
	int i;
	for(i = 0; i < 40; i++) {
		void *p = NULL;
		assert(asn_random_fill(td, &p, 100) == 0);
		assert(p != NULL);
		assert(p != NULL);
		assert(chk(td, p) == 0);
		ASN_STRUCT_FREE(*td, p);
	}
}

int
main(void) {
	void *p = NULL;
	R_t r;
	R4_t r4;
	int i;

	fill_ok(&asn_DEF_R1);
	fill_ok(&asn_DEF_R2);
	fill_ok(&asn_DEF_R3);
	fill_ok(&asn_DEF_N);
	fill_ok(&asn_DEF_Flags);
	fill_ok(&asn_DEF_Small);
	fill_ok(&asn_DEF_R1Alias);

	/* no value is one: a clean failure, nothing left allocated */
	assert(asn_random_fill(&asn_DEF_R4, &p, 100) != 0);
	assert(p == NULL);

	/* a value that is given is filled in place, and is one afterwards */
	for(i = 0; i < 20; i++) {
		memset(&r, 0, sizeof(r));
		p = &r;
		assert(asn_random_fill(&asn_DEF_R1, &p, 100) == 0);
		assert(p == &r);
		assert(chk(&asn_DEF_R1, &r) == 0);
		ASN_STRUCT_RESET(asn_DEF_R1, &r);
	}
	memset(&r4, 0, sizeof(r4));
	p = &r4;
	assert(asn_random_fill(&asn_DEF_R4, &p, 100) != 0);
	assert(p == &r4);
	ASN_STRUCT_RESET(asn_DEF_R4, &r4);

	printf("Done\n");
	return 0;
}
