/*
 * Row 512: the field &v P (P a plain reference to a SEQUENCE) is a value
 * field of P: the cells of the objects have the values and the relation
 * constraint of the table compares them (X.681 14.3, X.682 10.8).
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <asn_application.h>
#include <T.h>

static int
check(const asn_TYPE_descriptor_t *td, const void *p) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(td, p, err, &len);
}

int
main(void) {
	T_t t;
	BOOLEAN_t f = 0;

	memset(&t, 0, sizeof(t));
	t.id = 1;	/* o1: V { a 3 } */
	t.v.a = 3;
	assert(check(&asn_DEF_T, &t) == 0);
	t.v.a = 4;
	assert(check(&asn_DEF_T, &t) != 0);

	t.id = 2;	/* o2: V { a 5, b FALSE } */
	t.v.a = 5;
	t.v.b = &f;
	assert(check(&asn_DEF_T, &t) == 0);
	t.v.b = 0;
	assert(check(&asn_DEF_T, &t) != 0);

	t.id = 9;	/* not in the set OS */
	t.v.a = 5;
	assert(check(&asn_DEF_T, &t) != 0);
	return 0;
}
