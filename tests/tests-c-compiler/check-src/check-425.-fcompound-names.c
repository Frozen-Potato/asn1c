/*
 * WITH COMPONENTS (X.680 51.8) on a SEQUENCE and a SET: the presence and the
 * value constraints of the components are checked by asn_check_constraints(),
 * as an alias, as a member and as a type written in place; the encodings do
 * not change (X.691 10.3.18, X.696 8.2). See 425-inner-sequence-set-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <AValue.h>
#include <AStr.h>
#include <AAlpha.h>
#include <ADef.h>
#include <APres.h>
#include <AOpt.h>
#include <AFull.h>
#include <Holder.h>
#include <StC.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	asn_int_t bv = 3;
	asn_int_t gv = 5;
	BOOLEAN_t cv = 1;
	long dv;
	IA5String_t ev;
	OCTET_STRING_t fv;
	AValue_t av;
	AStr_t as;
	AAlpha_t aa;
	ADef_t ad;
	APres_t ap;
	AOpt_t ao;
	AFull_t af;
	Holder_t h;
	StC_t sc;

	memset(&ev, 0, sizeof(ev));
	memset(&fv, 0, sizeof(fv));
	(void)dv;

	/* a (1..9): in and out; d (red | blue) when present */
	memset(&av, 0, sizeof(av));
	av.a = 5;
	assert(chk(&asn_DEF_AValue, &av) == 0);
	av.a = 10;
	assert(chk(&asn_DEF_AValue, &av) != 0);
	av.a = 0;
	assert(chk(&asn_DEF_AValue, &av) != 0);
	av.a = 9;
	assert(chk(&asn_DEF_AValue, &av) == 0);
	{
		Color_t col = Color_green;
		av.d = &col;
		assert(chk(&asn_DEF_AValue, &av) != 0);
		col = Color_blue;
		assert(chk(&asn_DEF_AValue, &av) == 0);
		col = Color_red;
		assert(chk(&asn_DEF_AValue, &av) == 0);
	}

	/* a value constraint on an absent OPTIONAL component holds (51.8.9) */
	memset(&as, 0, sizeof(as));
	as.a = 1;
	assert(chk(&asn_DEF_AStr, &as) == 0);
	ev.buf = (uint8_t *)"abcd"; ev.size = 4;
	as.e = &ev;
	assert(chk(&asn_DEF_AStr, &as) != 0);
	ev.size = 3;
	assert(chk(&asn_DEF_AStr, &as) == 0);
	ev.size = 1;
	assert(chk(&asn_DEF_AStr, &as) != 0);
	ev.size = 2;
	fv.buf = (uint8_t *)"xy"; fv.size = 2;
	as.f = &fv;
	assert(chk(&asn_DEF_AStr, &as) != 0);
	fv.size = 1;
	assert(chk(&asn_DEF_AStr, &as) == 0);

	/* FROM */
	memset(&aa, 0, sizeof(aa));
	aa.a = 1;
	ev.buf = (uint8_t *)"abcabc"; ev.size = 6;
	aa.e = &ev;
	assert(chk(&asn_DEF_AAlpha, &aa) == 0);
	ev.buf = (uint8_t *)"abd"; ev.size = 3;
	assert(chk(&asn_DEF_AAlpha, &aa) != 0);

	/* a DEFAULT component has a value, which is constrained */
	memset(&ad, 0, sizeof(ad));
	ad.a = 1;
	assert(chk(&asn_DEF_ADef, &ad) == 0);	/* absent: its DEFAULT 5 */
	ad.g = &gv;
	assert(chk(&asn_DEF_ADef, &ad) == 0);
	gv = 7;
	assert(chk(&asn_DEF_ADef, &ad) != 0);
	gv = 5;

	/* PRESENT, ABSENT, OPTIONAL */
	memset(&ap, 0, sizeof(ap));
	ap.a = 1;
	assert(chk(&asn_DEF_APres, &ap) != 0);		/* b absent */
	ap.b = &bv;
	assert(chk(&asn_DEF_APres, &ap) == 0);
	ap.c = &cv;
	assert(chk(&asn_DEF_APres, &ap) != 0);		/* c present */
	memset(&ao, 0, sizeof(ao));
	ao.a = 1;
	assert(chk(&asn_DEF_AOpt, &ao) == 0);
	ao.b = &bv;
	assert(chk(&asn_DEF_AOpt, &ao) == 0);

	/* FullSpecification */
	memset(&af, 0, sizeof(af));
	af.a = 7;
	assert(chk(&asn_DEF_AFull, &af) != 0);		/* b is PRESENT */
	af.b = &bv;
	assert(chk(&asn_DEF_AFull, &af) == 0);
	bv = 4;
	assert(chk(&asn_DEF_AFull, &af) != 0);		/* b (3) */
	bv = 3;
	gv = 11;
	af.g = &gv;
	assert(chk(&asn_DEF_AFull, &af) != 0);		/* g (1..10) */
	gv = 10;
	assert(chk(&asn_DEF_AFull, &af) == 0);
	af.c = &cv;
	assert(chk(&asn_DEF_AFull, &af) != 0);		/* c is ABSENT */
	af.c = NULL;
	{
		Color_t col = Color_red;
		af.d = &col;
		assert(chk(&asn_DEF_AFull, &af) != 0);	/* d is ABSENT */
		af.d = NULL;
	}
	af.e = &ev;
	assert(chk(&asn_DEF_AFull, &af) != 0);
	af.e = NULL;
	assert(chk(&asn_DEF_AFull, &af) == 0);

	/* members: of a defined type and of a type written in place */
	memset(&h, 0, sizeof(h));
	h.m.a = 1;
	h.n.x = 2;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	h.m.a = 3;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	h.m.a = 2;
	h.n.x = 4;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	h.n.x = 3;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	h.n.y = &bv;
	assert(chk(&asn_DEF_Holder, &h) != 0);

	/* a SET: constraints in any order */
	memset(&sc, 0, sizeof(sc));
	sc.p = 2;
	assert(chk(&asn_DEF_StC, &sc) != 0);
	sc.q = &cv;
	assert(chk(&asn_DEF_StC, &sc) != 0);
	ev.buf = (uint8_t *)"z"; ev.size = 1;
	sc.r = &ev;
	assert(chk(&asn_DEF_StC, &sc) == 0);
	sc.p = 4;
	assert(chk(&asn_DEF_StC, &sc) != 0);

	/* The encodings are those of the types without the constraints */
	{
		AValue_t x;
		uint8_t buf[100];
		asn_enc_rval_t er;
		memset(&x, 0, sizeof(x));
		x.a = 5;
		er = der_encode_to_buffer(&asn_DEF_AValue, &x, buf, sizeof(buf));
		assert(er.encoded == 5);
		assert(memcmp(buf, "\x30\x03\x80\x01\x05", 5) == 0);
		(void)er;
	}
	printf("check-425 done\n");
	return 0;
}
