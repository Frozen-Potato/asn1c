/*
 * The value field of an object class may be a NULL, a REAL, a UTCTime or a
 * GeneralizedTime (see 289-table-constraint-more-value-types-OK.asn1; X.681
 * 9.6, 9.7): its values are the ids of the objects of a set. As the id of an
 * open type it selects the type of the value in every syntax, and a simple
 * table constraint (CL.&id ({S}), X.682 10.3-10.6) restricts it to the ids
 * of the set: asn_check_constraints() refuses an id a closed set does not
 * have for a SEQUENCE component, a CHOICE alternative, the element of a
 * SEQUENCE OF and a type of its own, and accepts the unknown id of an
 * extensible set (X.681 12.8, 12.9). Ids are equal when their abstract
 * values are (X.682 10.19 a): plus zero and minus zero are two values (X.680
 * 21.3 NOTE) and a time is a VisibleString value, so ids that spell the
 * same time differently are different ids (X.680 46.3, 47.3). REAL is a
 * double here, which cannot tell a base 2 from a base 10 value (see the
 * -fwide-types variant).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SeqN.h>
#include <SeqNx.h>
#include <SeqR.h>
#include <SeqRx.h>
#include <SeqU.h>
#include <SeqUx.h>
#include <SeqG.h>
#include <SeqGx.h>
#include <SeqRev.h>
#include <SeqZ.h>
#include <TopZ.h>
#include <ChN.h>
#include <ChR.h>
#include <ChRx.h>
#include <ChU.h>
#include <ChG.h>
#include <SofR.h>
#include <SofU.h>
#include <SofG.h>
#include <TopN.h>
#include <TopR.h>
#include <TopRx.h>
#include <TopU.h>
#include <TopUx.h>
#include <TopG.h>
#include <TopGx.h>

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

/* the value is valid and encodes and decodes to an equal value everywhere */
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
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/*
 * An id to try: its text (a time) or number (a REAL), the object of the set
 * it equals (-1: none) and whether it is written in a form every syntax
 * carries unchanged (roundtrip).
 */
typedef struct {
	const char *text;
	double num;
	int idx;
	int rt;
} cand_t;

/* SR: 0, 1.5, -2.25, 0.1 (minus zero is no id of it) */
static const cand_t cand_R[] = {
	{ 0, 0.0, 0, 1 }, { 0, -0.0, -1, 1 }, { 0, 1.5, 1, 1 },
	{ 0, 3.0 / 2.0, 1, 1 }, { 0, -2.25, 2, 1 }, { 0, 0.1, 3, 1 },
	{ 0, 1.0 / 10.0, 3, 1 }, { 0, 2.5, -1, 1 }, { 0, 0.2, -1, 1 },
	{ 0, 1.0000001, -1, 1 }, { 0, -1.5, -1, 1 }
};
/* SU: the strings "200101000000Z" and "210101123000Z", byte for byte: the
 * same times written otherwise are other ids */
static const cand_t cand_U[] = {
	{ "200101000000Z", 0, 0, 1 }, { "2001010000Z", 0, -1, 1 },
	{ "200101010000+0100", 0, -1, 1 }, { "200101000000+0000", 0, -1, 1 },
	{ "210101123000Z", 0, 1, 1 }, { "210101123001Z", 0, -1, 1 },
	{ "200101000001Z", 0, -1, 1 }, { "190101000000Z", 0, -1, 1 },
	{ "210101123100Z", 0, -1, 1 }, { "2101011230Z", 0, -1, 1 }
};
/* SG: "20200101000000Z" and "20210101120000.5Z", byte for byte */
static const cand_t cand_G[] = {
	{ "20200101000000Z", 0, 0, 1 }, { "202001010000Z", 0, -1, 1 },
	{ "20200101000000.0Z", 0, -1, 1 }, { "20200101010000+0100", 0, -1, 1 },
	{ "20210101120000.5Z", 0, 1, 1 }, { "20210101120000.50Z", 0, -1, 1 },
	{ "20210101120000.6Z", 0, -1, 1 }, { "20200101000001Z", 0, -1, 1 },
	{ "20210101120000Z", 0, -1, 1 }
};

static void
setid_R(double *p, const cand_t *c) {
	*p = c->num;
}
static void
setid_U(UTCTime_t *p, const cand_t *c) {
	p->buf = (uint8_t *)(uintptr_t)c->text;
	p->size = strlen(c->text);
}
static void
setid_G(GeneralizedTime_t *p, const cand_t *c) {
	p->buf = (uint8_t *)(uintptr_t)c->text;
	p->size = strlen(c->text);
}

/* the types of the values of the objects: BOOLEAN, INTEGER (0..9) and for
 * SR also UTF8String and OCTET STRING (SIZE(1..4)) */
#define FILL2(v, PFX, i)                                                   \
	do {                                                                   \
		if((i) == 1) {                                                     \
			(v).present = PFX##_PR_INTEGER_0_9_;                           \
			(v).choice.INTEGER_0_9_ = 7;                                   \
		} else {                                                           \
			(v).present = PFX##_PR_BOOLEAN;                                \
			(v).choice.BOOLEAN = 1;                                        \
		}                                                                  \
	} while(0)
#define FILL1(v, PFX, i)                                                   \
	do {                                                                   \
		(void)(i);                                                         \
		(v).present = PFX##_PR_BOOLEAN;                                    \
		(v).choice.BOOLEAN = 1;                                            \
	} while(0)
#define FILL4(v, PFX, i)                                                   \
	do {                                                                   \
		switch(i) {                                                        \
		case 1:                                                            \
			(v).present = PFX##_PR_INTEGER_0_9_;                           \
			(v).choice.INTEGER_0_9_ = 7;                                   \
			break;                                                         \
		case 2:                                                            \
			(v).present = PFX##_PR_UTF8String;                             \
			(v).choice.UTF8String.buf = ab;                                \
			(v).choice.UTF8String.size = 2;                                \
			break;                                                         \
		case 3:                                                            \
			(v).present = PFX##_PR_OCTET_STRING_SIZE_1_4_;                 \
			(v).choice.OCTET_STRING_SIZE_1_4_.buf = ab;                    \
			(v).choice.OCTET_STRING_SIZE_1_4_.size = 2;                    \
			break;                                                         \
		default:                                                           \
			(v).present = PFX##_PR_BOOLEAN;                                \
			(v).choice.BOOLEAN = 1;                                        \
		}                                                                  \
	} while(0)

/* X: the id's class letter, SEQ: the SEQUENCE with the open type, FILL: its
 * filler. A closed set refuses the ids that are not in it; an extensible one
 * (the types ending in x) refuses nothing. */
#define CASES(X, FILL)                                                     \
	static void seq_##X(const cand_t *c, int ext) {                        \
		Seq##X##_t s;                                                      \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(&s.id, c);                                               \
		FILL(s.v, Seq##X##__v, c->idx < 0 ? 0 : c->idx);                   \
		assert((check(&asn_DEF_Seq##X, &s) == 0) == (c->idx >= 0));        \
		if(c->idx >= 0 && c->rt) roundtrip(&asn_DEF_Seq##X, &s);           \
		(void)ext;                                                         \
	}                                                                      \
	static void ch_##X(const cand_t *c, int ext) {                         \
		Ch##X##_t s;                                                       \
		memset(&s, 0, sizeof(s));                                          \
		s.present = Ch##X##_PR_id;                                         \
		setid_##X(&s.choice.id, c);                                        \
		assert((check(&asn_DEF_Ch##X, &s) == 0) == (c->idx >= 0));         \
		if(c->idx >= 0 && c->rt) roundtrip(&asn_DEF_Ch##X, &s);            \
		(void)ext;                                                         \
	}                                                                      \
	static void top_##X(const cand_t *c, int ext) {                        \
		Top##X##_t s;                                                      \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(&s, c);                                                  \
		assert((check(&asn_DEF_Top##X, &s) == 0) == (c->idx >= 0));        \
		if(c->idx >= 0 && c->rt) roundtrip(&asn_DEF_Top##X, &s);           \
		(void)ext;                                                         \
	}

#define SEQ_ONLY(X, FILL)                                                  \
	static void seqx_##X(const cand_t *c) {                                \
		Seq##X##x_t s;                                                     \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(&s.id, c);                                               \
		FILL(s.v, Seq##X##x__v, c->idx < 0 || c->idx > 1 ? 0 : c->idx);    \
		/* an id the extensible set does not know: no object to compare */ \
		assert(check(&asn_DEF_Seq##X##x, &s) == 0);                        \
		if(c->idx >= 0 && c->idx <= 1 && c->rt)                            \
			roundtrip(&asn_DEF_Seq##X##x, &s);                             \
	}

#define TOPX_ONLY(X)                                                       \
	static void topx_##X(const cand_t *c) {                                \
		Top##X##x_t s;                                                     \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(&s, c);                                                  \
		/* the extensible set refuses nothing (X.681 12.9) */              \
		assert(check(&asn_DEF_Top##X##x, &s) == 0);                        \
		if(c->rt) roundtrip(&asn_DEF_Top##X##x, &s);                       \
	}

CASES(R, FILL4)
CASES(U, FILL2)
CASES(G, FILL2)
SEQ_ONLY(R, FILL2)
SEQ_ONLY(U, FILL2)
SEQ_ONLY(G, FILL2)
TOPX_ONLY(R)
TOPX_ONLY(U)
TOPX_ONLY(G)

/* a list: the first element is an id of the set, the second the candidate */
#define SOF(X)                                                             \
	static void sof_##X(const cand_t *c, const cand_t *first) {            \
		Sof##X##_t s;                                                      \
		memset(&s, 0, sizeof(s));                                          \
		{                                                                  \
			void *e1 = calloc(1, sizeof(*s.list.array[0]));                \
			void *e2 = calloc(1, sizeof(*s.list.array[0]));                \
			assert(e1 && e2);                                              \
			setid_##X(e1, first);                                          \
			setid_##X(e2, c);                                              \
			assert(asn_sequence_add(&s.list, e1) == 0);                    \
			assert(asn_sequence_add(&s.list, e2) == 0);                    \
			assert((check(&asn_DEF_Sof##X, &s) == 0) == (c->idx >= 0));    \
			free(e1);                                                      \
			free(e2);                                                      \
			free(s.list.array);                                            \
		}                                                                  \
	}

SOF(R)
SOF(U)
SOF(G)

/* NULL: the set has the one object, the open type of its type is selected */
static void
null_ids(void) {
	SeqN_t s;
	SeqNx_t sx;
	ChN_t ch;
	TopN_t top = 0;

	memset(&s, 0, sizeof(s));
	s.v.present = SeqN__v_PR_BOOLEAN;
	s.v.choice.BOOLEAN = 1;
	roundtrip(&asn_DEF_SeqN, &s);

	memset(&sx, 0, sizeof(sx));
	sx.v.present = SeqNx__v_PR_BOOLEAN;
	sx.v.choice.BOOLEAN = 0;
	roundtrip(&asn_DEF_SeqNx, &sx);

	memset(&ch, 0, sizeof(ch));
	ch.present = ChN_PR_id;
	roundtrip(&asn_DEF_ChN, &ch);
	ch.present = ChN_PR_n;
	roundtrip(&asn_DEF_ChN, &ch);

	roundtrip(&asn_DEF_TopN, &top);
}

/* the bytes: the id is a plain REAL, the open type the plain type */
static void
bytes(void) {
	static const uint8_t want[] = {0x30, 0x0a, 0x80, 0x03, 0x80, 0xff,
	                               0x03, 0xa1, 0x03, 0x02, 0x01, 0x07};
	SeqR_t s;
	asn_encode_to_new_buffer_result_t r;

	memset(&s, 0, sizeof(s));
	s.id = 1.5;
	FILL4(s.v, SeqR__v, 1);
	r = asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_SeqR, &s);
	assert(r.buffer && (size_t)r.result.encoded == sizeof(want));
	assert(memcmp(r.buffer, want, sizeof(want)) == 0);
	free(r.buffer);
}

int
main(void) {
	size_t i, j;

#define RUN(X, SETX, NOTE)                                                 \
	for(i = 0; i < sizeof(cand_##X) / sizeof(cand_##X[0]); i++) {          \
		seq_##X(&cand_##X[i], 0);                                          \
		ch_##X(&cand_##X[i], 0);                                           \
		top_##X(&cand_##X[i], 0);                                          \
		sof_##X(&cand_##X[i], &cand_##X[NOTE]);                            \
		seqx_##X(&cand_##X[i]);                                            \
		topx_##X(&cand_##X[i]);                                            \
	}
	RUN(R, SRx, 0)
	RUN(U, SUx, 0)
	RUN(G, SGx, 0)
	null_ids();
	bytes();
	(void)j;

	/* the id after its open type */
	for(i = 0; i < sizeof(cand_R) / sizeof(cand_R[0]); i++) {
		SeqRev_t s;
		memset(&s, 0, sizeof(s));
		s.id = cand_R[i].num;
		FILL4(s.v, SeqRev__v, cand_R[i].idx < 0 ? 0 : cand_R[i].idx);
		assert((check(&asn_DEF_SeqRev, &s) == 0) == (cand_R[i].idx >= 0));
		if(cand_R[i].idx >= 0 && cand_R[i].rt)
			roundtrip(&asn_DEF_SeqRev, &s);
	}

	/* plus and minus zero are two ids: SZ has 0 (BOOLEAN) and -0.0 (INTEGER) */
	{
		static const double zero[2] = { 0.0, -0.0 };
		int z, w;
		for(z = 0; z < 2; z++) {
			for(w = 0; w < 2; w++) {
				SeqZ_t s;
				TopZ_t t = zero[z];
				memset(&s, 0, sizeof(s));
				s.id = zero[z];
				if(w) {
					s.v.present = SeqZ__v_PR_INTEGER_0_9_;
					s.v.choice.INTEGER_0_9_ = 5;
				} else {
					s.v.present = SeqZ__v_PR_BOOLEAN;
					s.v.choice.BOOLEAN = 1;
				}
				/* the type of the value must be the one of this zero */
				assert((check(&asn_DEF_SeqZ, &s) == 0) == (z == w));
				if(z == w) roundtrip(&asn_DEF_SeqZ, &s);
				assert(check(&asn_DEF_TopZ, &t) == 0);
			}
		}
		/* a minus zero is not an id of SR, which has plus zero */
		{
			TopR_t r = -0.0;
			assert(check(&asn_DEF_TopR, &r) != 0);
			r = 0.0;
			assert(check(&asn_DEF_TopR, &r) == 0);
		}
	}

	/* the wrong type of value for the id is refused */
	{
		SeqR_t s;
		memset(&s, 0, sizeof(s));
		s.id = 1.5;
		FILL4(s.v, SeqR__v, 2);
		assert(check(&asn_DEF_SeqR, &s) != 0);
		SeqU_t u;
		memset(&u, 0, sizeof(u));
		setid_U(&u.id, &cand_U[0]);
		FILL2(u.v, SeqU__v, 1);
		assert(check(&asn_DEF_SeqU, &u) != 0);
	}

	printf("check-289 done\n");
	return 0;
}
