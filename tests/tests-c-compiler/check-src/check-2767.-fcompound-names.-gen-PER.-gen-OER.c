/*
 * A field of a dummy object as a setting in a parameterized object set,
 * "S{C:x} C ::= { {&id 1, &v x.&v} }" (X.681 15.1, X.683 8.3).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>

/* Of -1..20, only the two ids are accepted, or any if extensible */
static void
only(const asn_TYPE_descriptor_t *td, const void *st, asn_int_t *a,
		int i1, int i2, int ext) {
	int v;
	for(v = -1; v <= 20; v++) {
		*a = v;
		assert((asn_check_constraints(td, st, NULL, NULL) == 0)
			== (ext || v == i1 || v == i2));
	}
}

/*
 * "v" and "id" are the fields of the actual: p has v, q has 2 and v,
 * r has v, s has 2 and v, t has id, u has 2 and id
 */
static void
body(const asn_TYPE_descriptor_t *td, const void *st, asn_int_t *p,
		asn_int_t *q, asn_int_t *r, asn_int_t *s, asn_int_t *t,
		asn_int_t *u, int v, int id) {
	int i;
	*p = *r = v; *q = *s = 2; *t = id; *u = 2;
	assert(asn_check_constraints(td, st, NULL, NULL) == 0);
	only(td, st, p, v, v, 0);
	*p = v;
	only(td, st, q, 2, v, 0);
	*q = v;
	only(td, st, r, v, v, 0);
	*r = v;
	only(td, st, s, 2, v, 0);
	*s = v;
	only(td, st, t, id, id, 0);
	*t = id;
	only(td, st, u, 2, id, 0);
}
#define	BODY(T, v, id)	do {					\
	T##_t st;							\
	memset(&st, 0, sizeof(st));					\
	body(&asn_DEF_##T, &st, &st.p.a, &st.q.a, &st.r.a, &st.s.a,	\
		&st.t.a, &st.u.a, (v), (id));				\
} while(0)

int
main() {
	T1_t t1; T2_t t2; T3_t t3; T4_t t4; T5_t t5; T6_t t6;

	memset(&t1, 0, sizeof(t1)); memset(&t2, 0, sizeof(t2));
	memset(&t3, 0, sizeof(t3)); memset(&t4, 0, sizeof(t4));
	memset(&t5, 0, sizeof(t5)); memset(&t6, 0, sizeof(t6));

	only(&asn_DEF_T1, &t1, &t1.a, 1, 3, 0);
	only(&asn_DEF_T2, &t2, &t2.a, 1, 5, 1);
	/* the class of T3 and T4 has no UNIQUE field */
	only(&asn_DEF_T3, &t3, &t3.a, 1, 8, 0);
	only(&asn_DEF_T4, &t4, &t4.a, 1, 6, 1);
	/* the actual written in braces */
	only(&asn_DEF_T5, &t5, &t5.a, 1, 7, 0);
	only(&asn_DEF_T6, &t6, &t6.a, 2, 12, 0);
	BODY(T7, 13, 3);
	BODY(T8, 12, 4);
	BODY(T9, 6, 6);
	return 0;
}
