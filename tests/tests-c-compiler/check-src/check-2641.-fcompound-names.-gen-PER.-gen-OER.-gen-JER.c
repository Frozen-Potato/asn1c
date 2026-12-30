/*
 * Random filling of the types of 2641-union-values-sizes-filled-OK.asn1:
 * every value passes the check, keeps the length limit and the listed values
 * as well as others are made.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
#include <T13.h>
#include <T14.h>
#include <T15.h>
#include <T16.h>
#include <T17.h>

static void
check(const asn_TYPE_descriptor_t *td, const char *value, size_t limit) {
	int i, listed = 0, other = 0;

	for(i = 0; i < 300; i++) {
		void *st = 0;
		char xml[512];
		asn_enc_rval_t er;
		const OCTET_STRING_t *os;
		size_t unit = td == &asn_DEF_T5 ? 2 : 1;

		assert(asn_random_fill(td, &st, limit) == 0);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		os = (const OCTET_STRING_t *)st;
		assert(os->size / unit <= limit);
		er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, st, xml,
					  sizeof(xml) - 1);
		assert(er.encoded > 0 && (size_t)er.encoded < sizeof(xml));
		xml[er.encoded] = 0;
		if(value && strstr(xml, value))
			listed++;
		else
			other++;
		ASN_STRUCT_FREE(*td, st);
	}
	if(value && !listed) {
		fprintf(stderr, "%s: no %s\n", td->name, value);
		assert(0);
	}
	/* with a small limit, only the value may be left */
	assert(other || limit < 6);
}

/* every value passes; there may be no other than the listed ones */
static void
check_only(const asn_TYPE_descriptor_t *td) {
	int i;

	for(i = 0; i < 100; i++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 100) == 0);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main() {
	check(&asn_DEF_T1, ">abc<", 100);
	check(&asn_DEF_T1, ">abc<", 3);
	check(&asn_DEF_T1, ">abc<", 6);
	check(&asn_DEF_T2, ">0102<", 100);
	check(&asn_DEF_T2, ">0102<", 2);
	check(&asn_DEF_T3, ">abc<", 100);
	check(&asn_DEF_T3, ">abc<", 3);
	check(&asn_DEF_T4, 0, 100);
	check(&asn_DEF_T5, ">abc<", 100);
	check(&asn_DEF_T5, ">abc<", 3);
	check(&asn_DEF_T6, ">abc<", 100);
	check(&asn_DEF_T7, ">123<", 100);
	check(&asn_DEF_T8, 0, 100);
	check(&asn_DEF_T9, ">de<", 100);
	check(&asn_DEF_T10, ">b9<", 100);
	check_only(&asn_DEF_T11);
	check(&asn_DEF_T12, 0, 100);
	check_only(&asn_DEF_T13);
	check(&asn_DEF_T14, 0, 100);
	check_only(&asn_DEF_T15);
	check_only(&asn_DEF_T16);
	check_only(&asn_DEF_T17);
	return 0;
}
