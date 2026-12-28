/*
 * 2512: asn_random_fill() makes only values which pass the check, where the
 * constraint lists single values (X.680 51.2), also with EXCEPT, an
 * intersection or SIZE.
 */
#undef NDEBUG
#include <stdio.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>

#include <S1.h>
#include <S2.h>
#include <S3.h>
#include <S4.h>
#include <S5.h>
#include <U1.h>
#include <I1.h>
#include <I2.h>
#include <I3.h>
#include <O1.h>
#include <O2.h>
#include <B1.h>
#include <Q1.h>
#include <D1.h>
#include <M.h>

static void
fill(const asn_TYPE_descriptor_t *td) {
	int i;
	for(i = 0; i < 100; i++) {
		void *st = 0;
		char err[128];
		size_t errlen = sizeof(err);
		assert(asn_random_fill(td, &st, 64) == 0);
		if(asn_check_constraints(td, st, err, &errlen)) {
			fprintf(stderr, "%s: %s\n", td->name, err);
			assert(!"random value");
		}
		ASN_STRUCT_FREE(*td, st);
	}
}

/*
 * Other strings than the listed one are made. They need not pass the check:
 * the size range of a union is not known to the random filler.
 */
static void
fill_union(void) {
	int i, others = 0;
	for(i = 0; i < 100; i++) {
		U1_t *st = 0;
		assert(asn_random_fill(&asn_DEF_U1, (void **)&st, 64) == 0);
		if(st->size != 8) others++;
		ASN_STRUCT_FREE(asn_DEF_U1, st);
	}
	assert(others);
}

int
main(void) {
	fill_union();
	fill(&asn_DEF_S1);
	fill(&asn_DEF_S2);
	fill(&asn_DEF_S3);
	fill(&asn_DEF_S4);
	fill(&asn_DEF_S5);
	fill(&asn_DEF_I1);
	fill(&asn_DEF_I2);
	fill(&asn_DEF_I3);
	fill(&asn_DEF_O1);
	fill(&asn_DEF_O2);
	fill(&asn_DEF_B1);
	fill(&asn_DEF_Q1);
	fill(&asn_DEF_D1);
	fill(&asn_DEF_M);
	return 0;
}
