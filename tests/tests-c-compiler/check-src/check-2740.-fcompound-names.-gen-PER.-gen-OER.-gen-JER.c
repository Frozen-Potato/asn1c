/*
 * The values of a REAL held as a float in object set tables
 * (2740-further-set-real-OK.asn1, X.682 10.6 b, 10.19 to 10.21).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <First.h>
#include <Further.h>
#include <Other.h>
#include <Keyed.h>
#include <asn_random_fill.h>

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
	assert(dr.code == RC_OK);
	got = asn_check_constraints(td, st, 0, 0) == 0;
	if(got != want) fprintf(stderr, "%s: want %d\n", xer, want);
	assert(got == want);
	ASN_STRUCT_FREE(*td, st);
}

/* The value passes and comes back from each encoding */
static void
round_trip(const asn_TYPE_descriptor_t *td, const char *xer) {
	static const enum asn_transfer_syntax syntaxes[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER,
		ATS_CANONICAL_XER, ATS_JER };
	void *st = 0;
	size_t i;
	assert(asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer)).code
	       == RC_OK);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
		unsigned char buf[512];
		void *back = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], td,
						st, buf, sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		assert(asn_decode(0, syntaxes[i], td, &back, buf, er.encoded)
			       .code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
random_values(const asn_TYPE_descriptor_t *td) {
	int i;
	for(i = 0; i < 2000; i++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 100) == 0);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

/* The open type of K1 is not one which the value of &r selects */
static void
refused(const char *xer) {
	void *st = 0;
	assert(asn_decode(0, ATS_BASIC_XER, &asn_DEF_Keyed, &st, xer,
			  strlen(xer)).code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_Keyed, st);
}

int
main(void) {
	expect(&asn_DEF_First, "<a>1</a><v>1</v>", 1);
	expect(&asn_DEF_First, "<a>1</a><v>2</v>", 0);
	expect(&asn_DEF_First, "<a>2</a><v>2</v>", 1);
	/* 4.0 is in the first set only */
	expect(&asn_DEF_Further, "<v>1</v>", 1);
	expect(&asn_DEF_Further, "<v>2</v>", 1);
	expect(&asn_DEF_Further, "<v>4</v>", 0);
	expect(&asn_DEF_Further, "<v>3</v>", 0);
	/* the INTEGER column, beside the float of the further set */
	expect(&asn_DEF_Other, "<a>1</a>", 1);
	expect(&asn_DEF_Other, "<a>2</a>", 0);
	round_trip(&asn_DEF_First, "<First><a>3</a><v>2</v></First>");
	round_trip(&asn_DEF_Further, "<Further><v>2</v></Further>");
	round_trip(&asn_DEF_Keyed,
		   "<Keyed><r>1</r><v><INTEGER>5</INTEGER></v></Keyed>");
	round_trip(&asn_DEF_Keyed, "<Keyed><r>1.5</r>"
				   "<v><BOOLEAN><true/></BOOLEAN></v></Keyed>");
	refused("<Keyed><r>1</r><v><BOOLEAN><true/></BOOLEAN></v></Keyed>");
	refused("<Keyed><r>3</r><v><INTEGER>5</INTEGER></v></Keyed>");
	random_values(&asn_DEF_First);
	random_values(&asn_DEF_Further);
	random_values(&asn_DEF_Other);
	random_values(&asn_DEF_Keyed);
	return 0;
}
