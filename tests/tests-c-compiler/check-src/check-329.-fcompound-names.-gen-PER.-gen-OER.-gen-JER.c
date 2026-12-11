/*
 * The set of a table constraint with an object set expression that names a
 * parameter of the parameterized type is made for each specialization (see
 * 329-table-object-set-expr-param-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <ExS0.h>
#include <ExS2.h>
#include <IsS0.h>
#include <IsS2.h>
#include <ExU.h>
#include <ExP.h>
#include <Th.h>

static int
ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

/* the ids in `want` (bit n set: n is in the table) are the ones that pass */
static void
ids(const asn_TYPE_descriptor_t *td, asn_int_t *idp, void *st,
    unsigned want) {
	asn_int_t n;
	for(n = 0; n <= 9; n++) {
		*idp = n;
		assert((ok(td, st) == 0) == (n >= 1 && ((want >> n) & 1)));
	}
}

int
main(void) {
	ExS0_t a;
	ExS2_t b;
	IsS0_t c;
	IsS2_t d;
	ExU_t e;
	ExP_t f;
	int k;
	memset(&a, 0, sizeof(a));
	memset(&b, 0, sizeof(b));
	memset(&c, 0, sizeof(c));
	memset(&d, 0, sizeof(d));
	memset(&e, 0, sizeof(e));
	memset(&f, 0, sizeof(f));
	/* S0 EXCEPT S1 = { 1 }, S2 EXCEPT S1 = { 1, 3, 5 } */
	ids(&asn_DEF_ExS0, &a.id, &a, 1u << 1);
	ids(&asn_DEF_ExS2, &b.id, &b, (1u << 1) | (1u << 3) | (1u << 5));
	/* S0 ^ S1 = { 2 }, S2 ^ S1 = { 2, 4 } */
	ids(&asn_DEF_IsS0, &c.id, &c, 1u << 2);
	ids(&asn_DEF_IsS2, &d.id, &d, (1u << 2) | (1u << 4));
	/* (S0 | S2) EXCEPT S1 = { 1, 3, 5 } */
	ids(&asn_DEF_ExU, &e.id, &e, (1u << 1) | (1u << 3) | (1u << 5));
	/* Pm { S0 } = { 1, 2, 4 }, EXCEPT S1 = { 1 } */
	ids(&asn_DEF_ExP, &f.id, &f, 1u << 1);
	for(k = 0; k < 200; k++) {
		void *st = 0;
		assert(asn_random_fill(&asn_DEF_ExS2, &st, 64) == 0);
		assert(ok(&asn_DEF_ExS2, st) == 0);
		ASN_STRUCT_FREE(asn_DEF_ExS2, st);
		st = 0;
		assert(asn_random_fill(&asn_DEF_Th, &st, 64) == 0);
		assert(ok(&asn_DEF_Th, st) == 0);
		ASN_STRUCT_FREE(asn_DEF_Th, st);
	}
	printf("OK\n");
	return 0;
}
