/*
 * A simple table constraint (CL.&id ({S}), see
 * 275-table-constraint-shapes-OK.asn1) restricts the value to the &id values
 * of the objects of {S} (X.682 10.3-10.6) wherever the constrained type
 * appears. A closed set refuses a value it does not have in
 * asn_check_constraints(): the element of a SEQUENCE OF or SET OF (also
 * nested and inline in a SEQUENCE), a defined type (Top ::= CL.&id ({S}))
 * alone, as a component of a SEQUENCE or SET, an alternative of a CHOICE, the
 * element of a list, a type defined as it (Alias ::= Top) and one that
 * adds a constraint of its own (Top (1..3)). A set that is
 * extensible (X.681 12.8, 12.9) has more objects than the ones listed: it
 * refuses nothing. Values of the set round trip in every syntax.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SofClosed.h>
#include <SetofClosed.h>
#include <SofOpen.h>
#include <SetofOpen.h>
#include <Nested.h>
#include <InSeq.h>
#include <Top.h>
#include <TopOpen.h>
#include <Alias.h>
#include <UseSeq.h>
#include <UseSet.h>
#include <UseCh.h>
#include <UseSof.h>
#include <UseAlias.h>
#include <Narrow.h>
#include <UseNarrow.h>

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

static asn_int_t *
mk(asn_int_t v) {
	asn_int_t *p = (asn_int_t *)calloc(1, sizeof(*p));
	assert(p);
	*p = v;
	return p;
}

/* the checks of one id: `ok` for the closed set, the open set takes all */
static void
ids(asn_int_t id, int ok) {
	SofClosed_t *sc = (SofClosed_t *)calloc(1, sizeof(*sc));
	SetofClosed_t *tc = (SetofClosed_t *)calloc(1, sizeof(*tc));
	SofOpen_t *so = (SofOpen_t *)calloc(1, sizeof(*so));
	SetofOpen_t *to = (SetofOpen_t *)calloc(1, sizeof(*to));
	Nested_t *ne = (Nested_t *)calloc(1, sizeof(*ne));
	Nested__Member *nm = (Nested__Member *)calloc(1, sizeof(*nm));
	InSeq_t *is = (InSeq_t *)calloc(1, sizeof(*is));
	UseSof_t *us = (UseSof_t *)calloc(1, sizeof(*us));
	UseSeq_t seq;
	UseSet_t set;
	UseCh_t ch;
	UseAlias_t al;
	UseNarrow_t nw;
	Narrow_t narrow = id;
	Top_t top = id;
	TopOpen_t topo = id;
	Alias_t alias = id;

	asn_sequence_add(&sc->list, mk(id));
	asn_set_add(&tc->list, mk(id));
	asn_sequence_add(&so->list, mk(id));
	asn_set_add(&to->list, mk(id));
	asn_sequence_add(&nm->list, mk(id));
	asn_sequence_add(&ne->list, nm);
	asn_sequence_add(&is->x.list, mk(id));
	asn_set_add(&is->y.list, mk(id));
	asn_sequence_add(&us->list, mk(id));

	memset(&seq, 0, sizeof(seq));
	seq.a = id;
	seq.c = id;
	memset(&set, 0, sizeof(set));
	set.a = id;
	set.b = id;
	ASN_SET_MKPRESENT(&set._presence_map, UseSet_PR_a);
	ASN_SET_MKPRESENT(&set._presence_map, UseSet_PR_b);
	memset(&ch, 0, sizeof(ch));
	ch.present = UseCh_PR_a;
	ch.choice.a = id;
	memset(&al, 0, sizeof(al));
	al.a = id;
	memset(&nw, 0, sizeof(nw));
	nw.m = id;
	nw.n = id;

	if(ok) {
		roundtrip(&asn_DEF_SofClosed, sc);
		roundtrip(&asn_DEF_SetofClosed, tc);
		roundtrip(&asn_DEF_Nested, ne);
		roundtrip(&asn_DEF_InSeq, is);
		roundtrip(&asn_DEF_Top, &top);
		roundtrip(&asn_DEF_Alias, &alias);
		roundtrip(&asn_DEF_UseSeq, &seq);
		roundtrip(&asn_DEF_UseSet, &set);
		roundtrip(&asn_DEF_UseCh, &ch);
		roundtrip(&asn_DEF_UseSof, us);
		roundtrip(&asn_DEF_UseAlias, &al);
		roundtrip(&asn_DEF_Narrow, &narrow);
		roundtrip(&asn_DEF_UseNarrow, &nw);
	} else {
		assert(check(&asn_DEF_SofClosed, sc) != 0);
		assert(check(&asn_DEF_SetofClosed, tc) != 0);
		assert(check(&asn_DEF_Nested, ne) != 0);
		assert(check(&asn_DEF_InSeq, is) != 0);
		assert(check(&asn_DEF_Top, &top) != 0);
		assert(check(&asn_DEF_Alias, &alias) != 0);
		assert(check(&asn_DEF_UseSeq, &seq) != 0);
		assert(check(&asn_DEF_UseSet, &set) != 0);
		assert(check(&asn_DEF_UseCh, &ch) != 0);
		assert(check(&asn_DEF_UseSof, us) != 0);
		assert(check(&asn_DEF_UseAlias, &al) != 0);
		/* 3 is in (1..3) and (0..3) but not in the set */
		assert(check(&asn_DEF_Narrow, &narrow) != 0);
		assert(check(&asn_DEF_UseNarrow, &nw) != 0);
		nw.n = 1;
		assert(check(&asn_DEF_UseNarrow, &nw) != 0);
		nw.n = id;
		nw.m = 1;
		assert(check(&asn_DEF_UseNarrow, &nw) != 0);
	}

	/* an extensible set refuses nothing */
	assert(check(&asn_DEF_SofOpen, so) == 0);
	assert(check(&asn_DEF_SetofOpen, to) == 0);
	assert(check(&asn_DEF_TopOpen, &topo) == 0);
	roundtrip(&asn_DEF_SofOpen, so);
	roundtrip(&asn_DEF_SetofOpen, to);
	roundtrip(&asn_DEF_TopOpen, &topo);

	/* UseSeq and UseSet hold a Top and a TopOpen: the Top decides */
	seq.b = mk(id);
	assert((check(&asn_DEF_UseSeq, &seq) == 0) == ok);
	free(seq.b);

	ASN_STRUCT_FREE(asn_DEF_SofClosed, sc);
	ASN_STRUCT_FREE(asn_DEF_SetofClosed, tc);
	ASN_STRUCT_FREE(asn_DEF_SofOpen, so);
	ASN_STRUCT_FREE(asn_DEF_SetofOpen, to);
	ASN_STRUCT_FREE(asn_DEF_Nested, ne);
	ASN_STRUCT_FREE(asn_DEF_InSeq, is);
	ASN_STRUCT_FREE(asn_DEF_UseSof, us);
}

int
main(void) {
	/* the ids of the closed set */
	ids(1, 1);
	ids(2, 1);
	/* ids it does not have, inside and outside of the (0..255) range */
	ids(0, 0);
	ids(3, 0);
	ids(9, 0);
	ids(255, 0);

	/* the empty list and the optional component take no id */
	{
		SofClosed_t *sc = (SofClosed_t *)calloc(1, sizeof(*sc));
		UseSeq_t seq;
		assert(check(&asn_DEF_SofClosed, sc) == 0);
		ASN_STRUCT_FREE(asn_DEF_SofClosed, sc);
		memset(&seq, 0, sizeof(seq));
		seq.a = 1;
		seq.c = 9;
		roundtrip(&asn_DEF_UseSeq, &seq);
	}

	printf("check-275 (indirect choice): PASS\n");
	return 0;
}
