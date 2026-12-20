/*
 * Row 507: an instance of a parameterized object set whose body has the
 * extension marker, in a table constraint (X.681 12.5, X.682 10.3): the
 * relation of the open type holds, and the extensible set takes an id that
 * its objects do not have (X.681 12.9), as the set of the assignment does;
 * the instance without the marker does not.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <D.h>
#include <G.h>
#include <H.h>
#include <K.h>

static int
check(const asn_TYPE_descriptor_t *td, const void *p) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(td, p, err, &len);
}

int
main(void) {
	B_t b;
	D_t d;
	G_t g;
	H_t h;
	K_t k;

	memset(&b, 0, sizeof(b));
	b.id = 1;
	b.v.present = B__v_PR_BOOLEAN;
	b.v.choice.BOOLEAN = 1;
	assert(check(&asn_DEF_B, &b) == 0);
	b.id = 2;	/* the type of the object 2 is INTEGER */
	assert(check(&asn_DEF_B, &b) != 0);
	b.id = 9;	/* not an object of the set, the set is extensible */
	assert(check(&asn_DEF_B, &b) == 0);

	memset(&d, 0, sizeof(d));
	d.id = 3;
	assert(check(&asn_DEF_D, &d) == 0);
	d.id = 1;
	assert(check(&asn_DEF_D, &d) == 0);
	d.id = 9;
	assert(check(&asn_DEF_D, &d) == 0);

	memset(&g, 0, sizeof(g));
	g.id = 2;
	assert(check(&asn_DEF_G, &g) == 0);
	g.id = 9;
	assert(check(&asn_DEF_G, &g) == 0);

	memset(&k, 0, sizeof(k));
	k.id = 9;
	assert(check(&asn_DEF_K, &k) == 0);

	memset(&h, 0, sizeof(h));
	h.id = 2;
	assert(check(&asn_DEF_H, &h) == 0);
	h.id = 9;
	assert(check(&asn_DEF_H, &h) != 0);
	(void)(sizeof(A_t));
	return 0;
}
