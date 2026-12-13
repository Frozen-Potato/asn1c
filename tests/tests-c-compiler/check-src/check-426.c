/*
 * WITH COMPONENTS (X.680 51.8.10.2) on a CHOICE: PRESENT, ABSENT, a value
 * constraint of an alternative, a FullSpecification, as an alias, as a member
 * and as a type written in place. See 426-inner-choice-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <OnlyI.h>
#include <NotB.h>
#include <IRange.h>
#include <Full.h>
#include <FullPres.h>
#include <Holder.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	IA5String_t s2;
	OnlyI_t oi;
	NotB_t nb;
	IRange_t ir;
	Full_t fu;
	FullPres_t fp;
	Holder_t h;

	memset(&s2, 0, sizeof(s2));
	s2.buf = (uint8_t *)"ab"; s2.size = 2;

	memset(&oi, 0, sizeof(oi));
	oi.present = Ch_PR_i;
	oi.choice.i = 100;
	assert(chk(&asn_DEF_OnlyI, &oi) == 0);
	oi.present = Ch_PR_b;
	assert(chk(&asn_DEF_OnlyI, &oi) != 0);
	oi.present = Ch_PR_s;
	assert(chk(&asn_DEF_OnlyI, &oi) != 0);

	memset(&nb, 0, sizeof(nb));
	nb.present = Ch_PR_i;
	assert(chk(&asn_DEF_NotB, &nb) == 0);
	nb.present = Ch_PR_b;
	assert(chk(&asn_DEF_NotB, &nb) != 0);
	nb.present = Ch_PR_s;
	nb.choice.s = s2;
	assert(chk(&asn_DEF_NotB, &nb) == 0);

	memset(&ir, 0, sizeof(ir));
	ir.present = Ch_PR_i;
	ir.choice.i = 9;
	assert(chk(&asn_DEF_IRange, &ir) == 0);
	ir.choice.i = 10;
	assert(chk(&asn_DEF_IRange, &ir) != 0);
	ir.present = Ch_PR_s;
	ir.choice.s = s2;
	assert(chk(&asn_DEF_IRange, &ir) == 0);
	ir.choice.s.size = 1;
	assert(chk(&asn_DEF_IRange, &ir) != 0);
	ir.present = Ch_PR_b;
	ir.choice.b = 1;
	assert(chk(&asn_DEF_IRange, &ir) == 0);	/* not listed: no constraint */

	memset(&fu, 0, sizeof(fu));
	fu.present = Ch_PR_i;
	fu.choice.i = 5;
	assert(chk(&asn_DEF_Full, &fu) == 0);
	fu.choice.i = 7;
	assert(chk(&asn_DEF_Full, &fu) != 0);
	fu.present = Ch_PR_s;
	fu.choice.s = s2;
	assert(chk(&asn_DEF_Full, &fu) == 0);
	fu.present = Ch_PR_b;		/* implied ABSENT */
	assert(chk(&asn_DEF_Full, &fu) != 0);
	fu.present = Ch_PR_o;
	assert(chk(&asn_DEF_Full, &fu) != 0);
	fu.present = Ch_PR_x;		/* an extension addition: ABSENT too */
	assert(chk(&asn_DEF_Full, &fu) != 0);

	memset(&fp, 0, sizeof(fp));
	fp.present = Ch_PR_s;
	fp.choice.s = s2;
	assert(chk(&asn_DEF_FullPres, &fp) == 0);
	fp.present = Ch_PR_i;
	assert(chk(&asn_DEF_FullPres, &fp) != 0);

	memset(&h, 0, sizeof(h));
	h.c.present = Ch_PR_o;
	h.d.present = d_PR_p;
	h.d.choice.p = 1;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	h.d.choice.p = 3;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	h.d.choice.p = 2;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	h.d.present = d_PR_q;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	h.d.present = d_PR_p;
	h.c.present = Ch_PR_i;
	assert(chk(&asn_DEF_Holder, &h) != 0);

	printf("check-426 done\n");
	return 0;
}
