/*
 * A REAL id written with an exponent (1.5E0, 3e2, 2.e3, -15e-1), as minus
 * zero (-0) or as { mantissa M, base B, exponent E } in the objects of a set
 * (see 302-real-number-forms-OK.asn1; X.680 12.9, 21.5, 21.6, 21.8): a simple
 * table constraint accepts exactly these ids. A REAL held as a C double
 * cannot tell the base, but it tells the two zeros apart (X.680 21.3 NOTE).
 * (The module also has REAL bounds with an exponent and with -0, and REAL
 * values with them: they only have to be accepted.)
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SeqId.h>

static int
accepted(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen) == 0;
}

typedef struct {
	double id;
	int minus_zero;	/* the id is -0.0 */
	int ok;
} cand_t;

int
main(void) {
	static const cand_t cand[] = {
		{ 1.5, 0, 1 },		/* 1.5E0 */
		{ -0.0, 1, 1 },		/* -0 */
		{ 0.0, 0, 0 },		/* plus zero is another value */
		{ 2.5, 0, 1 },		/* mantissa 25, base 10, exponent -1 */
		{ 300.0, 0, 1 },	/* 3e2 */
		{ 2000.0, 0, 1 },	/* 2.e3 */
		{ -1.5, 0, 1 },		/* -15e-1 */
		{ 0.75, 0, 1 },		/* mantissa 3, base 2, exponent -2 */
		{ 1.0, 0, 0 }, { 15.0, 0, 0 }, { -2.5, 0, 0 }, { 0.5, 0, 0 },
		{ 1.5000000000000002, 0, 0 }
	};
	size_t i;

	for(i = 0; i < sizeof(cand) / sizeof(cand[0]); i++) {
		SeqId_t v;
		memset(&v, 0, sizeof(v));
		v.id = cand[i].id;
		if(accepted(&asn_DEF_SeqId, &v) != cand[i].ok) {
			fprintf(stderr, "id %g (index %d) is %saccepted\n",
				cand[i].id, (int)i, cand[i].ok ? "not " : "");
			abort();
		}
	}

	printf("OK\n");
	return 0;
}
