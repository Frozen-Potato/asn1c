/*
 * A parameterized information object set whose actual parameters are written
 * as a tuple or a quadruple (A{3, 4}, Q{3,4,5,6}) in a table constraint, see
 * 964-param-objset-tuple-actual-OK.asn1: the table holds the objects, an
 * identifier is accepted exactly when it is in it.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <I1.h>
#include <I2.h>
#include <I3.h>
#include <I8.h>
#include <I9.h>

static int
in_set(const asn_int_t *set, asn_int_t id) {
	for(; *set >= 0; set++)
		if(*set == id) return 1;
	return 0;
}

static int
accepted(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen) == 0;
}

#define CHECK_IDS(T, set) do { \
	asn_int_t id_; \
	for(id_ = 0; id_ <= 12; id_++) { \
		T##_t v_; \
		memset(&v_, 0, sizeof(v_)); \
		v_.id = id_; \
		if(accepted(&asn_DEF_##T, &v_) != in_set(set, id_)) { \
			fprintf(stderr, #T ": identifier %ld is %saccepted\n", \
				(long)id_, in_set(set, id_) ? "not " : ""); \
			abort(); \
		} \
	} \
} while(0)

int
main(void) {
	static const asn_int_t s1[] = { 3, 4, -1 };
	static const asn_int_t s2[] = { 3, 4, 5, 6, -1 };
	static const asn_int_t s3[] = { 3, 4, 9, -1 };
	static const asn_int_t s8[] = { 3, 4, -1 };
	static const asn_int_t s9[] = { 5, 6, 9, -1 };

	CHECK_IDS(I1, s1);
	CHECK_IDS(I2, s2);
	CHECK_IDS(I3, s3);
	CHECK_IDS(I8, s8);
	CHECK_IDS(I9, s9);
	printf("OK\n");
	return 0;
}
