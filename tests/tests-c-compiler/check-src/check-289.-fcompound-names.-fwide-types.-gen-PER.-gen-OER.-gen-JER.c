/*
 * The REAL value field of an object class with -fwide-types, where the C
 * structure holds a REAL as REAL_t (the content octets of X.690 8.5) and the
 * table values are written as such (see
 * 289-table-constraint-more-value-types-OK.asn1; X.681 9.6, 9.7, X.680 21):
 * the id of an open type selects the type of the value, and a simple table
 * constraint (CL.&id ({S}), X.682 10.3-10.6) restricts it to the ids of the
 * set for a SEQUENCE component, a CHOICE alternative, the element of a
 * SEQUENCE OF and a type of its own. Ids are equal when their numbers are,
 * their abstract values are (X.682 10.19 a): plus and minus zero are two
 * values and so are the base 2 and the base 10 value of a number (X.680 21.3
 * NOTE); a realnumber written in an object is a base 10 value (21.8), so a
 * binary (base 2) encoding of the same number is another id, while the
 * spelling of a decimal one does not matter. Same checks as check-289 for
 * REAL as a double, which cannot tell the bases.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SeqR.h>
#include <SeqRx.h>
#include <SeqRev.h>
#include <SeqZ.h>
#include <TopZ.h>
#include <ChR.h>
#include <ChRx.h>
#include <SofR.h>
#include <TopR.h>
#include <TopRx.h>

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

/*
 * XER and JER write a REAL as a number, so a decoder cannot tell that the
 * value was a base 10 one and reads it as base 2: an id decoded from text is
 * another value than the base 10 id of the object (X.680 21.3 NOTE). A
 * SEQUENCE whose open type is selected by such an id is therefore only
 * round-tripped in the binary syntaxes (text_ok = 0).
 */
static int text_ok = 1;
/*
 * The id last set is a base 2 value: XER text has only the base 10 value of
 * a realnumber (X.680 21.8), so XER does not carry it (REAL_compare() tells
 * the two bases apart, X.680 21.3 NOTE).
 */
static int base2_id;

/* the value is valid and encodes and decodes to an equal value everywhere */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;
	assert(check(td, st) == 0);
	for(i = 0; i < NSYN; i++) {
		void *back = 0;
		if(!text_ok && (syntaxes[i] == ATS_BASIC_XER
		                || syntaxes[i] == ATS_CANONICAL_XER
		                || syntaxes[i] == ATS_JER))
			continue;
		if(base2_id && (syntaxes[i] == ATS_BASIC_XER
		                || syntaxes[i] == ATS_CANONICAL_XER))
			continue;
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
	char form;	/* z: plus zero, m: minus zero, d: decimal text, b: base 2 */
	const char *text;	/* the decimal form: the octets after the NR3 octet */
	double num;	/* the base 2 form */
	int idx;
	int rt;
} cand_t;

/* SR: 0, 1.5, -2.25, 0.1, all base 10 values */
static const cand_t cand_R[] = {
	{ 'z', 0, 0.0, 0, 1 }, { 'm', 0, -0.0, -1, 1 },
	{ 'd', "1.5E+0", 1.5, 1, 1 }, { 'd', "15.0E-1", 1.5, 1, 1 },
	{ 'b', 0, 1.5, -1, 1 }, { 'b', 0, 0.1, -1, 1 },
	{ 'd', "-2.25E+0", -2.25, 2, 1 }, { 'd', "1.0E-1", 0.1, 3, 1 },
	{ 'd', "2.5E+0", 2.5, -1, 1 }, { 'd', "2.0E-1", 0.2, -1, 1 },
	{ 'd', "-1.5E+0", -1.5, -1, 1 }, { 'b', 0, -2.25, -1, 1 }
};

static void
setid_R(REAL_t *p, const cand_t *c) {
	base2_id = c->form == 'b';
	memset(p, 0, sizeof(*p));
	switch(c->form) {
	case 'z':
		/* no content octets (X.690 8.5.2), as a decoder leaves it */
		p->buf = malloc(1);
		assert(p->buf);
		p->buf[0] = 0;
		p->size = 0;
		break;
	case 'm':
		p->buf = malloc(2);
		assert(p->buf);
		p->buf[0] = 0x43;
		p->buf[1] = 0;
		p->size = 1;
		break;
	case 'd':
		p->size = strlen(c->text) + 1;
		p->buf = malloc(p->size + 1);
		assert(p->buf);
		p->buf[0] = 0x03;	/* NR3, X.690 8.5.8 */
		memcpy(p->buf + 1, c->text, p->size - 1);
		p->buf[p->size] = 0;	/* the 0 the REAL code relies on */
		break;
	default:
		assert(asn_double2REAL(p, c->num) == 0);
	}
}
static void
freeid_R(REAL_t *p) {
	free(p->buf);
	p->buf = 0;
	p->size = 0;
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
	static void seq_##X(const cand_t *c) {                                 \
		Seq##X##_t s;                                                      \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(&s.id, c);                                               \
		FILL(s.v, Seq##X##__v, c->idx < 0 ? 0 : c->idx);                   \
		assert((check(&asn_DEF_Seq##X, &s) == 0) == (c->idx >= 0));        \
		text_ok = 0;                                                       \
		if(c->idx >= 0 && c->rt) roundtrip(&asn_DEF_Seq##X, &s);           \
		text_ok = 1;                                                       \
		freeid_##X(&s.id);                                                 \
	}                                                                      \
	static void seqx_##X(const cand_t *c) {                                \
		Seq##X##x_t s;                                                     \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(&s.id, c);                                               \
		FILL2(s.v, Seq##X##x__v, c->idx < 0 || c->idx > 1 ? 0 : c->idx);   \
		/* an id the extensible set does not know: no object to compare */ \
		assert(check(&asn_DEF_Seq##X##x, &s) == 0);                        \
		text_ok = 0;                                                       \
		if(c->idx >= 0 && c->idx <= 1 && c->rt)                            \
			roundtrip(&asn_DEF_Seq##X##x, &s);                             \
		text_ok = 1;                                                       \
		freeid_##X(&s.id);                                                 \
	}                                                                      \
	static void ch_##X(const cand_t *c) {                                  \
		Ch##X##_t s;                                                       \
		memset(&s, 0, sizeof(s));                                          \
		s.present = Ch##X##_PR_id;                                         \
		setid_##X(&s.choice.id, c);                                        \
		assert((check(&asn_DEF_Ch##X, &s) == 0) == (c->idx >= 0));         \
		if(c->idx >= 0 && c->rt) roundtrip(&asn_DEF_Ch##X, &s);            \
		freeid_##X(&s.choice.id);                                          \
	}                                                                      \
	static void top_##X(const cand_t *c) {                                 \
		Top##X##_t s;                                                      \
		Top##X##x_t sx;                                                    \
		setid_##X(&s, c);                                                  \
		assert((check(&asn_DEF_Top##X, &s) == 0) == (c->idx >= 0));        \
		if(c->idx >= 0 && c->rt) roundtrip(&asn_DEF_Top##X, &s);           \
		freeid_##X(&s);                                                    \
		/* the extensible set refuses nothing (X.681 12.9) */              \
		setid_##X(&sx, c);                                                 \
		assert(check(&asn_DEF_Top##X##x, &sx) == 0);                       \
		if(c->rt) roundtrip(&asn_DEF_Top##X##x, &sx);                      \
		freeid_##X(&sx);                                                   \
	}                                                                      \
	static void sof_##X(const cand_t *c, const cand_t *first) {            \
		Sof##X##_t s;                                                      \
		void *e1 = calloc(1, sizeof(*s.list.array[0]));                    \
		void *e2 = calloc(1, sizeof(*s.list.array[0]));                    \
		assert(e1 && e2);                                                  \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(e1, first);                                              \
		setid_##X(e2, c);                                                  \
		assert(asn_sequence_add(&s.list, e1) == 0);                        \
		assert(asn_sequence_add(&s.list, e2) == 0);                        \
		assert((check(&asn_DEF_Sof##X, &s) == 0) == (c->idx >= 0));        \
		freeid_##X(e1);                                                    \
		freeid_##X(e2);                                                    \
		free(e1);                                                          \
		free(e2);                                                          \
		free(s.list.array);                                                \
	}

CASES(R, FILL4)

/* the bytes: the id is a plain REAL, the open type the plain type */
static void
bytes(void) {
	/* the id 1.5 as a base 10 value: 03 "15.E-1" (X.690 11.3.2) */
	static const uint8_t want[] = {0x30, 0x0e, 0x80, 0x07, 0x03, 0x31, 0x35,
	                               0x2e, 0x45, 0x2d, 0x31, 0xa1, 0x03, 0x02,
	                               0x01, 0x07};
	SeqR_t s;
	asn_encode_to_new_buffer_result_t r;

	memset(&s, 0, sizeof(s));
	setid_R(&s.id, &cand_R[2]);
	FILL4(s.v, SeqR__v, 1);
	r = asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_SeqR, &s);
	assert(r.buffer && (size_t)r.result.encoded == sizeof(want));
	assert(memcmp(r.buffer, want, sizeof(want)) == 0);
	free(r.buffer);
	freeid_R(&s.id);
}

int
main(void) {
	size_t i;

	for(i = 0; i < sizeof(cand_R) / sizeof(cand_R[0]); i++) {
		SeqRev_t s;
		seq_R(&cand_R[i]);
		seqx_R(&cand_R[i]);
		ch_R(&cand_R[i]);
		top_R(&cand_R[i]);
		sof_R(&cand_R[i], &cand_R[0]);

		/* the id after its open type */
		memset(&s, 0, sizeof(s));
		setid_R(&s.id, &cand_R[i]);
		FILL4(s.v, SeqRev__v, cand_R[i].idx < 0 ? 0 : cand_R[i].idx);
		assert((check(&asn_DEF_SeqRev, &s) == 0) == (cand_R[i].idx >= 0));
		text_ok = 0;
		if(cand_R[i].idx >= 0 && cand_R[i].rt)
			roundtrip(&asn_DEF_SeqRev, &s);
		text_ok = 1;
		freeid_R(&s.id);
	}
	bytes();

	/* plus and minus zero are two ids: SZ has 0 (BOOLEAN) and -0.0 (INTEGER) */
	{
		static const cand_t zero[2] = { { 'z', 0, 0.0, 0, 1 },
		                                { 'm', 0, -0.0, 1, 1 } };
		int z, w;
		for(z = 0; z < 2; z++) {
			for(w = 0; w < 2; w++) {
				SeqZ_t s;
				TopZ_t t;
				memset(&s, 0, sizeof(s));
				setid_R(&s.id, &zero[z]);
				setid_R(&t, &zero[z]);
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
				freeid_R(&s.id);
				freeid_R(&t);
			}
		}
	}

	/* the wrong type of value for the id is refused */
	{
		SeqR_t s;
		memset(&s, 0, sizeof(s));
		setid_R(&s.id, &cand_R[2]);
		FILL4(s.v, SeqR__v, 2);
		assert(check(&asn_DEF_SeqR, &s) != 0);
		freeid_R(&s.id);
	}

	printf("check-289 done\n");
	return 0;
}
