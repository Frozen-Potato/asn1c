/*
 * The value field of a class may be of a SEQUENCE, SET, CHOICE, SEQUENCE OF
 * or SET OF type (see 321-table-composite-ids-OK.asn1; X.681 9.5, 9.6): it
 * is the id of the objects of a set, a simple table constraint (CL.&id ({S}),
 * X.682 10.6 b) restricts a SEQUENCE component, a CHOICE alternative, the
 * element of a SEQUENCE OF and a type of its own to the ids of the set (an
 * extensible set refuses nothing, X.681 12.9), and the id selects the type of
 * the open type in every syntax. Ids are equal when their abstract values are
 * (X.682 10.19 a): the components of a SET are in any order, a SET OF is an
 * unordered collection, a component that holds its DEFAULT is the same value
 * as an absent one, and the elements of a SEQUENCE OF are ordered.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <SeqP.h>
#include <SeqPx.h>
#include <ChP.h>
#include <SofP.h>
#include <TopP.h>
#include <TopPx.h>
#include <SeqT.h>
#include <SeqTx.h>
#include <ChT.h>
#include <SofT.h>
#include <TopT.h>
#include <TopTx.h>
#include <SeqC.h>
#include <SeqCx.h>
#include <ChC.h>
#include <SofC.h>
#include <TopC.h>
#include <TopCx.h>
#include <SeqL.h>
#include <SeqLx.h>
#include <ChL.h>
#include <SofL.h>
#include <TopL.h>
#include <TopLx.h>
#include <SeqM.h>
#include <SeqMx.h>
#include <ChM.h>
#include <SofM.h>
#include <TopM.h>
#include <TopMx.h>
#include <SeqE.h>
#include <SeqEx.h>
#include <ChE.h>
#include <SofE.h>
#include <TopE.h>
#include <TopEx.h>
#include <SeqD.h>
#include <SeqDx.h>
#include <ChD.h>
#include <SofD.h>
#include <TopD.h>
#include <TopDx.h>
#include <SeqN.h>
#include <SeqNx.h>
#include <ChN.h>
#include <SofN.h>
#include <TopN.h>
#include <TopNx.h>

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

static void *
from_xer(const asn_TYPE_descriptor_t *td, const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv =
		asn_decode(0, ATS_BASIC_XER, td, &st, xml, strlen(xml));
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: %s: cannot decode\n", td->name, xml);
		abort();
	}
	return st;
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
		if(rv.code != RC_OK || td->op->compare_struct(td, st, back) != 0) {
			fprintf(stderr, "%s: syntax %d: round trip failed\n",
				td->name, (int)syntaxes[i]);
			abort();
		}
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/* the values of the objects: BOOLEAN, INTEGER (0..9) and UTF8String */
#define FILL3(v, PFX, i)                                                   \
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
		default:                                                           \
			(v).present = PFX##_PR_BOOLEAN;                                \
			(v).choice.BOOLEAN = 1;                                        \
		}                                                                  \
	} while(0)

/* the objects of an extensible set: BOOLEAN and INTEGER (0..9) */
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

/*
 * K: the class letter, IDT: the C type of the id, IDD: its descriptor.
 * An id to try is an XER document of IDD and the object of the set it equals
 * (-1: none).
 */
#define CASES(K, IDT, IDD)                                                 \
	static void seq_##K(const void *id, int idx) {                         \
		Seq##K##_t s;                                                      \
		memset(&s, 0, sizeof(s));                                          \
		s.id = *(const IDT *)id;                                           \
		FILL3(s.v, Seq##K##__v, idx < 0 ? 0 : idx);                        \
		assert((check(&asn_DEF_Seq##K, &s) == 0) == (idx >= 0));           \
		if(idx >= 0) roundtrip(&asn_DEF_Seq##K, &s);                       \
		/* the wrong type of value for the id is refused */                \
		if(idx >= 0) {                                                     \
			FILL3(s.v, Seq##K##__v, (idx + 1) % 3);                        \
			assert(check(&asn_DEF_Seq##K, &s) != 0);                       \
		}                                                                  \
	}                                                                      \
	static void seqx_##K(const void *id, int idx) {                        \
		Seq##K##x_t s;                                                     \
		memset(&s, 0, sizeof(s));                                          \
		s.id = *(const IDT *)id;                                           \
		FILL2(s.v, Seq##K##x__v, idx < 0 || idx > 1 ? 0 : idx);            \
		/* an id the extensible set does not know: no object to compare */ \
		assert(check(&asn_DEF_Seq##K##x, &s) == 0);                        \
		if(idx >= 0 && idx <= 1) roundtrip(&asn_DEF_Seq##K##x, &s);        \
	}                                                                      \
	static void ch_##K(const void *id, int idx) {                          \
		Ch##K##_t s;                                                       \
		memset(&s, 0, sizeof(s));                                          \
		s.present = Ch##K##_PR_id;                                         \
		s.choice.id = *(const IDT *)id;                                    \
		assert((check(&asn_DEF_Ch##K, &s) == 0) == (idx >= 0));            \
		if(idx >= 0) roundtrip(&asn_DEF_Ch##K, &s);                        \
	}                                                                      \
	static void top_##K(const void *id, int idx) {                         \
		assert((check(&asn_DEF_Top##K, id) == 0) == (idx >= 0));           \
		if(idx >= 0) roundtrip(&asn_DEF_Top##K, id);                       \
		assert(check(&asn_DEF_Top##K##x, id) == 0);                        \
		if(idx >= 0 && idx <= 1) roundtrip(&asn_DEF_Top##K##x, id);        \
	}                                                                      \
	/* a list: the first element is an id of the set, the second is tried */ \
	static void sof_##K(void *first, void *id, int idx) {                  \
		Sof##K##_t s;                                                      \
		memset(&s, 0, sizeof(s));                                          \
		assert(asn_sequence_add(&s.list, first) == 0);                     \
		assert(asn_sequence_add(&s.list, id) == 0);                        \
		assert((check(&asn_DEF_Sof##K, &s) == 0) == (idx >= 0));           \
		free(s.list.array);                                                \
	}

CASES(P, Pair_t, asn_DEF_Pair)
CASES(T, Uset_t, asn_DEF_Uset)
CASES(C, Uch_t, asn_DEF_Uch)
CASES(L, Ulist_t, asn_DEF_Ulist)
CASES(M, Umset_t, asn_DEF_Umset)
CASES(E, Ext_t, asn_DEF_Ext)
CASES(D, Dflt_t, asn_DEF_Dflt)
CASES(N, Nest_t, asn_DEF_Nest)

typedef struct {
	const char *xml;
	int idx;
} cand_t;

#define RUN(K, IDD, CANDS)                                                 \
	do {                                                                   \
		size_t i;                                                          \
		void *first = from_xer(&IDD, (CANDS)[0].xml);                      \
		for(i = 0; i < sizeof(CANDS) / sizeof((CANDS)[0]); i++) {          \
			void *id = from_xer(&IDD, (CANDS)[i].xml);                     \
			int idx = (CANDS)[i].idx;                                      \
			seq_##K(id, idx);                                              \
			seqx_##K(id, idx);                                             \
			ch_##K(id, idx);                                               \
			top_##K(id, idx);                                              \
			sof_##K(first, id, idx);                                       \
			ASN_STRUCT_FREE(IDD, id);                                      \
		}                                                                  \
		ASN_STRUCT_FREE(IDD, first);                                       \
	} while(0)

/* SP: { a 1, b TRUE } | { a 2, b FALSE } | pair-three { a 3, b TRUE } */
static const cand_t cand_P[] = {
	{ "<Pair><a>1</a><b><true/></b></Pair>", 0 },
	{ "<Pair><a>2</a><b><false/></b></Pair>", 1 },
	{ "<Pair><a>3</a><b><true/></b></Pair>", 2 },
	{ "<Pair><a>1</a><b><false/></b></Pair>", -1 },
	{ "<Pair><a>2</a><b><true/></b></Pair>", -1 },
	{ "<Pair><a>4</a><b><true/></b></Pair>", -1 },
	{ "<Pair><a>0</a><b><false/></b></Pair>", -1 }
};
/* ST: { x 1, y TRUE } | { y FALSE, x 2 } | { x 3, y TRUE }: any order */
static const cand_t cand_T[] = {
	{ "<Uset><x>1</x><y><true/></y></Uset>", 0 },
	{ "<Uset><y><true/></y><x>1</x></Uset>", 0 },
	{ "<Uset><x>2</x><y><false/></y></Uset>", 1 },
	{ "<Uset><y><false/></y><x>2</x></Uset>", 1 },
	{ "<Uset><x>3</x><y><true/></y></Uset>", 2 },
	{ "<Uset><x>2</x><y><true/></y></Uset>", -1 },
	{ "<Uset><y><false/></y><x>1</x></Uset>", -1 }
};
/* SC: n : 1 | s : "ab" | n : 5 */
static const cand_t cand_C[] = {
	{ "<Uch><n>1</n></Uch>", 0 },
	{ "<Uch><s>ab</s></Uch>", 1 },
	{ "<Uch><n>5</n></Uch>", 2 },
	{ "<Uch><n>2</n></Uch>", -1 },
	{ "<Uch><s>abc</s></Uch>", -1 },
	{ "<Uch><s></s></Uch>", -1 },
	{ "<Uch><s>a</s></Uch>", -1 }
};
/* SL: { 1, 2 } | { 2, 1 } | { }: the order is significant */
static const cand_t cand_L[] = {
	{ "<Ulist><INTEGER>1</INTEGER><INTEGER>2</INTEGER></Ulist>", 0 },
	{ "<Ulist><INTEGER>2</INTEGER><INTEGER>1</INTEGER></Ulist>", 1 },
	{ "<Ulist/>", 2 },
	{ "<Ulist><INTEGER>1</INTEGER></Ulist>", -1 },
	{ "<Ulist><INTEGER>1</INTEGER><INTEGER>1</INTEGER></Ulist>", -1 },
	{ "<Ulist><INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>3</INTEGER></Ulist>", -1 }
};
/* SM: { 1, 2 } | { 3 } | { }: a SET OF is unordered */
static const cand_t cand_M[] = {
	{ "<Umset><INTEGER>1</INTEGER><INTEGER>2</INTEGER></Umset>", 0 },
	{ "<Umset><INTEGER>2</INTEGER><INTEGER>1</INTEGER></Umset>", 0 },
	{ "<Umset><INTEGER>3</INTEGER></Umset>", 1 },
	{ "<Umset/>", 2 },
	{ "<Umset><INTEGER>1</INTEGER></Umset>", -1 },
	{ "<Umset><INTEGER>1</INTEGER><INTEGER>2</INTEGER><INTEGER>2</INTEGER></Umset>", -1 },
	{ "<Umset><INTEGER>1</INTEGER><INTEGER>3</INTEGER></Umset>", -1 }
};
/* SE: { a 1 } | { a 2 } | { a 3 } of a type with an extension marker */
static const cand_t cand_E[] = {
	{ "<Ext><a>1</a></Ext>", 0 },
	{ "<Ext><a>2</a></Ext>", 1 },
	{ "<Ext><a>3</a></Ext>", 2 },
	{ "<Ext><a>4</a></Ext>", -1 },
	{ "<Ext><a>1</a><e><true/></e></Ext>", -1 }
};
/* SD: { a 1 } | { a 2, b FALSE } | { a 3, c 4 }: b DEFAULT TRUE */
static const cand_t cand_D[] = {
	{ "<Dflt><a>1</a></Dflt>", 0 },
	{ "<Dflt><a>1</a><b><true/></b></Dflt>", 0 },
	{ "<Dflt><a>2</a><b><false/></b></Dflt>", 1 },
	{ "<Dflt><a>3</a><c>4</c></Dflt>", 2 },
	{ "<Dflt><a>3</a><b><true/></b><c>4</c></Dflt>", 2 },
	{ "<Dflt><a>1</a><b><false/></b></Dflt>", -1 },
	{ "<Dflt><a>2</a></Dflt>", -1 },
	{ "<Dflt><a>3</a></Dflt>", -1 },
	{ "<Dflt><a>3</a><c>5</c></Dflt>", -1 }
};
#define NEST(pa, pb, chtxt, items) \
	"<Nest><p><a>" pa "</a><b><" pb "/></b></p><ch>" chtxt "</ch><l>" items \
	"</l></Nest>"
#define I1(n) "<INTEGER>" n "</INTEGER>"
/* SN: nested values */
static const cand_t cand_N[] = {
	{ NEST("1", "true", "<n>1</n>", I1("1")), 0 },
	{ NEST("2", "false", "<s>x</s>", ""), 1 },
	{ NEST("3", "true", "<n>2</n>", I1("2") I1("3")), 2 },
	{ NEST("1", "false", "<n>1</n>", I1("1")), -1 },
	{ NEST("1", "true", "<n>2</n>", I1("1")), -1 },
	{ NEST("1", "true", "<n>1</n>", I1("2")), -1 },
	{ NEST("3", "true", "<n>2</n>", I1("3") I1("2")), -1 }
};

/* the bytes: the id is a SEQUENCE, the open type the plain type */
static void
bytes(void) {
	static const uint8_t want[] = {0x30, 0x0d, 0xa0, 0x06, 0x80, 0x01, 0x01,
	                               0x81, 0x01, 0xff, 0xa1, 0x03, 0x01, 0x01,
	                               0xff};
	SeqP_t *s = (SeqP_t *)from_xer(&asn_DEF_SeqP,
		"<SeqP><id><a>1</a><b><true/></b></id>"
		"<v><BOOLEAN><true/></BOOLEAN></v></SeqP>");
	asn_encode_to_new_buffer_result_t r;
	assert(s->v.present == SeqP__v_PR_BOOLEAN);
	r = asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_SeqP, s);
	assert(r.buffer && (size_t)r.result.encoded == sizeof(want));
	assert(memcmp(r.buffer, want, sizeof(want)) == 0);
	free(r.buffer);
	ASN_STRUCT_FREE(asn_DEF_SeqP, s);
}

/* the id selects the type of the open type, whatever order it was sent in */
static void
selects(void) {
	SeqT_t *s = (SeqT_t *)from_xer(&asn_DEF_SeqT,
		"<SeqT><id><y><false/></y><x>2</x></id>"
		"<v><INTEGER>7</INTEGER></v></SeqT>");
	SeqM_t *m = (SeqM_t *)from_xer(&asn_DEF_SeqM,
		"<SeqM><id><INTEGER>2</INTEGER><INTEGER>1</INTEGER></id>"
		"<v><BOOLEAN><true/></BOOLEAN></v></SeqM>");
	SeqD_t *d = (SeqD_t *)from_xer(&asn_DEF_SeqD,
		"<SeqD><id><a>1</a><b><true/></b></id>"
		"<v><BOOLEAN><true/></BOOLEAN></v></SeqD>");
	assert(s->v.present == SeqT__v_PR_INTEGER_0_9_);
	assert(m->v.present == SeqM__v_PR_BOOLEAN);
	assert(d->v.present == SeqD__v_PR_BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_SeqT, s);
	ASN_STRUCT_FREE(asn_DEF_SeqM, m);
	ASN_STRUCT_FREE(asn_DEF_SeqD, d);
}

/* random fill draws the id from the objects of the set */
#define FILLCHECK(K)                                                       \
	do {                                                                   \
		int n, filled = 0;                                                 \
		for(n = 0; n < 300; n++) {                                         \
			void *p = 0;                                                   \
			if(asn_random_fill(&asn_DEF_Seq##K, &p, 64) == 0 && p) {        \
				assert(check(&asn_DEF_Seq##K, p) == 0);                    \
				roundtrip(&asn_DEF_Seq##K, p);                             \
				filled++;                                                  \
			}                                                              \
			ASN_STRUCT_FREE(asn_DEF_Seq##K, p);                            \
		}                                                                  \
		fprintf(stderr, "fill %s: %d\n", #K, filled);                               \
		assert(filled > 250);                                              \
	} while(0)

int
main(void) {
	RUN(P, asn_DEF_Pair, cand_P);
	RUN(T, asn_DEF_Uset, cand_T);
	RUN(C, asn_DEF_Uch, cand_C);
	RUN(L, asn_DEF_Ulist, cand_L);
	RUN(M, asn_DEF_Umset, cand_M);
	RUN(E, asn_DEF_Ext, cand_E);
	RUN(D, asn_DEF_Dflt, cand_D);
	RUN(N, asn_DEF_Nest, cand_N);
	bytes();
	selects();
	FILLCHECK(P);
	FILLCHECK(T);
	FILLCHECK(C);
	FILLCHECK(L);
	FILLCHECK(M);
	FILLCHECK(E);
	FILLCHECK(D);
	FILLCHECK(N);
	printf("check-321 done\n");
	return 0;
}
