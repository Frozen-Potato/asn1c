/*
 * A type that is a class field with a constraint of its own (Top2 ::=
 * CL.&id (1..5), see 282-class-field-constraints-OK.asn1) is the type of the
 * field with the constraint applied in series (X.681 14.3, X.680 50.1): the
 * range is checked by asn_check_constraints() and it is a PER and OER
 * constraint, as for INTEGER (1..5), whether the type stands alone, is
 * a component, an alternative or an element of a list, or is named by another
 * type (Top4 ::= Top2). A component, an alternative or an element written as
 * the field alone (e CL2.&id) has the constraint the class gives the field.
 * The bytes are those of the same types written inline (X.691 10.3.20: a
 * table constraint after an extensible constraint removes the extensibility;
 * X.696 8.2.3: only the last constraint of a series is extensible; a table
 * constraint alone is no PER constraint, X.691 10.3.4). BER, DER, XER and
 * JER are not changed by the constraints.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Top2.h>
#include <Top2e.h>
#include <Top2t.h>
#include <Top2x.h>
#include <Top2y.h>
#include <Top2n.h>
#include <Top7.h>
#include <Top7e.h>
#include <Top8.h>
#include <Top11.h>
#include <Top4.h>
#include <Seq.h>
#include <Cls.h>
#include <Cho.h>
#include <Opt.h>
#include <SofC.h>
#include <SofT.h>
#include <SofI.h>
#include <Bits.h>

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

static char *
hex_of(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
       const void *st) {
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	char *out;
	size_t i, n;
	if(!r.buffer || r.result.encoded < 0) {
		free(r.buffer);
		return strdup("ERR");
	}
	n = (size_t)r.result.encoded;
	out = (char *)malloc(n * 2 + 1);
	assert(out);
	for(i = 0; i < n; i++)
		sprintf(out + i * 2, "%02x", ((unsigned char *)r.buffer)[i]);
	free(r.buffer);
	return out;
}

static void
expect_one(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
           const void *st, const char *want) {
	char *got = hex_of(syn, td, st);
	if(strcmp(got, want)) {
		fprintf(stderr, "%s: syntax %d: got %s, want %s\n",
			td->name, (int)syn, got, want);
		abort();
	}
	free(got);
	if(strcmp(want, "ERR")) {
		/* the bytes decode to an equal value */
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syn, td, st);
		void *back = 0;
		size_t len = (size_t)r.result.encoded;
		asn_dec_rval_t rv;
		rv = asn_decode(0, syn, td, &back, r.buffer, len);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/* a valid value: its bytes in UPER, APER, OER and DER */
static void
ok(const asn_TYPE_descriptor_t *td, const void *st, const char *uper,
   const char *aper, const char *oer, const char *der) {
	assert(check(td, st) == 0);
	expect_one(ATS_UNALIGNED_BASIC_PER, td, st, uper);
	expect_one(ATS_ALIGNED_BASIC_PER, td, st, aper);
	expect_one(ATS_BASIC_OER, td, st, oer);
	expect_one(ATS_DER, td, st, der);
	/* every syntax round trips */
	{
		static const enum asn_transfer_syntax syns[] = {
			ATS_BER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
			ATS_CANONICAL_OER
		};
		size_t i;
		for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
			asn_encode_to_new_buffer_result_t r =
				asn_encode_to_new_buffer(0, syns[i], td, st);
			void *back = 0;
			asn_dec_rval_t rv;
			assert(r.buffer);
			rv = asn_decode(0, syns[i], td, &back, r.buffer,
					(size_t)r.result.encoded);
			assert(rv.code == RC_OK);
			assert(td->op->compare_struct(td, st, back) == 0);
			ASN_STRUCT_FREE(*td, back);
			free(r.buffer);
		}
	}
}

/* a value the type refuses, which PER does not encode either */
static void
refused(const asn_TYPE_descriptor_t *td, const void *st) {
	assert(check(td, st) != 0);
	expect_one(ATS_UNALIGNED_BASIC_PER, td, st, "ERR");
	expect_one(ATS_ALIGNED_BASIC_PER, td, st, "ERR");
}

/* a value the check refuses (a table) but which PER encodes as `uper` */
static void
table_refused(const asn_TYPE_descriptor_t *td, const void *st,
              const char *uper) {
	assert(check(td, st) != 0);
	expect_one(ATS_UNALIGNED_BASIC_PER, td, st, uper);
}

static asn_int_t *
mk(asn_int_t v) {
	asn_int_t *p = (asn_int_t *)calloc(1, sizeof(*p));
	assert(p);
	*p = v;
	return p;
}

static void
defined_types(void) {
	Top2_t t2;
	Top2e_t t2e;
	Top2t_t t2t;
	Top2x_t t2x;
	Top2y_t t2y;
	Top2n_t t2n;
	Top7_t t7;
	Top7e_t t7e;
	Top11_t t11;
	Top4_t t4;
	Top8_t t8;

	/* (1..5): 3 bits, one octet in OER; 7 is refused */
	t2 = 5;
	ok(&asn_DEF_Top2, &t2, "80", "80", "05", "020105");
	t2 = 3;
	ok(&asn_DEF_Top2, &t2, "40", "40", "03", "020103");
	t2 = 7;
	refused(&asn_DEF_Top2, &t2);
	t2 = 0;
	refused(&asn_DEF_Top2, &t2);

	/* Top4 ::= Top2 is the same type */
	t4 = 5;
	ok(&asn_DEF_Top4, &t4, "80", "80", "05", "020105");
	t4 = 7;
	refused(&asn_DEF_Top4, &t4);

	/* (1..5, ...): the extension bit; not OER-visible (X.696 8.2.1) */
	t2e = 5;
	ok(&asn_DEF_Top2e, &t2e, "40", "40", "0105", "020105");
	t2e = 7;
	ok(&asn_DEF_Top2e, &t2e, "808380", "800107", "0107", "020107");

	/* ({S}) (1..5): the range is the constraint of PER and OER, S has
	 * the ids 1, 2 and 5 */
	t2t = 5;
	ok(&asn_DEF_Top2t, &t2t, "80", "80", "05", "020105");
	t2t = 2;
	ok(&asn_DEF_Top2t, &t2t, "20", "20", "02", "020102");
	t2t = 3;
	table_refused(&asn_DEF_Top2t, &t2t, "40");
	t2t = 7;
	refused(&asn_DEF_Top2t, &t2t);

	/* (1..5, ...) ({S}): the table constraint after an extensible one
	 * removes the extension (X.691 10.3.20, X.696 8.2.3) */
	t2x = 5;
	ok(&asn_DEF_Top2x, &t2x, "80", "80", "05", "020105");
	t2x = 3;
	table_refused(&asn_DEF_Top2x, &t2x, "40");
	t2x = 7;
	refused(&asn_DEF_Top2x, &t2x);

	/* ({S}) (1..5, ...): the last constraint is the extensible one */
	t2y = 5;
	ok(&asn_DEF_Top2y, &t2y, "40", "40", "0105", "020105");
	t2y = 7;
	assert(check(&asn_DEF_Top2y, &t2y) != 0);
	expect_one(ATS_UNALIGNED_BASIC_PER, &asn_DEF_Top2y, &t2y, "808380");

	/* a table constraint alone is no PER or OER constraint (X.691 10.3.4) */
	t2n = 5;
	ok(&asn_DEF_Top2n, &t2n, "0105", "0105", "0105", "020105");
	t2n = 3;
	assert(check(&asn_DEF_Top2n, &t2n) != 0);
	expect_one(ATS_UNALIGNED_BASIC_PER, &asn_DEF_Top2n, &t2n, "0103");

	/* the class has (0..255) and the type (1..5): (1..5) */
	t7 = 5;
	ok(&asn_DEF_Top7, &t7, "80", "80", "05", "020105");
	t7 = 7;
	refused(&asn_DEF_Top7, &t7);
	t7 = 300;
	refused(&asn_DEF_Top7, &t7);
	t7e = 5;
	ok(&asn_DEF_Top7e, &t7e, "40", "40", "05", "020105");

	/* (1..5) (2..4): the series is (2..4), 3 bits for 3 values */
	t11 = 4;
	ok(&asn_DEF_Top11, &t11, "80", "80", "04", "020104");
	t11 = 3;
	ok(&asn_DEF_Top11, &t11, "40", "40", "03", "020103");
	t11 = 5;
	refused(&asn_DEF_Top11, &t11);
	t11 = 1;
	refused(&asn_DEF_Top11, &t11);

	/* the size of the type (2..3) in the class's (1..4) */
	memset(&t8, 0, sizeof(t8));
	OCTET_STRING_fromString(&t8, "ab");
	ok(&asn_DEF_Top8, &t8, "61c4", "006162", "026162", "16026162");
	ASN_STRUCT_RESET(asn_DEF_Top8, &t8);
	OCTET_STRING_fromString(&t8, "abcd");
	refused(&asn_DEF_Top8, &t8);
	ASN_STRUCT_RESET(asn_DEF_Top8, &t8);
	OCTET_STRING_fromString(&t8, "a");
	refused(&asn_DEF_Top8, &t8);
	ASN_STRUCT_RESET(asn_DEF_Top8, &t8);
}

static void
components(void) {
	Seq_t sq;
	Cls_t cl;
	Cho_t ch;
	Opt_t op;
	Bits_t bt;
	SofC_t *sc;
	SofT_t *st;
	SofI_t *si;

	/* m CL.&id (1..5) and n Top2 are the same */
	memset(&sq, 0, sizeof(sq));
	sq.m = 5;
	sq.n = 5;
	ok(&asn_DEF_Seq, &sq, "90", "90", "0505", "3006800105810105");
	sq.m = 7;
	refused(&asn_DEF_Seq, &sq);
	sq.m = 5;
	sq.n = 7;
	refused(&asn_DEF_Seq, &sq);

	/* e CL2.&id: the (0..255) of the class: one octet */
	memset(&cl, 0, sizeof(cl));
	cl.e = 5;
	ok(&asn_DEF_Cls, &cl, "05", "05", "05", "3003800105");
	cl.e = 255;
	ok(&asn_DEF_Cls, &cl, "ff", "ff", "ff", "3004800200ff");
	cl.e = 300;
	refused(&asn_DEF_Cls, &cl);
	cl.e = -1;
	refused(&asn_DEF_Cls, &cl);

	/* an alternative */
	memset(&ch, 0, sizeof(ch));
	ch.present = Cho_PR_f;
	ch.choice.f = 5;
	ok(&asn_DEF_Cho, &ch, "0280", "0005", "8005", "800105");
	ch.choice.f = 300;
	refused(&asn_DEF_Cho, &ch);
	ch.present = Cho_PR_g;
	ch.choice.g = 5;
	ok(&asn_DEF_Cho, &ch, "c0", "c0", "8105", "810105");
	ch.choice.g = 7;
	refused(&asn_DEF_Cho, &ch);

	/* OPTIONAL and DEFAULT components of a SET */
	memset(&op, 0, sizeof(op));
	op.h = mk(5);
	op.i = mk(5);
	ASN_SET_MKPRESENT(&op._presence_map, Opt_PR_h);
	ASN_SET_MKPRESENT(&op._presence_map, Opt_PR_i);
	ok(&asn_DEF_Opt, &op, "c14140", "c00505", "c00505", "3106800105810105");
	*op.i = 300;
	refused(&asn_DEF_Opt, &op);
	*op.i = 5;
	*op.h = 300;
	refused(&asn_DEF_Opt, &op);
	ASN_STRUCT_RESET(asn_DEF_Opt, &op);

	/* the elements of a list */
	sc = (SofC_t *)calloc(1, sizeof(*sc));
	asn_sequence_add(&sc->list, mk(5));
	ok(&asn_DEF_SofC, sc, "0105", "0105", "010105", "3003020105");
	asn_sequence_add(&sc->list, mk(300));
	refused(&asn_DEF_SofC, sc);
	ASN_STRUCT_FREE(asn_DEF_SofC, sc);

	st = (SofT_t *)calloc(1, sizeof(*st));
	asn_sequence_add(&st->list, mk(5));
	ok(&asn_DEF_SofT, st, "0180", "0180", "010105", "3003020105");
	asn_sequence_add(&st->list, mk(7));
	refused(&asn_DEF_SofT, st);
	ASN_STRUCT_FREE(asn_DEF_SofT, st);

	si = (SofI_t *)calloc(1, sizeof(*si));
	asn_sequence_add(&si->list, mk(5));
	ok(&asn_DEF_SofI, si, "0180", "0180", "010105", "3003020105");
	asn_sequence_add(&si->list, mk(7));
	refused(&asn_DEF_SofI, si);
	ASN_STRUCT_FREE(asn_DEF_SofI, si);

	/* a BIT STRING and an OCTET STRING of a fixed size in the class */
	memset(&bt, 0, sizeof(bt));
	{
		static const uint8_t bs[] = { 0xa0 };
		static const uint8_t os[] = { 0xab, 0xcd };
		bt.a.buf = (uint8_t *)malloc(sizeof(bs));
		memcpy(bt.a.buf, bs, sizeof(bs));
		bt.a.size = 1;
		bt.a.bits_unused = 4;
		bt.b.buf = (uint8_t *)malloc(sizeof(os));
		memcpy(bt.b.buf, os, sizeof(os));
		bt.b.size = 2;
	}
	ok(&asn_DEF_Bits, &bt, "aabcd0", "aabcd0", "a0abcd",
	   "3008800204a08102abcd");
	ASN_STRUCT_RESET(asn_DEF_Bits, &bt);
}

int
main(void) {
	defined_types();
	components();
	printf("check-282: PASS\n");
	return 0;
}
