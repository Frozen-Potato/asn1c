/*
 * A set arithmetic expression written in a table constraint
 * (CL.&id({ S0 ^ S1 }), X.682 10.3 SimpleTableConstraint, see
 * 300-table-object-set-expr-OK.asn1): the table is the one of the set, an
 * identifier is accepted exactly when it is in it. It was a parse error.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Ai.h>
#include <Au.h>
#include <Ax.h>
#include <Ap.h>
#include <Ao.h>
#include <Al.h>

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

static int
al_accepted(asn_int_t a, int with_b, asn_int_t b) {
	Al_t v;
	asn_int_t *pa = malloc(sizeof(*pa)), *pb = malloc(sizeof(*pb));
	int r;
	memset(&v, 0, sizeof(v));
	*pa = a;
	*pb = b;
	assert(ASN_SEQUENCE_ADD(&v.a.list, pa) == 0);
	if(with_b) v.b = pb; else free(pb);
	r = accepted(&asn_DEF_Al, &v);
	ASN_STRUCT_RESET(asn_DEF_Al, &v);
	return r;
}

int
main(void) {
	static const asn_int_t si[] = { 2, -1 };
	static const asn_int_t su[] = { 1, 2, 3, 4, -1 };
	static const asn_int_t sx[] = { 1, 3, -1 };
	static const asn_int_t sp[] = { 2, 3, 4, -1 };
	static const asn_int_t so[] = { 2, 4, 5, -1 };
	asn_int_t id;

	CHECK_IDS(Ai, si);
	CHECK_IDS(Au, su);
	CHECK_IDS(Ax, sx);
	CHECK_IDS(Ap, sp);
	CHECK_IDS(Ao, so);
	/* the list elements are in S0 ^ S1, the OPTIONAL member in S0 EXCEPT S1 */
	for(id = 0; id <= 7; id++) {
		assert(al_accepted(id, 0, 0) == in_set(si, id));
		assert(al_accepted(2, 1, id) == in_set(sx, id));
	}
	printf("OK\n");
	return 0;
}
