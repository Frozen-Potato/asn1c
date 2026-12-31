/*
 * An actual parameter of a dummy object inside the braces of an object set,
 * "TT{{Px{pob{3}}}}" (X.683 9.2, 9.5): the set has the object which the
 * actuals make, with the names of the module which writes them (9.8).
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

/* "a C.&id ({S})": of -1..40, only the listed ids are accepted */
static void
only(const asn_TYPE_descriptor_t *td, const void *st, asn_int_t *a,
		const int *ids, int n) {
	int v, i;
	for(v = -1; v <= 40; v++) {
		for(i = 0; i < n && ids[i] != v; i++)
			;
		*a = v;
		assert((asn_check_constraints(td, st, NULL, NULL) == 0)
			== (i < n));
	}
}

int
main() {
	static const int s1[] = { 2, 3 }, s2[] = { 2, 21 },
		s3[] = { 1, 2, 4 }, s4[] = { 2, 7 }, s5[] = { 1, 2, 8 },
		s6[] = { 2, 5, 6, 9 };
	T1_t t1; T2_t t2; T3_t t3; T4_t t4; T5_t t5; T6_t t6;
	BOOLEAN_t *b;

	memset(&t1, 0, sizeof(t1)); memset(&t2, 0, sizeof(t2));
	memset(&t3, 0, sizeof(t3)); memset(&t4, 0, sizeof(t4));
	memset(&t5, 0, sizeof(t5)); memset(&t6, 0, sizeof(t6));

	only(&asn_DEF_T1, &t1, &t1.a, s1, 2);
	only(&asn_DEF_T2, &t2, &t2.a, s2, 2);
	only(&asn_DEF_T3, &t3, &t3.a, s3, 3);
	only(&asn_DEF_T4, &t4, &t4.a, s4, 2);
	only(&asn_DEF_T5, &t5, &t5.a, s5, 3);
	only(&asn_DEF_T6, &t6, &t6.a, s6, 4);

	/* "TY Own" of the template is a BOOLEAN, of the user an IA5String */
	assert(sizeof(t1.t->choice.Own) == sizeof(*b));
	assert(sizeof(t2.t->choice.Own) == sizeof(IA5String_t));
	return 0;
}
