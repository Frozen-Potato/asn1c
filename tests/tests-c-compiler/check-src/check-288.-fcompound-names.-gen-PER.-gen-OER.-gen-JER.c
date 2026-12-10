/*
 * A SEQUENCE or SET with open types selected through different object sets
 * (see 288-two-open-type-sets-OK.asn1; X.682 10.7, 10.12, 10.15): each open
 * type is selected, checked and coded through the table of the set its own
 * constraint names, in every syntax. The wrong type for an id of the other
 * set is refused; the bytes of each open type are those of the plain type.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Two.h>
#include <TwoCls.h>
#include <TwoRev.h>
#include <TwoMix.h>
#include <TwoSet.h>
#include <TwoOpt.h>
#include <TwoGrp.h>
#include <TwoAlt.h>
#include <TwoAltIn.h>
#include <TwoList.h>
#include <TwoUp.h>
#include <TwoExt.h>
#include <TwoExtRev.h>
#include <Same.h>
#include <One1.h>
#include <One2.h>
#include <PlainBU.h>
#include <PlainIO.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_CANONICAL_OER, ATS_JER
};
#define NSYN (sizeof(syntaxes) / sizeof(syntaxes[0]))

static uint8_t ab[] = "ab";

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

/* the value encodes and decodes to an equal value in every syntax */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;
	assert(check(td, st) == 0);
	for(i = 0; i < NSYN; i++) {
		void *back = 0;
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syntaxes[i], td, st);
		asn_dec_rval_t rv;
		assert(r.buffer);
		rv = asn_decode(0, syntaxes[i], td, &back, r.buffer,
		                (size_t)r.result.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		assert(check(td, back) == 0);
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/* S1: id 1 is a BOOLEAN, id 2 an INTEGER (0..255); `bad` the other type */
#define FILL1(v, PFX, id, bad)                                             \
	do {                                                                   \
		if(((id) == 1) != (bad)) {                                         \
			(v).present = PFX##_PR_BOOLEAN;                                \
			(v).choice.BOOLEAN = 1;                                        \
		} else {                                                           \
			(v).present = PFX##_PR_INTEGER_0_255_;                         \
			(v).choice.INTEGER_0_255_ = 77;                                \
		}                                                                  \
	} while(0)

/* S2: id 5 is an OCTET STRING (SIZE(1..4)), id 6 a UTF8String */
#define FILL2(v, PFX, id, bad)                                             \
	do {                                                                   \
		if(((id) == 5) != (bad)) {                                         \
			(v).present = PFX##_PR_OCTET_STRING_SIZE_1_4_;                 \
			(v).choice.OCTET_STRING_SIZE_1_4_.buf = ab;                    \
			(v).choice.OCTET_STRING_SIZE_1_4_.size = 2;                    \
		} else {                                                           \
			(v).present = PFX##_PR_UTF8String;                             \
			(v).choice.UTF8String.buf = ab;                                \
			(v).choice.UTF8String.size = 2;                                \
		}                                                                  \
	} while(0)

#define OK1(id) ((id) == 1 || (id) == 2)
#define OK2(id) ((id) == 5 || (id) == 6)

/*
 * The ids c1 in 0..3 (S1 has 1 and 2) and c2 in 4..7 (S2 has 5 and 6), the
 * open types right or wrong for the id: valid only when all four are right.
 */
#define LOOP2(BODY)                                                        \
	for(c1 = 0; c1 <= 3; c1++)                                             \
		for(c2 = 4; c2 <= 7; c2++)                                         \
			for(bad = 0; bad < 4; bad++) {                                 \
				int bad1 = bad & 1, bad2 = bad >> 1;                       \
				int valid = OK1(c1) && OK2(c2) && !bad1 && !bad2;          \
				(void)valid; (void)bad1; (void)bad2;                       \
				BODY                                                       \
			}

#define FOUR(T)                                                            \
	LOOP2(                                                                 \
		T##_t x;                                                           \
		memset(&x, 0, sizeof(x));                                          \
		x.c1 = c1;                                                         \
		x.c2 = c2;                                                         \
		FILL1(x.v1, T##__v1, c1, bad1);                                    \
		FILL2(x.v2, T##__v2, c2, bad2);                                    \
		assert((check(&asn_DEF_##T, &x) == 0) == valid);                   \
		if(valid) roundtrip(&asn_DEF_##T, &x);                             \
	)

static void
encode(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
       const void *st, uint8_t **buf, size_t *len) {
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	assert(r.buffer && r.result.encoded > 0);
	*buf = r.buffer;
	*len = (size_t)r.result.encoded;
}

/*
 * The bytes of Two are those of One1 followed by those of One2 (UPER, APER
 * and OER carry the components one after the other, each open type as its
 * length and complete encoding), and those of the plain types in DER.
 */
static void
bytes(void) {
	static const int ids1[2] = {1, 2}, ids2[2] = {5, 6};
	int i, j;
	for(i = 0; i < 2; i++) {
		for(j = 0; j < 2; j++) {
			Two_t two;
			One1_t one1;
			One2_t one2;
			uint8_t *a, *b, *c, *d;
			size_t al, bl, cl, dl, s;
			static const enum asn_transfer_syntax cat[] = {
				ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
				ATS_BASIC_OER, ATS_CANONICAL_OER
			};

			memset(&two, 0, sizeof(two));
			memset(&one1, 0, sizeof(one1));
			memset(&one2, 0, sizeof(one2));
			two.c1 = one1.c1 = ids1[i];
			two.c2 = one2.c2 = ids2[j];
			FILL1(two.v1, Two__v1, ids1[i], 0);
			FILL1(one1.v1, One1__v1, ids1[i], 0);
			FILL2(two.v2, Two__v2, ids2[j], 0);
			FILL2(one2.v2, One2__v2, ids2[j], 0);
			for(s = 0; s < sizeof(cat) / sizeof(cat[0]); s++) {
				encode(cat[s], &asn_DEF_Two, &two, &a, &al);
				encode(cat[s], &asn_DEF_One1, &one1, &b, &bl);
				encode(cat[s], &asn_DEF_One2, &one2, &c, &cl);
				assert(al == bl + cl);
				assert(memcmp(a, b, bl) == 0);
				assert(memcmp(a + bl, c, cl) == 0);
				free(a); free(b); free(c);
			}

			/* DER: the same bytes as the plain type */
			encode(ATS_DER, &asn_DEF_Two, &two, &a, &al);
			if(i == 0 && j == 1) {
				PlainBU_t p;
				memset(&p, 0, sizeof(p));
				p.c1 = 1;
				p.v1 = 1;
				p.c2 = 6;
				p.v2.buf = ab;
				p.v2.size = 2;
				encode(ATS_DER, &asn_DEF_PlainBU, &p, &d, &dl);
				assert(al == dl && memcmp(a, d, al) == 0);
				free(d);
			}
			if(i == 1 && j == 0) {
				PlainIO_t p;
				memset(&p, 0, sizeof(p));
				p.c1 = 2;
				p.v1 = 77;
				p.c2 = 5;
				p.v2.buf = ab;
				p.v2.size = 2;
				encode(ATS_DER, &asn_DEF_PlainIO, &p, &d, &dl);
				assert(al == dl && memcmp(a, d, al) == 0);
				free(d);
			}
			free(a);
		}
	}
}

int
main(void) {
	asn_int_t c1, c2;
	int bad;

	FOUR(Two);
	FOUR(TwoRev);
	FOUR(TwoMix);
	FOUR(TwoSet);
	/* the extensible set E1 has the ids 1 and 2 here, S2 has 5 and 6 */
	for(c1 = 1; c1 <= 2; c1++) {
		for(c2 = 4; c2 <= 7; c2++) {
			for(bad = 0; bad < 4; bad++) {
				int bad1 = bad & 1, bad2 = bad >> 1;
				int valid = OK2(c2) && !bad1 && !bad2;
				TwoExt_t x;
				TwoExtRev_t y;
				memset(&x, 0, sizeof(x));
				memset(&y, 0, sizeof(y));
				x.c1 = y.c1 = c1;
				x.c2 = y.c2 = c2;
				FILL1(x.v1, TwoExt__v1, c1, bad1);
				FILL2(x.v2, TwoExt__v2, c2, bad2);
				FILL1(y.v1, TwoExtRev__v1, c1, bad1);
				FILL2(y.v2, TwoExtRev__v2, c2, bad2);
				assert((check(&asn_DEF_TwoExt, &x) == 0) == valid);
				assert((check(&asn_DEF_TwoExtRev, &y) == 0) == valid);
				if(valid) {
					roundtrip(&asn_DEF_TwoExt, &x);
					roundtrip(&asn_DEF_TwoExtRev, &y);
				}
			}
		}
	}
	bytes();

	/* Same: both ids of S1, 1 and 2 */
	for(c1 = 1; c1 <= 2; c1++) {
		for(c2 = 1; c2 <= 2; c2++) {
			Same_t x;
			memset(&x, 0, sizeof(x));
			x.c1 = c1;
			x.c2 = c2;
			FILL1(x.v1, Same__v1, c1, 0);
			FILL1(x.v2, Same__v2, c2, 0);
			roundtrip(&asn_DEF_Same, &x);
		}
	}

	/* two classes: S1 of CL, T1 of CL2 (7 is a BOOLEAN, 8 an IA5String) */
	for(c1 = 0; c1 <= 3; c1++) {
		asn_int_t d;
		for(d = 6; d <= 9; d++) {
			for(bad = 0; bad < 4; bad++) {
				int bad1 = bad & 1, bad2 = bad >> 1;
				int valid = OK1(c1) && (d == 7 || d == 8) && !bad1 && !bad2;
				TwoCls_t x;
				memset(&x, 0, sizeof(x));
				x.c1 = c1;
				x.d = d;
				FILL1(x.v1, TwoCls__v1, c1, bad1);
				if((d == 7) != bad2) {
					x.w.present = TwoCls__w_PR_BOOLEAN;
					x.w.choice.BOOLEAN = 1;
				} else {
					x.w.present = TwoCls__w_PR_IA5String;
					x.w.choice.IA5String.buf = ab;
					x.w.choice.IA5String.size = 2;
				}
				assert((check(&asn_DEF_TwoCls, &x) == 0) == valid);
				if(valid) roundtrip(&asn_DEF_TwoCls, &x);
			}
		}
	}

	/* OPTIONAL ids and open types: an absent id has no open type (10.17,
	 * 10.18) */
	{
		int pc1, pv1, pc2, pv2;
		for(pc1 = 0; pc1 < 2; pc1++)
		for(pv1 = 0; pv1 < 2; pv1++)
		for(pc2 = 0; pc2 < 2; pc2++)
		for(pv2 = 0; pv2 < 2; pv2++) {
			TwoOpt_t x;
			asn_int_t i1 = 2, i2 = 6;
			struct TwoOpt__v1 o1;
			struct TwoOpt__v2 o2;
			int valid = (pv1 ? pc1 : 1) && (pv2 ? pc2 : 1);
			memset(&x, 0, sizeof(x));
			memset(&o1, 0, sizeof(o1));
			memset(&o2, 0, sizeof(o2));
			FILL1(o1, TwoOpt__v1, 2, 0);
			FILL2(o2, TwoOpt__v2, 6, 0);
			x.c1 = pc1 ? &i1 : 0;
			x.v1 = pv1 ? &o1 : 0;
			x.c2 = pc2 ? &i2 : 0;
			x.v2 = pv2 ? &o2 : 0;
			assert((check(&asn_DEF_TwoOpt, &x) == 0) == valid);
			if(valid) roundtrip(&asn_DEF_TwoOpt, &x);
		}
	}

	/* [[ ]] group */
	LOOP2(
		TwoGrp_t x;
		struct TwoGrp__ext1 g;
		memset(&x, 0, sizeof(x));
		memset(&g, 0, sizeof(g));
		x.c1 = c1;
		FILL1(x.v1, TwoGrp__v1, c1, bad1);
		g.c2 = c2;
		FILL2(g.v2, TwoGrp__ext1__v2, c2, bad2);
		x.ext1 = &g;
		assert((check(&asn_DEF_TwoGrp, &x) == 0) == valid);
		if(valid) roundtrip(&asn_DEF_TwoGrp, &x);
		if(OK1(c1) && !bad1) {
			x.ext1 = 0;
			roundtrip(&asn_DEF_TwoGrp, &x);
		}
	)

	/* alternatives of CHOICEs */
	LOOP2(
		TwoAlt_t x;
		memset(&x, 0, sizeof(x));
		x.c1 = c1;
		x.c2 = c2;
		x.a.present = TwoAlt__a_PR_v;
		FILL1(x.a.choice.v, TwoAlt__a__v, c1, bad1);
		x.b.present = TwoAlt__b_PR_v;
		FILL2(x.b.choice.v, TwoAlt__b__v, c2, bad2);
		assert((check(&asn_DEF_TwoAlt, &x) == 0) == valid);
		if(valid) roundtrip(&asn_DEF_TwoAlt, &x);
		/* the other alternatives hold no open type */
		x.a.present = TwoAlt__a_PR_o;
		x.a.choice.o = 1;
		x.b.present = TwoAlt__b_PR_o;
		x.b.choice.o = 0;
		assert((check(&asn_DEF_TwoAlt, &x) == 0) == (OK1(c1) && OK2(c2)));
		if(OK1(c1) && OK2(c2)) roundtrip(&asn_DEF_TwoAlt, &x);
	)
	LOOP2(
		TwoAltIn_t x;
		memset(&x, 0, sizeof(x));
		x.c1 = c1;
		x.s.c2 = c2;
		/* bad1 selects the alternative w, bad2 gives it the wrong type */
		if(!bad1) {
			x.s.x.present = TwoAltIn__s__x_PR_v;
			FILL1(x.s.x.choice.v, TwoAltIn__s__x__v, c1, 0);
		} else {
			x.s.x.present = TwoAltIn__s__x_PR_w;
			FILL2(x.s.x.choice.w, TwoAltIn__s__x__w, c2, bad2);
		}
		{
			int ok = OK1(c1) && OK2(c2) && (!bad1 || !bad2);
			assert((check(&asn_DEF_TwoAltIn, &x) == 0) == ok);
			if(ok) roundtrip(&asn_DEF_TwoAltIn, &x);
		}
	)

	/* lists of open types: every element is selected by the id */
	LOOP2(
		TwoList_t x;
		struct TwoList__l1__Member e1[2];
		struct TwoList__l2__Member e2[2];
		int k;
		memset(&x, 0, sizeof(x));
		memset(e1, 0, sizeof(e1));
		memset(e2, 0, sizeof(e2));
		x.c1 = c1;
		x.c2 = c2;
		for(k = 0; k < 2; k++) {
			FILL1(e1[k], TwoList__l1__Member, c1, k ? bad1 : 0);
			FILL2(e2[k], TwoList__l2__Member, c2, k ? bad2 : 0);
			assert(ASN_SEQUENCE_ADD(&x.l1.list, &e1[k]) == 0);
			assert(ASN_SEQUENCE_ADD(&x.l2.list, &e2[k]) == 0);
		}
		assert((check(&asn_DEF_TwoList, &x) == 0) == valid);
		if(valid) roundtrip(&asn_DEF_TwoList, &x);
		free(x.l1.list.array);
		free(x.l2.list.array);
	)

	/* "@..id" */
	LOOP2(
		TwoUp_t x;
		memset(&x, 0, sizeof(x));
		x.c1 = c1;
		x.c2 = c2;
		FILL1(x.s.v1, TwoUp__s__v1, c1, bad1);
		FILL2(x.s.v2, TwoUp__s__v2, c2, bad2);
		assert((check(&asn_DEF_TwoUp, &x) == 0) == valid);
		if(valid) roundtrip(&asn_DEF_TwoUp, &x);
	)

	printf("check-288 done\n");
	return 0;
}
