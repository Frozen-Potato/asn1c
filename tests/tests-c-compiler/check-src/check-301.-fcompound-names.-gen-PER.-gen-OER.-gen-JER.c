/*
 * A parameterized object set assignment (P { CL : Set } CL ::= { Set EXCEPT
 * S1 }, X.683 8.1) used in a table constraint with an actual set (see
 * 301-parameterized-object-set-OK.asn1): the table is the one of the set
 * made of the parameter, an identifier is accepted exactly when it is in it.
 * It was a parse error.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Tp.h>
#include <Tq.h>
#include <Tr.h>
#include <Ts.h>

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
	for(id_ = 0; id_ <= 7; id_++) { \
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
	static const asn_int_t sp[] = { 1, 3, -1 };
	static const asn_int_t sq[] = { 1, 2, 3, -1 };
	static const asn_int_t sr[] = { 1, 3, 6, -1 };
	static const asn_int_t ss[] = { 1, 2, 3, 4, -1 };

	CHECK_IDS(Tp, sp);
	CHECK_IDS(Tq, sq);
	CHECK_IDS(Tr, sr);
	CHECK_IDS(Ts, ss);
	printf("OK\n");
	return 0;
}
