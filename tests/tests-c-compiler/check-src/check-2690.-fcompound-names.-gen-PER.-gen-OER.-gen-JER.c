/*
 * A further object set written on a component which "@" names, or on the
 * name of a parameterized type (2690-further-set-of-reference-OK.asn1,
 * X.682 10.15, X.680 49.1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Param.h>
#include <Named.h>
#include <Chain.h>
#include <Within.h>
#include <Above.h>
#include <Open.h>
#include <Held.h>
#include <Alone.h>
#include <Pick.h>
#include <Listed.h>
#include <Sets.h>
#include <Top.h>
#include <asn_random_fill.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER };

/* The value passes and comes back from each encoding */
static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
		unsigned char buf[4096];
		void *back = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], td,
						st, buf, sizeof(buf));
		asn_dec_rval_t dr;
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		dr = asn_decode(0, syntaxes[i], td, &back, buf, er.encoded);
		assert(dr.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		assert(asn_check_constraints(td, back, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
}

/* Whether the value of the XER text passes */
static void
expect(const asn_TYPE_descriptor_t *td, const char *body, int want) {
	char xer[256];
	void *st = 0;
	asn_dec_rval_t dr;
	int got;

	snprintf(xer, sizeof(xer), "<%s>%s</%s>", td->xml_tag, body,
		 td->xml_tag);
	dr = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
	got = dr.code == RC_OK && asn_check_constraints(td, st, 0, 0) == 0;
	if(got != want) fprintf(stderr, "%s: want %d\n", xer, want);
	assert(got == want);
	if(want) round_trip(td, st);
	ASN_STRUCT_FREE(*td, st);
}

static void
random_values(const asn_TYPE_descriptor_t *td) {
	int i;
	for(i = 0; i < 100; i++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 100) == 0);
		round_trip(td, st);
		ASN_STRUCT_FREE(*td, st);
	}
}

/* The relation: id 3 has a row in S1, the further set does not have it */
static void
relation(const asn_TYPE_descriptor_t *td) {
	expect(td, "<a>1</a><v><INTEGER>5</INTEGER></v>", 1);
	expect(td, "<a>2</a><v><BOOLEAN><true/></BOOLEAN></v>", 1);
	expect(td, "<a>3</a><v><NULL/></v>", 0);
	/* v is that of the row in S1 */
	expect(td, "<a>1</a><v><BOOLEAN><true/></BOOLEAN></v>", 0);
	random_values(td);
}

int
main(void) {
	/* SEQUENCE { [0] SEQUENCE OF INTEGER { n } } */
	unsigned char der[] = { 0x30, 0x05, 0xa0, 0x03, 0x02, 0x01, 0 };
	int n;

	relation(&asn_DEF_Param);
	relation(&asn_DEF_Named);
	relation(&asn_DEF_Chain);
	relation(&asn_DEF_Within);
	relation(&asn_DEF_Above);
	relation(&asn_DEF_Held);

	/* an extensible further set does not limit (X.681 12.9) */
	expect(&asn_DEF_Open, "<a>3</a><v><NULL/></v>", 1);

	expect(&asn_DEF_Alone, "<a>2</a>", 1);
	expect(&asn_DEF_Alone, "<a>3</a>", 0);
	expect(&asn_DEF_Pick, "<a>1</a>", 1);
	expect(&asn_DEF_Pick, "<a>3</a>", 0);
	expect(&asn_DEF_Sets, "<a>2</a>", 1);
	expect(&asn_DEF_Sets, "<a>3</a>", 0);
	expect(&asn_DEF_Top, "1", 1);
	expect(&asn_DEF_Top, "3", 0);
	for(n = 1; n <= 3; n++) {
		void *st = 0;
		asn_dec_rval_t dr;
		der[6] = n;
		dr = asn_decode(0, ATS_DER, &asn_DEF_Listed, &st, der,
				sizeof(der));
		assert(dr.code == RC_OK);
		assert((asn_check_constraints(&asn_DEF_Listed, st, 0, 0) == 0)
		       == (n < 3));
		ASN_STRUCT_FREE(asn_DEF_Listed, st);
	}

	random_values(&asn_DEF_Alone);
	random_values(&asn_DEF_Pick);
	random_values(&asn_DEF_Listed);
	random_values(&asn_DEF_Sets);
	random_values(&asn_DEF_Top);

	return 0;
}
