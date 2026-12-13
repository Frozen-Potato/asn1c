/*
 * Unions, EXCEPT and DEFAULT components of X.680 51.8 on types with extension
 * addition groups, COMPONENTS OF, extensible parents and CHOICE additions.
 * See 452-inner-phase3-groups-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <G1.h>
#include <G2.h>
#include <G3.h>
#include <C1.h>
#include <E.h>
#include <E1.h>
#include <ChU.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	G_t g;
	struct ext1 e1;
	struct ext2 e2;
	asn_int_t g2 = 2, hv = 9;
	BOOLEAN_t kv = 1;
	C_t c;
	asn_int_t q = 4;
	ChU_t cu;

	memset(&g, 0, sizeof(g));
	g.x = 1;
	/* every addition is absent: g is its default 5, not in 1..3 */
	assert(chk(&asn_DEF_G1, &g) != 0);
	assert(chk(&asn_DEF_G2, &g) != 0);
	assert(chk(&asn_DEF_G3, &g) == 0);
	/* the first group is there, g is its default 5 */
	memset(&e1, 0, sizeof(e1));
	e1.h = &hv;
	g.ext1 = &e1;
	assert(chk(&asn_DEF_G1, &g) != 0);
	assert(chk(&asn_DEF_G2, &g) == 0);
	e1.g = &g2;
	assert(chk(&asn_DEF_G1, &g) == 0);
	g.ext1 = NULL;
	memset(&e2, 0, sizeof(e2));
	e2.k = &kv;
	g.ext2 = &e2;
	assert(chk(&asn_DEF_G2, &g) == 0);
	assert(chk(&asn_DEF_G3, &g) != 0);

	memset(&c, 0, sizeof(c));
	assert(chk(&asn_DEF_C1, &c) != 0);
	c.q = &q;
	assert(chk(&asn_DEF_C1, &c) == 0);
	c.q = NULL;
	c.r = &kv;
	assert(chk(&asn_DEF_C1, &c) == 0);

	/* E is extensible: nothing is checked; E1 has the root of E: h */
	memset(&g, 0, sizeof(g));
	memset(&e1, 0, sizeof(e1));
	memset(&e2, 0, sizeof(e2));
	g.x = 1;
	assert(chk(&asn_DEF_E, &g) == 0);
	assert(chk(&asn_DEF_E1, &g) != 0);	/* no h */
	e1.h = &hv;
	g.ext1 = &e1;
	assert(chk(&asn_DEF_E1, &g) == 0);	/* x is 1 */
	g.x = 2;
	assert(chk(&asn_DEF_E1, &g) != 0);
	e2.k = &kv;
	g.ext2 = &e2;
	assert(chk(&asn_DEF_E1, &g) == 0);

	memset(&cu, 0, sizeof(cu));
	cu.present = Ch_PR_i;
	cu.choice.i = 1;
	assert(chk(&asn_DEF_ChU, &cu) == 0);
	cu.choice.i = 2;
	assert(chk(&asn_DEF_ChU, &cu) != 0);
	cu.present = Ch_PR_z;
	assert(chk(&asn_DEF_ChU, &cu) == 0);

	printf("check-452 done\n");
	return 0;
}
