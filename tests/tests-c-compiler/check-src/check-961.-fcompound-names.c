/*
 * A parameterized information object set whose type parameter is given a type
 * with members, constraints or a tag (B { 11, SEQUENCE { ... } }, X.683 9.5,
 * 9.6) in an object set assignment, see 961-param-objset-type-actual-OK.asn1:
 * the table holds the objects, an identifier is accepted exactly when it is
 * in it. Such an actual was a refusal ("cannot be written into the body").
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
#include <I4.h>
#include <I5.h>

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
	static const asn_int_t s1[] = { 11, -1 };
	static const asn_int_t s2[] = { 12, 13, -1 };
	static const asn_int_t s3[] = { 14, 15, -1 };
	static const asn_int_t s4[] = { 16, 17, -1 };
	static const asn_int_t s5[] = { 18, -1 };

	CHECK_IDS(I1, s1);
	CHECK_IDS(I2, s2);
	CHECK_ROOT(I3, s3);
	CHECK_IDS(I4, s4);
	CHECK_IDS(I5, s5);
	printf("OK\n");
	return 0;
}
