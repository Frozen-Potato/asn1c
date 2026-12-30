/*
 * The types of 2658-inner-values-fill-OK.asn1: random filling gives the
 * components the values which the inner constraints require.
 */
#undef	NDEBUG
#include <stdio.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <T10.h>
#include <T11.h>
#include <T12.h>

static int
filled(const asn_TYPE_descriptor_t *td) {
	int i;

	for(i = 0; i < 100; i++) {
		void *st = 0;

		if(asn_random_fill(td, &st, 200)
		   || asn_check_constraints(td, st, 0, 0)) {
			fprintf(stderr, "%s: not filled\n", td->name);
			ASN_STRUCT_FREE(*td, st);
			return 0;
		}
		ASN_STRUCT_FREE(*td, st);
	}
	return 1;
}

int
main(void) {
	int ok = 1;

	ok &= filled(&asn_DEF_T1);
	ok &= filled(&asn_DEF_T2);
	ok &= filled(&asn_DEF_T3);
	ok &= filled(&asn_DEF_T4);
	ok &= filled(&asn_DEF_T5);
	ok &= filled(&asn_DEF_T6);
	ok &= filled(&asn_DEF_T7);
	ok &= filled(&asn_DEF_T8);
	ok &= filled(&asn_DEF_T9);
	ok &= filled(&asn_DEF_T10);
	ok &= filled(&asn_DEF_T11);
	ok &= filled(&asn_DEF_T12);

	assert(ok);
	return 0;
}
