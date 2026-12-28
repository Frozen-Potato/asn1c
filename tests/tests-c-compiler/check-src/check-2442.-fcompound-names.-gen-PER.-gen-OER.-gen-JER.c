/*
 * A value set or value name means what it means in the module which has it
 * (X.683 8.4, 9.7), not in the module which uses the type.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>
#include <F.h>

static void
value(const asn_TYPE_descriptor_t *td, const char *body, int expected) {
	char xml[300];
	void *s = 0;
	asn_dec_rval_t rv;
	int valid;

	snprintf(xml, sizeof(xml), "<%s>%s</%s>", td->xml_tag, body,
		td->xml_tag);
	rv = asn_decode(0, ATS_BASIC_XER, td, &s, xml, strlen(xml));
	assert(rv.code == RC_OK);
	valid = asn_check_constraints(td, s, 0, 0) == 0;
	if(valid != expected)
		fprintf(stderr, "%s: valid %d\n", xml, valid);
	assert(valid == expected);
	if(valid) {
		unsigned char buf[64], again[64];
		asn_enc_rval_t er, er2;
		void *back = 0;

		er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, s,
			buf, sizeof(buf));
		assert(er.encoded > 0);
		rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, td, &back, buf,
			er.encoded);
		assert(rv.code == RC_OK);
		er2 = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td,
			back, again, sizeof(again));
		assert(er2.encoded == er.encoded);
		assert(!memcmp(buf, again, er.encoded));
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, s);
}

/* The UNALIGNED PER encoding of D: T is constrained to 100..200 */
static void
per_of_d(asn_int_t v, unsigned char expected) {
	D_t d = v;
	unsigned char buf[8];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER,
		&asn_DEF_D, &d, buf, sizeof(buf));
	assert(er.encoded == 1);
	assert(buf[0] == expected);
}

#define	OBJECT(id, body)	"<id>" #id "</id><v>" body "</v>"
#define	N(v)	"<INTEGER>" #v "</INTEGER>"
#define	SQ(a, b, c)	"<SEQUENCE><a>" #a "</a><b>" #b "</b><c>" #c \
	"</c></SEQUENCE>"

int
main(void) {
	const asn_TYPE_descriptor_t *A = &asn_DEF_A, *B = &asn_DEF_B,
		*C = &asn_DEF_C, *D = &asn_DEF_D, *E = &asn_DEF_E;

	/* Ps: W of the template's module, X the actual W */
	value(A, OBJECT(6, N(150)), 1);
	value(A, OBJECT(6, N(1)), 0);
	value(A, OBJECT(7, SQ(1, 150, 150)), 1);
	value(A, OBJECT(7, SQ(2, 6, 200)), 1);
	value(A, OBJECT(7, SQ(150, 150, 150)), 0);
	value(A, OBJECT(7, SQ(1, 1, 150)), 0);
	value(A, OBJECT(7, SQ(1, 150, 149)), 0);

	/* po: the dummy reference W */
	value(A, OBJECT(4, SQ(1, 150, 300)), 1);
	value(A, OBJECT(4, SQ(2, 4, 400)), 1);
	value(A, OBJECT(4, SQ(150, 150, 300)), 0);
	value(A, OBJECT(4, SQ(1, 1, 300)), 0);
	value(A, OBJECT(4, SQ(1, 150, 1)), 0);

	/* Pt */
	value(B, "<a>1</a><b>150</b><c>200</c>", 1);
	value(B, "<a>2</a><b>9</b><c>100</c>", 1);
	value(B, "<a>150</a><b>150</b><c>150</c>", 0);
	value(B, "<a>1</a><b>1</b><c>150</c>", 0);
	value(B, "<a>1</a><b>150</b><c>2</c>", 0);

	/* Pv: W of its module, the actual W, and n */
	value(C, "150", 1);
	value(C, "1", 1);
	value(C, "3", 1);
	value(C, "7", 0);

	/* a type and a value set which have no parameters */
	value(D, "100", 1);
	value(D, "1", 0);
	value(E, "150", 1);
	value(E, "7", 1);
	value(E, "1", 0);

	/* object sets written in place; "l" is extensible */
#define	FV(i, j, k, l)	"<i>" #i "</i><j>" #j "</j><k>" #k "</k><l>" #l "</l>"
	value(&asn_DEF_F, FV(31, 31, 33, 31), 1);
	value(&asn_DEF_F, FV(32, 31, 34, 99), 1);
	value(&asn_DEF_F, FV(33, 31, 33, 31), 0);
	value(&asn_DEF_F, FV(31, 32, 33, 31), 0);
	value(&asn_DEF_F, FV(31, 31, 31, 31), 0);

	per_of_d(100, 0x00);
	per_of_d(150, 0x64);

	return 0;
}
