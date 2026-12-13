/*
 * WITH COMPONENTS (X.680 51.8) of a type of another module, with values of
 * both modules and an enumerator of a type that is not imported, a component
 * of a [[ ]] group. See 432-inner-two-modules-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <X.h>
#include <Y.h>
#include <Z.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	X_t x;
	Y_t y;
	Z_t z;
	asn_int_t two = 2, five = 5, one = 1, three = 3;
	Color_t col = Color_red;
	struct ext1 grp;

	memset(&x, 0, sizeof(x));
	x.a = 2;
	assert(chk(&asn_DEF_X, &x) == 0);
	x.a = 9;
	assert(chk(&asn_DEF_X, &x) == 0);
	x.a = 1;
	assert(chk(&asn_DEF_X, &x) != 0);
	x.a = 10;
	assert(chk(&asn_DEF_X, &x) != 0);
	x.a = 5;
	x.d = &col;
	assert(chk(&asn_DEF_X, &x) == 0);
	col = Color_green;
	assert(chk(&asn_DEF_X, &x) != 0);
	x.d = NULL;
	memset(&grp, 0, sizeof(grp));
	grp.e = &five;
	x.ext1 = &grp;
	assert(chk(&asn_DEF_X, &x) != 0);
	grp.e = &two;
	assert(chk(&asn_DEF_X, &x) == 0);

	memset(&y, 0, sizeof(y));
	assert(asn_sequence_add(&y.list, &two) == 0);
	assert(asn_sequence_add(&y.list, &three) == 0);
	assert(chk(&asn_DEF_Y, &y) == 0);
	assert(asn_sequence_add(&y.list, &one) == 0);
	assert(chk(&asn_DEF_Y, &y) != 0);
	free(y.list.array);

	memset(&z, 0, sizeof(z));
	z.m.a = 9;
	assert(chk(&asn_DEF_Z, &z) != 0);	/* b PRESENT */
	z.m.b = &five;
	assert(chk(&asn_DEF_Z, &z) == 0);
	z.m.a = 8;
	assert(chk(&asn_DEF_Z, &z) != 0);	/* a (base-max) */
	z.m.b = NULL;
	z.m.a = 9;
	printf("check-432 done\n");
	return 0;
}
