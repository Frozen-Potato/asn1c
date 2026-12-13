/*
 * WITH COMPONENTS (X.680 51.8): components of [[ ]] groups, constraints of a
 * parent type that a derived type keeps (the "..." of a PartialSpecification
 * is not an extension marker), a contained subtype, extensible constraints.
 * See 428-inner-groups-inherit-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <GV.h>
#include <GA.h>
#include <GB.h>
#include <GF.h>
#include <P3.h>
#include <W.h>
#include <Ext.h>
#include <E2.h>
#include <Holder.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	asn_int_t v1 = 1, v3 = 3, v5 = 5, v7 = 7, v9 = 9, v10 = 10;
	BOOLEAN_t cb = 1;
	GV_t gv;
	GA_t ga;
	GB_t gb;
	GF_t gf;
	P3_t p3;
	W_t w;
	Ext_t ex;
	E2_t e2;
	Holder_t h;
	struct ext1 grp;

	/* GV: b (1..3), c PRESENT, d (5..6); the group is optional */
	memset(&gv, 0, sizeof(gv));
	gv.a = 1;
	assert(chk(&asn_DEF_GV, &gv) != 0);	/* c is absent */
	memset(&grp, 0, sizeof(grp));
	grp.b = 2;
	grp.c = &cb;
	gv.ext1 = &grp;
	assert(chk(&asn_DEF_GV, &gv) == 0);
	grp.b = 4;
	assert(chk(&asn_DEF_GV, &gv) != 0);
	grp.b = 3;
	gv.d = &v5;
	assert(chk(&asn_DEF_GV, &gv) == 0);
	gv.d = &v7;
	assert(chk(&asn_DEF_GV, &gv) != 0);
	grp.c = NULL;
	gv.d = NULL;
	assert(chk(&asn_DEF_GV, &gv) != 0);

	/* GB: b (1..3); the group is absent: no inner value, satisfied (51.8.9) */
	memset(&gb, 0, sizeof(gb));
	gb.a = 1;
	assert(chk(&asn_DEF_GB, &gb) == 0);
	gb.ext1 = &grp;
	grp.b = 9;
	assert(chk(&asn_DEF_GB, &gb) != 0);
	grp.b = 2;
	assert(chk(&asn_DEF_GB, &gb) == 0);

	/* GA: c ABSENT */
	memset(&ga, 0, sizeof(ga));
	ga.a = 1;
	assert(chk(&asn_DEF_GA, &ga) == 0);
	ga.ext1 = &grp;
	grp.c = NULL;
	assert(chk(&asn_DEF_GA, &ga) == 0);
	grp.c = &cb;
	assert(chk(&asn_DEF_GA, &ga) != 0);

	/* GF: a FullSpecification, c is ABSENT as it is not listed */
	memset(&gf, 0, sizeof(gf));
	gf.a = 1;
	grp.c = NULL;
	gf.ext1 = &grp;
	assert(chk(&asn_DEF_GF, &gf) != 0);	/* d is listed: PRESENT (51.8.10.3) */
	gf.d = &v5;
	assert(chk(&asn_DEF_GF, &gf) == 0);
	grp.c = &cb;
	assert(chk(&asn_DEF_GF, &gf) != 0);
	gf.ext1 = NULL;
	assert(chk(&asn_DEF_GF, &gf) == 0);
	gf.d = NULL;

	/* P3: a (1..9), a (2..4), b PRESENT */
	memset(&p3, 0, sizeof(p3));
	p3.a = 3;
	assert(chk(&asn_DEF_P3, &p3) != 0);	/* b absent */
	p3.b = &v1;
	assert(chk(&asn_DEF_P3, &p3) == 0);
	p3.a = 5;
	assert(chk(&asn_DEF_P3, &p3) != 0);	/* in P, not in P2 */
	p3.a = 1;
	assert(chk(&asn_DEF_P3, &p3) != 0);	/* in P, not in P2 */
	p3.a = 4;
	assert(chk(&asn_DEF_P3, &p3) == 0);

	/* W: a (1..9) through the contained subtype, c PRESENT */
	memset(&w, 0, sizeof(w));
	w.a = 3;
	w.c = &v1;
	assert(chk(&asn_DEF_W, &w) == 0);
	w.a = 10;
	assert(chk(&asn_DEF_W, &w) != 0);
	w.a = 3;
	w.c = NULL;
	assert(chk(&asn_DEF_W, &w) != 0);

	/* Ext is extensible: no check; E2 has the root of it: a (1..9) */
	memset(&ex, 0, sizeof(ex));
	ex.a = 10;
	assert(chk(&asn_DEF_Ext, &ex) == 0);
	memset(&e2, 0, sizeof(e2));
	e2.a = 10;
	e2.b = &v1;
	assert(chk(&asn_DEF_E2, &e2) != 0);
	e2.a = 9;
	assert(chk(&asn_DEF_E2, &e2) == 0);
	e2.b = NULL;
	assert(chk(&asn_DEF_E2, &e2) != 0);

	/* members */
	memset(&h, 0, sizeof(h));
	h.p.a = 2;
	h.p.b = &v9;
	h.q.a = 3;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	h.p.a = 5;
	assert(chk(&asn_DEF_Holder, &h) != 0);	/* p: a (2..4) of P2 */
	h.p.a = 4;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	h.q.a = 9;
	assert(chk(&asn_DEF_Holder, &h) != 0);	/* q: a (2..4) of P2 */
	h.q.a = 4;
	h.q.c = &v10;
	assert(chk(&asn_DEF_Holder, &h) != 0);	/* q: c ABSENT */
	h.q.c = NULL;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	(void)v3;
	printf("check-428 done\n");
	return 0;
}
