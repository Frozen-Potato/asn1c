/*
 * WITH COMPONENTS and WITH COMPONENT joined by UNION, INTERSECTION, EXCEPT
 * and ALL EXCEPT (X.680 51.8), with the constraints of the parent type, as an
 * alias, as a member and as a type written in place. See
 * 444-inner-combined-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Either.h>
#include <Ranges.h>
#include <Both.h>
#include <NotSmall.h>
#include <NoB.h>
#include <Child.h>
#include <Serial.h>
#include <Ext.h>
#include <TU.h>
#include <ChU.h>
#include <ChX.h>
#include <LU.h>
#include <LX.h>
#include <NU.h>
#include <H.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

/* a value of S with a, and b and c if given */
static void
mk(S_t *s, asn_int_t *a, asn_int_t *b, BOOLEAN_t *c, asn_int_t av,
   asn_int_t bv, BOOLEAN_t cv, int hb, int hc) {
	memset(s, 0, sizeof(*s));
	*a = av; *b = bv; *c = cv;
	s->a = av;
	s->b = hb ? b : NULL;
	s->c = hc ? c : NULL;
}

int
main(void) {
	S_t s;
	asn_int_t a = 0, b = 0;
	BOOLEAN_t c = 0;
	Either_t *e = (Either_t *)&s;	/* the same layout */
	TU_t tu;
	asn_int_t x = 1;
	BOOLEAN_t y = 1;
	ChU_t cu;
	ChX_t cx;
	LU_t lu;
	LX_t lx;
	NU_t nu;
	asn_int_t e1 = 1, e2 = 2, e5 = 5, e6 = 6, e9 = 9, e10 = 10;
	IA5String_t s1, s2, s3;
	H_t h;
	asn_int_t hb = 7;
	BOOLEAN_t hc = 1;
	asn_int_t p = 1, q = 1;

	/* Either: b present or c present */
	mk(&s, &a, &b, &c, 1, 1, 1, 0, 0);
	assert(chk(&asn_DEF_Either, e) != 0);
	mk(&s, &a, &b, &c, 1, 1, 1, 1, 0);
	assert(chk(&asn_DEF_Either, e) == 0);
	mk(&s, &a, &b, &c, 1, 1, 1, 0, 1);
	assert(chk(&asn_DEF_Either, e) == 0);
	mk(&s, &a, &b, &c, 1, 1, 1, 1, 1);
	assert(chk(&asn_DEF_Either, e) == 0);

	/* Ranges: 1..3 or 7..9 */
	mk(&s, &a, &b, &c, 2, 0, 0, 0, 0);
	assert(chk(&asn_DEF_Ranges, &s) == 0);
	mk(&s, &a, &b, &c, 8, 0, 0, 0, 0);
	assert(chk(&asn_DEF_Ranges, &s) == 0);
	mk(&s, &a, &b, &c, 5, 0, 0, 0, 0);
	assert(chk(&asn_DEF_Ranges, &s) != 0);
	mk(&s, &a, &b, &c, 10, 0, 0, 0, 0);
	assert(chk(&asn_DEF_Ranges, &s) != 0);

	/* Both */
	mk(&s, &a, &b, &c, 1, 1, 1, 1, 0);
	assert(chk(&asn_DEF_Both, &s) != 0);
	mk(&s, &a, &b, &c, 1, 1, 1, 1, 1);
	assert(chk(&asn_DEF_Both, &s) == 0);

	/* NotSmall: b is there and is not in 1..3 */
	mk(&s, &a, &b, &c, 1, 5, 0, 1, 0);
	assert(chk(&asn_DEF_NotSmall, &s) == 0);
	mk(&s, &a, &b, &c, 1, 2, 0, 1, 0);
	assert(chk(&asn_DEF_NotSmall, &s) != 0);
	mk(&s, &a, &b, &c, 1, 2, 0, 0, 0);
	assert(chk(&asn_DEF_NotSmall, &s) != 0);	/* no b */

	/* NoB: ALL EXCEPT b present */
	mk(&s, &a, &b, &c, 1, 2, 0, 0, 0);
	assert(chk(&asn_DEF_NoB, &s) == 0);
	mk(&s, &a, &b, &c, 1, 2, 0, 1, 0);
	assert(chk(&asn_DEF_NoB, &s) != 0);

	/* Child: the parent's a (1..9) and the union */
	mk(&s, &a, &b, &c, 5, 0, 1, 0, 1);
	assert(chk(&asn_DEF_Child, &s) == 0);
	mk(&s, &a, &b, &c, 50, 0, 1, 0, 1);
	assert(chk(&asn_DEF_Child, &s) != 0);	/* the parent's */
	mk(&s, &a, &b, &c, 5, 0, 1, 0, 0);
	assert(chk(&asn_DEF_Child, &s) != 0);	/* the union */

	/* Serial: (1..5 | 7..9) and 4..8: 4, 5, 7, 8 */
	{
		int v, expect;
		for(v = 0; v <= 10; v++) {
			expect = (v == 4 || v == 5 || v == 7 || v == 8);
			mk(&s, &a, &b, &c, v, 0, 0, 0, 0);
			assert((chk(&asn_DEF_Serial, &s) == 0) == expect);
		}
	}

	/* Ext: extensible, nothing is checked */
	mk(&s, &a, &b, &c, 1, 1, 1, 0, 0);
	assert(chk(&asn_DEF_Ext, &s) == 0);

	/* TU */
	memset(&tu, 0, sizeof(tu));
	assert(chk(&asn_DEF_TU, &tu) != 0);
	tu.x = &x;
	assert(chk(&asn_DEF_TU, &tu) == 0);
	x = 2;
	assert(chk(&asn_DEF_TU, &tu) != 0);
	tu.y = &y;
	assert(chk(&asn_DEF_TU, &tu) == 0);
	y = 0;
	assert(chk(&asn_DEF_TU, &tu) != 0);
	x = 1;
	assert(chk(&asn_DEF_TU, &tu) == 0);

	/* ChU: i (1..5) or b, no other */
	memset(&cu, 0, sizeof(cu));
	cu.present = Ch_PR_i;
	cu.choice.i = 3;
	assert(chk(&asn_DEF_ChU, &cu) == 0);
	cu.choice.i = 6;
	assert(chk(&asn_DEF_ChU, &cu) != 0);
	cu.present = Ch_PR_b;
	cu.choice.b = 0;
	assert(chk(&asn_DEF_ChU, &cu) == 0);
	cu.present = Ch_PR_o;
	assert(chk(&asn_DEF_ChU, &cu) != 0);

	/* ChX: anything but o */
	memset(&cx, 0, sizeof(cx));
	cx.present = Ch_PR_i;
	assert(chk(&asn_DEF_ChX, &cx) == 0);
	cx.present = Ch_PR_o;
	assert(chk(&asn_DEF_ChX, &cx) != 0);

	/* LU: one element, or all of them in 1..3 */
	memset(&lu, 0, sizeof(lu));
	assert(chk(&asn_DEF_LU, &lu) == 0);	/* all of none */
	assert(asn_sequence_add(&lu.list, &e9) == 0);
	assert(chk(&asn_DEF_LU, &lu) == 0);	/* the size */
	assert(asn_sequence_add(&lu.list, &e1) == 0);
	assert(chk(&asn_DEF_LU, &lu) != 0);	/* 9 and 1 */
	asn_sequence_del(&lu.list, 0, 0);
	assert(asn_sequence_add(&lu.list, &e2) == 0);
	assert(chk(&asn_DEF_LU, &lu) == 0);	/* 1 and 2 */
	free(lu.list.array);

	/* LX: all in 1..9 and not all in 5..9 */
	memset(&lx, 0, sizeof(lx));
	assert(chk(&asn_DEF_LX, &lx) != 0);	/* none: all in 5..9 */
	assert(asn_sequence_add(&lx.list, &e5) == 0);
	assert(chk(&asn_DEF_LX, &lx) != 0);
	assert(asn_sequence_add(&lx.list, &e1) == 0);
	assert(chk(&asn_DEF_LX, &lx) == 0);
	assert(asn_sequence_add(&lx.list, &e10) == 0);
	assert(chk(&asn_DEF_LX, &lx) != 0);	/* 10 */
	free(lx.list.array);

	/* NU */
	memset(&s1, 0, sizeof(s1)); memset(&s2, 0, sizeof(s2));
	memset(&s3, 0, sizeof(s3));
	s1.buf = (uint8_t *)"a"; s1.size = 1;
	s2.buf = (uint8_t *)"ab"; s2.size = 2;
	s3.buf = (uint8_t *)"abc"; s3.size = 3;
	memset(&nu, 0, sizeof(nu));
	assert(asn_set_add(&nu.list, &s1) == 0);
	assert(chk(&asn_DEF_NU, &nu) == 0);
	assert(asn_set_add(&nu.list, &s1) == 0);
	assert(chk(&asn_DEF_NU, &nu) == 0);
	assert(asn_set_add(&nu.list, &s2) == 0);
	assert(chk(&asn_DEF_NU, &nu) != 0);
	free(nu.list.array);
	memset(&nu, 0, sizeof(nu));
	assert(asn_set_add(&nu.list, &s3) == 0);
	assert(chk(&asn_DEF_NU, &nu) == 0);
	free(nu.list.array);
	(void)e6;

	/* H: members */
	memset(&h, 0, sizeof(h));
	h.m.a = 1;
	h.m.b = &hb;
	h.n.p = &p;
	assert(asn_sequence_add(&h.l.list, &e5) == 0);
	assert(asn_sequence_add(&h.l.list, &e6) == 0);
	assert(chk(&asn_DEF_H, &h) == 0);	/* the size is 2 */
	h.m.b = NULL;
	assert(chk(&asn_DEF_H, &h) != 0);
	h.m.c = &hc;
	assert(chk(&asn_DEF_H, &h) == 0);
	h.n.q = &q;
	assert(chk(&asn_DEF_H, &h) != 0);	/* both p and q */
	h.n.p = NULL;
	assert(chk(&asn_DEF_H, &h) == 0);
	asn_sequence_add(&h.l.list, &e5);
	assert(chk(&asn_DEF_H, &h) != 0);	/* size 3, 6 is not 5 */
	asn_sequence_del(&h.l.list, 1, 0);
	assert(chk(&asn_DEF_H, &h) == 0);	/* all 5 */
	free(h.l.list.array);

	(void)e;
	printf("Done\n");
	return 0;
}
