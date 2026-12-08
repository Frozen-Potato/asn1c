/*
 * The id of an open type that is an alternative of a CHOICE
 * (code CL.&id ({S}), see 270-choice-alt-table-OK.asn1) is restricted to the
 * &id values of the objects of {S} (X.682 10.3-10.6), as a component of a
 * SEQUENCE is. A closed set refuses an id it does not have in
 * asn_check_constraints(); what the encoders do with the value is the same
 * as with the id as a component of a SEQUENCE. An
 * extensible set (X.681 12.8, 12.9) has more objects than the ones listed
 * and refuses nothing. Ids of the set round trip in every syntax. The id of
 * a CHOICE alone, a nested CHOICE and the element of a SEQUENCE OF too.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SqClosed.h>
#include <SqOpen.h>
#include <ChClosed.h>
#include <ChOpen.h>
#include <Alone.h>
#include <AloneOpen.h>
#include <Nested.h>
#include <List.h>
#include <Two.h>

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

/* bit i is set when the encoder of syntaxes[i] encoded the value */
static unsigned
encoders(const asn_TYPE_descriptor_t *td, const void *st) {
	unsigned mask = 0;
	size_t i;
	for(i = 0; i < NSYN; i++) {
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syntaxes[i], td, st);
		if(r.buffer) mask |= 1u << i;
		free(r.buffer);
	}
	return mask;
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
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

#define SET_OPENV(v, PFX, kind)                                            \
	do {                                                                   \
		if((kind) == 1) {                                                  \
			(v).present = PFX##_PR_BOOLEAN;                                \
			(v).choice.BOOLEAN = 1;                                        \
		} else {                                                           \
			(v).present = PFX##_PR_INTEGER_0_255_;                         \
			(v).choice.INTEGER_0_255_ = 77;                                \
		}                                                                  \
	} while(0)

static void
mk_sq(SqClosed_t *s, asn_int_t id) {
	memset(s, 0, sizeof(*s));
	s->code = id;
	SET_OPENV(s->v, SqClosed__v, id == 1 ? 1 : 2);
}
static void
mk_sqo(SqOpen_t *s, asn_int_t id) {
	memset(s, 0, sizeof(*s));
	s->code = id;
	SET_OPENV(s->v, SqOpen__v, id == 1 ? 1 : 2);
}
static void
mk_ch(ChClosed_t *s, asn_int_t id) {
	memset(s, 0, sizeof(*s));
	s->n.present = ChClosed__n_PR_code;
	s->n.choice.code = id;
	SET_OPENV(s->v, ChClosed__v, id == 1 ? 1 : 2);
}
static void
mk_cho(ChOpen_t *s, asn_int_t id) {
	memset(s, 0, sizeof(*s));
	s->n.present = ChOpen__n_PR_code;
	s->n.choice.code = id;
	SET_OPENV(s->v, ChOpen__v, id == 1 ? 1 : 2);
}

int
main(void) {
	asn_int_t id;
	unsigned bad;

	/* ids of the set: every syntax round trips */
	for(id = 1; id <= 2; id++) {
		SqClosed_t sq;
		SqOpen_t sqo;
		ChClosed_t ch;
		ChOpen_t cho;
		Alone_t al;
		AloneOpen_t alo;
		Nested_t ne;
		Two_t two;
		List_t *li;
		List__Member *me;

		mk_sq(&sq, id);
		roundtrip(&asn_DEF_SqClosed, &sq);
		mk_sqo(&sqo, id);
		roundtrip(&asn_DEF_SqOpen, &sqo);
		mk_ch(&ch, id);
		roundtrip(&asn_DEF_ChClosed, &ch);
		mk_cho(&cho, id);
		roundtrip(&asn_DEF_ChOpen, &cho);
		memset(&al, 0, sizeof(al));
		al.present = Alone_PR_code;
		al.choice.code = id;
		roundtrip(&asn_DEF_Alone, &al);
		memset(&alo, 0, sizeof(alo));
		alo.present = AloneOpen_PR_code;
		alo.choice.code = id;
		roundtrip(&asn_DEF_AloneOpen, &alo);
		memset(&ne, 0, sizeof(ne));
		ne.present = Nested_PR_a;
		ne.choice.a.present = Nested__a_PR_code;
		ne.choice.a.choice.code = id;
		roundtrip(&asn_DEF_Nested, &ne);
		memset(&two, 0, sizeof(two));
		two.present = Two_PR_x;
		two.choice.x = id;
		roundtrip(&asn_DEF_Two, &two);
		li = (List_t *)calloc(1, sizeof(*li));
		me = (List__Member *)calloc(1, sizeof(*me));
		me->present = List__Member_PR_code;
		me->choice.code = id;
		asn_sequence_add(&li->list, me);
		roundtrip(&asn_DEF_List, li);
		ASN_STRUCT_FREE(asn_DEF_List, li);
	}

	/* the other alternative holds no id */
	{
		Alone_t al;
		memset(&al, 0, sizeof(al));
		al.present = Alone_PR_o;
		al.choice.o = 1;
		roundtrip(&asn_DEF_Alone, &al);
	}

	/* the control, a SEQUENCE component: 9 is not in the closed set */
	{
		SqClosed_t sq;
		ChClosed_t ch;
		unsigned sqmask, chmask;

		mk_sq(&sq, 9);
		assert(check(&asn_DEF_SqClosed, &sq) != 0);
		sqmask = encoders(&asn_DEF_SqClosed, &sq);

		mk_ch(&ch, 9);
		assert(check(&asn_DEF_ChClosed, &ch) != 0);
		chmask = encoders(&asn_DEF_ChClosed, &ch);
		assert(chmask == sqmask);
		bad = chmask;
	}
	(void)bad;

	/* a CHOICE alone, nested, in a list, in two alternatives */
	{
		Alone_t al;
		Nested_t ne;
		Two_t two;
		List_t *li;
		List__Member *me;
		unsigned m;

		memset(&al, 0, sizeof(al));
		al.present = Alone_PR_code;
		al.choice.code = 9;
		assert(check(&asn_DEF_Alone, &al) != 0);
		/* the encoders do not check the table constraint themselves */
		m = encoders(&asn_DEF_Alone, &al);
		(void)m;
		al.choice.code = 3;
		assert(check(&asn_DEF_Alone, &al) != 0);

		memset(&ne, 0, sizeof(ne));
		ne.present = Nested_PR_a;
		ne.choice.a.present = Nested__a_PR_code;
		ne.choice.a.choice.code = 9;
		assert(check(&asn_DEF_Nested, &ne) != 0);

		li = (List_t *)calloc(1, sizeof(*li));
		me = (List__Member *)calloc(1, sizeof(*me));
		me->present = List__Member_PR_code;
		me->choice.code = 9;
		asn_sequence_add(&li->list, me);
		assert(check(&asn_DEF_List, li) != 0);
		ASN_STRUCT_FREE(asn_DEF_List, li);

		/* x has the closed set, y the extensible one */
		memset(&two, 0, sizeof(two));
		two.present = Two_PR_x;
		two.choice.x = 9;
		assert(check(&asn_DEF_Two, &two) != 0);
		two.present = Two_PR_y;
		assert(check(&asn_DEF_Two, &two) == 0);
	}

	/* an extensible set refuses nothing: the same as the SEQUENCE */
	{
		AloneOpen_t alo;
		SqOpen_t sqo;
		ChOpen_t cho;

		memset(&alo, 0, sizeof(alo));
		alo.present = AloneOpen_PR_code;
		alo.choice.code = 9;
		assert(check(&asn_DEF_AloneOpen, &alo) == 0);
		assert(encoders(&asn_DEF_AloneOpen, &alo) == (1u << NSYN) - 1);

		mk_sqo(&sqo, 9);
		mk_cho(&cho, 9);
		assert(check(&asn_DEF_ChOpen, &cho)
		       == check(&asn_DEF_SqOpen, &sqo));
		assert(encoders(&asn_DEF_ChOpen, &cho)
		       == encoders(&asn_DEF_SqOpen, &sqo));
	}

	printf("check-270: PASS\n");
	return 0;
}
