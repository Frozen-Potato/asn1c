/*
 * The types of 2656-associated-type-inner-OK.asn1: WITH COMPONENTS on
 * EXTERNAL, EMBEDDED PDV and CHARACTER STRING is checked.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <T10.h>
#include <T11.h>
#include <T12.h>
#include <T13.h>
#include <T14.h>
#include <T15.h>
#include <T16.h>
#include <T17.h>
#include <T18.h>
#include <T19.h>
#include <T20.h>
#include <T21.h>
#include <T22.h>
#include <T23.h>
#include <T24.h>
#include <T25.h>

static uint8_t data[] = { 0xAB, 1, 2, 3, 4, 5, 6 };
static uint8_t oid123[] = { 0x2a, 0x03 };	/* 1 2 3 */
static uint8_t oid124[] = { 0x2a, 0x04 };
static uint8_t seven[] = { 7 };
static uint8_t two[] = { 2 };
static uint8_t text[] = "ab";

/* An EXTERNAL value: a part which is 0 or less is not there */
struct ext {
	const EXTERNAL_t *v;
	EXTERNAL_t st;
	OBJECT_IDENTIFIER_t direct;
	INTEGER_t indirect;
	ObjectDescriptor_t dvd;
};

/* `encoding` 'o' octet-aligned, 'a' arbitrary, 'b' one of 7 bits less,
 * 's' single-ASN1-type, 0 none */
static const EXTERNAL_t *
external(uint8_t *direct, uint8_t *indirect, int dvd, int encoding, int size) {
	static struct ext e;

	memset(&e, 0, sizeof(e));
	if(direct) {
		e.direct.buf = direct;
		e.direct.size = 2;
		e.st.direct_reference = &e.direct;
	}
	if(indirect) {
		e.indirect.buf = indirect;
		e.indirect.size = 1;
		e.st.indirect_reference = &e.indirect;
	}
	if(dvd >= 0) {
		e.dvd.buf = text;
		e.dvd.size = dvd;
		e.st.data_value_descriptor = &e.dvd;
	}
	switch(encoding) {
	case 'o':
		e.st.encoding.present = EXTERNAL__encoding_PR_octet_aligned;
		e.st.encoding.choice.octet_aligned.buf = data;
		e.st.encoding.choice.octet_aligned.size = size;
		break;
	case 'a':
	case 'b':
		e.st.encoding.present = EXTERNAL__encoding_PR_arbitrary;
		e.st.encoding.choice.arbitrary.buf = data;
		e.st.encoding.choice.arbitrary.size = size;
		e.st.encoding.choice.arbitrary.bits_unused =
			encoding == 'b' ? 1 : 0;
		break;
	case 's':
		e.st.encoding.present = EXTERNAL__encoding_PR_single_ASN1_type;
		e.st.encoding.choice.single_ASN1_type.buf = data;
		e.st.encoding.choice.single_ASN1_type.size = size;
		break;
	}
	return &e.st;
}

/* An EMBEDDED PDV value with identification `id` */
static const EMBEDDED_PDV_t *
pdv(int id, int size) {
	static EMBEDDED_PDV_t st;

	memset(&st, 0, sizeof(st));
	st.identification.present = id;
	switch(id) {
	case EMBEDDED_PDV__identification_PR_syntax:
		st.identification.choice.syntax.buf = oid123;
		st.identification.choice.syntax.size = 2;
		break;
	case EMBEDDED_PDV__identification_PR_syntaxes:
		st.identification.choice.syntaxes.abstract.buf = oid123;
		st.identification.choice.syntaxes.abstract.size = 2;
		st.identification.choice.syntaxes.transfer.buf = oid124;
		st.identification.choice.syntaxes.transfer.size = 2;
		break;
	}
	st.data_value.buf = data;
	st.data_value.size = size;
	return &st;
}

#define	SYNTAXES	EMBEDDED_PDV__identification_PR_syntaxes
#define	SYNTAX		EMBEDDED_PDV__identification_PR_syntax
#define	FIXED		EMBEDDED_PDV__identification_PR_fixed

static int line_of_failure;

static void
expect(int line, const asn_TYPE_descriptor_t *td, const void *st, int want) {
	int r = asn_check_constraints(td, st, 0, 0) == 0;

	/* the same when asked again */
	if(r != want || (asn_check_constraints(td, st, 0, 0) == 0) != want) {
		fprintf(stderr, "line %d: %s: %s\n", line, td->name,
			want ? "refused" : "accepted");
		line_of_failure = line;
	}
}
/* Random filling makes values which pass the check */
static void
filled(const asn_TYPE_descriptor_t *td) {
	int i;

	for(i = 0; i < 100; i++) {
		void *st = 0;

		if(asn_random_fill(td, &st, 100)
		   || asn_check_constraints(td, st, 0, 0)) {
			fprintf(stderr, "%s: not filled\n", td->name);
			line_of_failure = 1;
			ASN_STRUCT_FREE(*td, st);
			return;
		}
		ASN_STRUCT_FREE(*td, st);
	}
}

#define	OK(type, value)		expect(__LINE__, &asn_DEF_##type, value, 1)
#define	BAD(type, value)	expect(__LINE__, &asn_DEF_##type, value, 0)

int
main(void) {
	static uint8_t dir[] = { 0x2a, 0x03 };
	T8_t t8;
	T16_t t16;
	EXTERNAL_t list_el, *list[1];
	CHARACTER_STRING_t cs;
	int i;

	OK(T1, pdv(SYNTAX, 1));
	OK(T1, pdv(FIXED, 2));
	BAD(T1, pdv(SYNTAX, 0));
	BAD(T1, pdv(SYNTAX, 3));

	OK(T2, pdv(SYNTAXES, 6));
	BAD(T2, pdv(SYNTAX, 1));

	OK(T3, pdv(SYNTAX, 1));
	OK(T3, pdv(FIXED, 1));	/* partial: another alternative */
	{
		EMBEDDED_PDV_t v = *pdv(SYNTAX, 1);
		v.identification.choice.syntax.buf = oid124;
		BAD(T3, &v);
	}

	memset(&cs, 0, sizeof(cs));
	cs.identification.present = CHARACTER_STRING__identification_PR_fixed;
	cs.string_value.buf = data;
	cs.string_value.size = 2;
	OK(T4, &cs);
	cs.string_value.size = 3;
	BAD(T4, &cs);

	OK(T5, external(oid123, 0, -1, 'o', 1));
	OK(T5, external(oid123, 0, -1, 'a', 2));
	BAD(T5, external(oid123, 0, -1, 'o', 3));
	BAD(T5, external(oid123, 0, -1, 'a', 3));
	/* the octets of these are not known */
	OK(T5, external(oid123, 0, -1, 's', 6));
	OK(T5, external(oid123, 0, -1, 'b', 6));
	BAD(T5, external(oid123, 0, -1, 0, 0));	/* no encoding */
	/* but the other components are */
	BAD(T5, external(oid123, 0, 2, 's', 6));
	BAD(T5, external(oid123, 0, 2, 'b', 6));

	/* X.690 8.18.4: indirect-reference alone, or with direct-reference */
	OK(T6, external(0, two, -1, 'o', 1));
	BAD(T6, external(0, seven, -1, 'o', 1));
	OK(T6, external(oid123, 0, -1, 'o', 1));	/* syntax */
	OK(T6, external(oid123, seven, -1, 'o', 1));	/* context-negotiation */
	BAD(T6, external(0, 0, -1, 'o', 1));	/* neither */

	OK(T7, pdv(FIXED, 2));
	BAD(T7, pdv(FIXED, 3));
	BAD(T7, pdv(SYNTAX, 1));

	memset(&t8, 0, sizeof(t8));
	t8.a = *pdv(SYNTAX, 2);
	t8.b = *pdv(SYNTAX, 3);
	t8.c = *external(oid123, 0, 2, 'o', 6);
	OK(T8, &t8);
	t8.d = (void *)external(oid123, 0, -1, 'o', 1);
	OK(T8, &t8);
	t8.d = (void *)external(oid123, 0, -1, 'o', 2);
	BAD(T8, &t8);
	t8.d = 0;
	t8.a.data_value.size = 3;
	BAD(T8, &t8);
	t8.a.data_value.size = 2;
	t8.b.data_value.size = 2;
	BAD(T8, &t8);
	t8.b.data_value.size = 4;
	t8.c.data_value_descriptor = 0;
	BAD(T8, &t8);

	OK(T9, pdv(FIXED, 4));
	BAD(T9, pdv(FIXED, 5));
	BAD(T9, pdv(SYNTAX, 1));

	OK(T10, pdv(SYNTAX, 2));
	OK(T10, pdv(FIXED, 6));
	BAD(T10, pdv(SYNTAX, 3));

	OK(T11, external(oid123, 0, -1, 'o', 2));
	BAD(T11, external(oid123, 0, -1, 'o', 1));
	/* unknown octets are not taken away */
	OK(T11, external(oid123, 0, -1, 's', 1));
	OK(T11, external(oid123, 0, -1, 'b', 1));

	OK(T12, external(0, two, -1, 'o', 1));
	OK(T12, external(oid123, two, -1, 'o', 1));
	BAD(T12, external(oid123, 0, -1, 'o', 1));

	OK(T13, pdv(SYNTAX, 1));
	OK(T13, pdv(SYNTAX, 6));	/* extensible */

	OK(T14, pdv(SYNTAX, 2));
	BAD(T14, pdv(SYNTAX, 1));

	OK(T15, pdv(SYNTAX, 6));

	list_el = *external(oid123, 0, -1, 'o', 2);
	list[0] = &list_el;
	memset(&t16, 0, sizeof(t16));
	t16.present = T16_PR_l;
	t16.choice.l.list.array = (void *)list;
	t16.choice.l.list.count = t16.choice.l.list.size = 1;
	OK(T16, &t16);
	list_el.encoding.choice.octet_aligned.size = 3;
	BAD(T16, &t16);
	memset(&t16, 0, sizeof(t16));
	t16.present = T16_PR_e;
	t16.choice.e = *pdv(SYNTAX, 2);
	OK(T16, &t16);
	t16.choice.e.data_value.size = 3;
	BAD(T16, &t16);

	OK(T17, external(dir, seven, -1, 'o', 1));
	BAD(T17, external(dir, two, -1, 'o', 1));
	OK(T17, external(dir, 0, -1, 'o', 1));	/* no context-negotiation */

	OK(T18, external(oid123, 0, -1, 'o', 1));
	BAD(T18, external(oid123, 0, 2, 'o', 1));	/* X.680 51.8.7 */

	OK(T19, external(oid123, 0, -1, 'o', 1));
	BAD(T19, external(oid124, 0, -1, 'o', 1));
	BAD(T19, external(0, two, -1, 'o', 1));

	OK(T20, external(oid123, 0, -1, 'o', 1));
	BAD(T20, external(oid123, 0, -1, 'o', 2));
	OK(T20, external(oid123, 0, -1, 's', 2));

	OK(T21, pdv(SYNTAX, 1));
	OK(T21, pdv(SYNTAX, 3));
	BAD(T21, pdv(SYNTAX, 2));
	BAD(T21, pdv(SYNTAX, 5));

	for(i = 0; i <= 6; i++) {
		expect(__LINE__, &asn_DEF_T22,
			external(oid123, 0, -1, 'o', i), i == 2 || i == 3);
	}

	OK(T23, external(oid123, 0, 2, 'o', 1));
	OK(T23, external(oid123, 0, -1, 'o', 1));
	BAD(T23, external(oid123, 0, 1, 'o', 1));

	OK(T24, external(oid123, 0, -1, 'o', 2));
	BAD(T24, external(oid123, 0, -1, 'o', 1));
	BAD(T24, external(oid124, 0, -1, 'o', 2));

	OK(T25, pdv(FIXED, 1));
	OK(T25, pdv(SYNTAX, 3));
	BAD(T25, pdv(SYNTAX, 1));
	BAD(T25, pdv(FIXED, 2));

	filled(&asn_DEF_T1);
	filled(&asn_DEF_T2);
	filled(&asn_DEF_T3);
	filled(&asn_DEF_T4);
	filled(&asn_DEF_T5);
	filled(&asn_DEF_T6);
	filled(&asn_DEF_T7);
	filled(&asn_DEF_T8);
	filled(&asn_DEF_T9);
	filled(&asn_DEF_T10);
	filled(&asn_DEF_T11);
	filled(&asn_DEF_T12);
	filled(&asn_DEF_T13);
	filled(&asn_DEF_T14);
	filled(&asn_DEF_T15);
	filled(&asn_DEF_T16);
	filled(&asn_DEF_T17);
	filled(&asn_DEF_T18);
	filled(&asn_DEF_T19);
	filled(&asn_DEF_T20);
	filled(&asn_DEF_T21);
	filled(&asn_DEF_T22);
	filled(&asn_DEF_T23);
	filled(&asn_DEF_T24);
	filled(&asn_DEF_T25);

	assert(!line_of_failure);
	return 0;
}
