/*
 * A parameterized information object set whose dummy reference stands for a
 * value or a type (A { INTEGER : n } CL ::= { { ID n VAL NULL } }, X.683 8.2,
 * 8.3), used as an element of an object set assignment and in a table
 * constraint (see 902-param-objset-value-dummy-OK.asn1): the table holds the
 * actual values, an identifier is accepted exactly when it is in it. The
 * parameter was a refusal ("not a parameterized information object set").
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>

/* is id in the -1 ended set? */
static int
in_set(const asn_int_t *set, asn_int_t id) {
	for(; *set >= 0; set++)
		if(*set == id) return 1;
	return 0;
}

/* the value is accepted by asn_check_constraints() */
static int
accepted(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen) == 0;
}

/* a value of the type with the identifier id is accepted iff id is in set */
#define CHECK_IDS(T, set) do { \
	asn_int_t id_; \
	for(id_ = 0; id_ <= 22; id_++) { \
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

/* an extensible set: its objects are accepted, and so is any other value */
#define CHECK_ROOT(T, set) do { \
	const asn_int_t *p_; \
	for(p_ = set; *p_ >= 0; p_++) { \
		T##_t v_; \
		memset(&v_, 0, sizeof(v_)); \
		v_.id = *p_; \
		if(!accepted(&asn_DEF_##T, &v_)) { \
			fprintf(stderr, #T ": identifier %ld is not accepted\n", \
				(long)*p_); \
			abort(); \
		} \
	} \
} while(0)

int
main(void) {
	static const asn_int_t s1[] = { 3, -1 };
	static const asn_int_t s2[] = { 4, 5, -1 };
	static const asn_int_t s3[] = { 1, 2, 6, -1 };
	static const asn_int_t s4[] = { 1, 2, 7, -1 };
	static const asn_int_t s5[] = { 9, 10, -1 };
	static const asn_int_t s6[] = { 11, 12, -1 };
	static const asn_int_t s7[] = { 13, 14, -1 };

	CHECK_IDS(T1, s1);
	CHECK_IDS(T2, s2);
	CHECK_IDS(T3, s3);
	CHECK_ROOT(T4, s4);
	CHECK_IDS(T5, s5);
	CHECK_IDS(T6, s6);
	CHECK_IDS(T7, s7);
	printf("OK\n");
	return 0;
}
