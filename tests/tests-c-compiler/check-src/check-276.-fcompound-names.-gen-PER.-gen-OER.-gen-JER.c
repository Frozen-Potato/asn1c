/*
 * The value field of an object class may have another type than INTEGER
 * (OCTET STRING, BOOLEAN, a character string): its values are the ids of the
 * objects of a set (see 276-table-constraint-value-types-OK.asn1). As the id
 * of an open type it selects the type of the value in every syntax, and a
 * simple table constraint (CL.&id ({S}), X.682 10.3-10.6) restricts it to the
 * ids of the set: asn_check_constraints() refuses an id a closed set does not
 * have for a SEQUENCE component, a CHOICE alternative, the element of a
 * SEQUENCE OF and a type of its own, and accepts the unknown id of an
 * extensible set (X.681 12.8, 12.9).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SeqO.h>
#include <SeqOx.h>
#include <SeqB.h>
#include <SeqS.h>
#include <SeqM.h>
#include <ChO.h>
#include <ChOx.h>
#include <ChB.h>
#include <ChS.h>
#include <ChM.h>
#include <SofO.h>
#include <SofB.h>
#include <SofS.h>
#include <SofM.h>
#include <TopO.h>
#include <TopOx.h>
#include <TopB.h>
#include <TopS.h>
#include <TopSx.h>
#include <TopM.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_CANONICAL_OER, ATS_JER
};
#define NSYN (sizeof(syntaxes) / sizeof(syntaxes[0]))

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
 * The ids: 1 is the first object of the set (its value is a BOOLEAN), 2 the
 * second (an INTEGER (0..9)) and 3 is in no set.
 */
static void
setid_O(OCTET_STRING_t *p, int which) {
	static const char *const b[] = { "\xab", "\x01\x02", "\xcd" };
	assert(OCTET_STRING_fromBuf(p, b[which - 1], which == 2 ? 2 : 1) == 0);
}
static void
setid_B(BOOLEAN_t *p, int which) {
	*p = which == 1;
}
static void
setid_S(IA5String_t *p, int which) {
	static const char *const b[] = { "abc", "x\"y", "zzz" };
	assert(OCTET_STRING_fromBuf(p, b[which - 1], 3) == 0);
}
static void
setid_M(BMPString_t *p, int which) {
	static const char *const b[] = { "\0a\0b", "\0x\0y", "\0z\0z" };
	assert(OCTET_STRING_fromBuf(p, b[which - 1], 4) == 0);
}

#define SEQ_CASES(X)                                                       \
	static void seq_##X(int which, int ok) {                               \
		Seq##X##_t s;                                                      \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(&s.id, which);                                           \
		if(which == 2) {                                                   \
			s.v.present = Seq##X##__v_PR_INTEGER_0_9_;                     \
			s.v.choice.INTEGER_0_9_ = 5;                                   \
		} else {                                                           \
			s.v.present = Seq##X##__v_PR_BOOLEAN;                          \
			s.v.choice.BOOLEAN = 1;                                        \
		}                                                                  \
		if(ok) roundtrip(&asn_DEF_Seq##X, &s);                             \
		else assert(check(&asn_DEF_Seq##X, &s) != 0);                      \
		ASN_STRUCT_RESET(asn_DEF_Seq##X, &s);                              \
	}                                                                      \
	static void ch_##X(int which, int ok) {                                \
		Ch##X##_t s;                                                       \
		memset(&s, 0, sizeof(s));                                          \
		s.present = Ch##X##_PR_id;                                         \
		setid_##X(&s.choice.id, which);                                    \
		if(ok) roundtrip(&asn_DEF_Ch##X, &s);                              \
		else assert(check(&asn_DEF_Ch##X, &s) != 0);                       \
		ASN_STRUCT_RESET(asn_DEF_Ch##X, &s);                               \
	}                                                                      \
	static void sof_##X(int which, int ok) {                               \
		Sof##X##_t s;                                                      \
		void *e1 = calloc(1, sizeof(*(&s)->list.array[0]));                \
		void *e2 = calloc(1, sizeof(*(&s)->list.array[0]));                \
		assert(e1 && e2);                                                  \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(e1, 1);                                                  \
		setid_##X(e2, which);                                              \
		asn_sequence_add(&s.list, e1);                                     \
		asn_sequence_add(&s.list, e2);                                     \
		if(ok) roundtrip(&asn_DEF_Sof##X, &s);                             \
		else assert(check(&asn_DEF_Sof##X, &s) != 0);                      \
		ASN_STRUCT_RESET(asn_DEF_Sof##X, &s);                              \
	}                                                                      \
	static void top_##X(int which, int ok) {                               \
		Top##X##_t s;                                                      \
		memset(&s, 0, sizeof(s));                                          \
		setid_##X(&s, which);                                              \
		if(ok) roundtrip(&asn_DEF_Top##X, &s);                             \
		else assert(check(&asn_DEF_Top##X, &s) != 0);                      \
		ASN_STRUCT_RESET(asn_DEF_Top##X, &s);                              \
	}                                                                      \
	static void all_##X(void) {                                            \
		seq_##X(1, 1); seq_##X(2, 1); seq_##X(3, 0);                       \
		ch_##X(1, 1); ch_##X(2, 1); ch_##X(3, 0);                          \
		sof_##X(2, 1); sof_##X(3, 0);                                      \
		top_##X(1, 1); top_##X(2, 1); top_##X(3, 0);                       \
	}

SEQ_CASES(O)
SEQ_CASES(S)
SEQ_CASES(M)

/* BOOLEAN has no third value: only the ids of the set */
static void
all_B(void) {
	SeqB_t s;
	ChB_t c;
	SofB_t l;
	TopB_t t;
	int i;
	for(i = 1; i <= 2; i++) {
		BOOLEAN_t *e1 = (BOOLEAN_t *)calloc(1, sizeof(*e1));
		BOOLEAN_t *e2 = (BOOLEAN_t *)calloc(1, sizeof(*e2));
		memset(&s, 0, sizeof(s));
		setid_B(&s.id, i);
		if(i == 2) {
			s.v.present = SeqB__v_PR_INTEGER_0_9_;
			s.v.choice.INTEGER_0_9_ = 5;
		} else {
			s.v.present = SeqB__v_PR_BOOLEAN;
			s.v.choice.BOOLEAN = 1;
		}
		roundtrip(&asn_DEF_SeqB, &s);
		memset(&c, 0, sizeof(c));
		c.present = ChB_PR_id;
		setid_B(&c.choice.id, i);
		roundtrip(&asn_DEF_ChB, &c);
		memset(&l, 0, sizeof(l));
		setid_B(e1, 1);
		setid_B(e2, i);
		asn_sequence_add(&l.list, e1);
		asn_sequence_add(&l.list, e2);
		roundtrip(&asn_DEF_SofB, &l);
		ASN_STRUCT_RESET(asn_DEF_SofB, &l);
		setid_B(&t, i);
		roundtrip(&asn_DEF_TopB, &t);
	}
}

int
main(void) {
	all_O();
	all_B();
	all_S();
	all_M();

	/* an extensible set refuses nothing: the id it does not know is kept */
	{
		ChOx_t c;
		TopOx_t t;
		TopSx_t ts;

		memset(&c, 0, sizeof(c));
		c.present = ChOx_PR_id;
		setid_O(&c.choice.id, 3);
		roundtrip(&asn_DEF_ChOx, &c);
		ASN_STRUCT_RESET(asn_DEF_ChOx, &c);

		memset(&t, 0, sizeof(t));
		setid_O(&t, 3);
		roundtrip(&asn_DEF_TopOx, &t);
		ASN_STRUCT_RESET(asn_DEF_TopOx, &t);
		setid_O(&t, 1);
		roundtrip(&asn_DEF_TopOx, &t);
		ASN_STRUCT_RESET(asn_DEF_TopOx, &t);

		memset(&ts, 0, sizeof(ts));
		setid_S(&ts, 3);
		roundtrip(&asn_DEF_TopSx, &ts);
		ASN_STRUCT_RESET(asn_DEF_TopSx, &ts);
	}

	/* a known id of an extensible set selects its type */
	{
		SeqOx_t s;
		memset(&s, 0, sizeof(s));
		setid_O(&s.id, 2);
		s.v.present = SeqOx__v_PR_INTEGER_0_9_;
		s.v.choice.INTEGER_0_9_ = 7;
		roundtrip(&asn_DEF_SeqOx, &s);
		ASN_STRUCT_RESET(asn_DEF_SeqOx, &s);
	}

	printf("check-276: PASS\n");
	return 0;
}
