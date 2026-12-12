/*
 * Random filling of an open type whose selected type is a defined type with
 * a constraint (Small ::= INTEGER (0..7), a SIZE, a range beyond 32 bits)
 * keeps the constraint: the structure it makes satisfies
 * asn_check_constraints() (see 351-open-type-defined-constrained-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T.h>
#include <TL.h>

#define NFILL 2000

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

int
main(void) {
	int k;
	int seen[9] = { 0 };

	for(k = 0; k < NFILL; k++) {
		T_t *st = 0;
		assert(asn_random_fill(&asn_DEF_T, (void **)&st, 64) == 0);
		assert(check(&asn_DEF_T, st) == 0);
		/* every kind of object is drawn */
		seen[st->v.present > 8 ? 0 : st->v.present]++;
		ASN_STRUCT_FREE(asn_DEF_T, st);
	}
	for(k = 1; k <= 8; k++)
		assert(seen[k] > 0);

	for(k = 0; k < NFILL / 10; k++) {
		TL_t *st = 0;
		assert(asn_random_fill(&asn_DEF_TL, (void **)&st, 64) == 0);
		assert(check(&asn_DEF_TL, st) == 0);
		ASN_STRUCT_FREE(asn_DEF_TL, st);
	}
	return 0;
}
