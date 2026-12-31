#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <R1.h>
#include <R2.h>
#include <R3.h>
#include <R4.h>
#include <R5.h>
#include <R6.h>
#include <R7.h>
#include <R8.h>
#include <R9.h>
#include <R10.h>
#include <B1.h>
#include <S.h>
#include <L.h>
#include <C.h>
#include <T.h>
#include <PE.h>
#include <F.h>
#include <G.h>
#include <Bo.h>
#include <I.h>
#include <I2.h>
#include <I3.h>
#include <O.h>
#include <V.h>
#include <N.h>

/* Every random value of the type passes its constraints */
static void
check(const asn_TYPE_descriptor_t *td) {
	int i;

	for(i = 0; i < 2000; i++) {
		void *st = 0;
		char err[256];
		size_t errlen = sizeof(err);
		int ret = asn_random_fill(td, &st, 1 + i % 64);
		assert(ret == 0);
		ret = asn_check_constraints(td, st, err, &errlen);
		if(ret) fprintf(stderr, "%s: %s\n", td->name, err);
		assert(ret == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main() {
	int seen[3] = {0, 0, 0};
	int i;

	check(&asn_DEF_R1);
	check(&asn_DEF_R2);
	check(&asn_DEF_R3);
	check(&asn_DEF_R4);
	check(&asn_DEF_R5);
	check(&asn_DEF_R6);
	check(&asn_DEF_R7);
	check(&asn_DEF_R8);
	check(&asn_DEF_R9);
	check(&asn_DEF_R10);
	check(&asn_DEF_B1);
	check(&asn_DEF_S);
	check(&asn_DEF_L);
	check(&asn_DEF_C);
	check(&asn_DEF_T);
	check(&asn_DEF_PE);
	check(&asn_DEF_F);
	check(&asn_DEF_G);
	check(&asn_DEF_Bo);
	check(&asn_DEF_I);
	check(&asn_DEF_I2);
	check(&asn_DEF_I3);
	check(&asn_DEF_O);
	check(&asn_DEF_V);
	check(&asn_DEF_N);

	/* Each value which is left is drawn */
	for(i = 0; i < 200; i++) {
		void *st = 0;
		int ret = asn_random_fill(&asn_DEF_R1, &st, 8);
		assert(ret == 0);
		seen[*(const R1_t *)st] = 1;
		ASN_STRUCT_FREE(asn_DEF_R1, st);
	}
	assert(seen[0] && !seen[1] && seen[2]);

	return 0;
}
