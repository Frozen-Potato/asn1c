/*
 * The constraints of an ENUMERATED which a row of a further object set writes
 * again (2741-further-set-enumerated-OK.asn1, X.680 C.4, X.682 10.21).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <U.h>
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

int
main(void) {
	expect(&asn_DEF_T, "<a>1</a><v><E><x/></E></v>", 1);
	expect(&asn_DEF_T, "<a>1</a><v><E><y/></E></v>", 1);
	expect(&asn_DEF_T, "<a>1</a><v><E><z/></E></v>", 0);
	expect(&asn_DEF_T, "<a>2</a><v><E><x/></E></v>", 0);
	expect(&asn_DEF_T, "<a>2</a><v><E><y/></E></v>", 1);
	expect(&asn_DEF_T, "<a>2</a><v><E><z/></E></v>", 0);
	expect(&asn_DEF_T, "<a>3</a><v><E><x/></E></v>", 1);
	expect(&asn_DEF_T, "<a>3</a><v><E><y/></E></v>", 0);
	expect(&asn_DEF_T, "<a>3</a><v><E><z/></E></v>", 1);
	expect(&asn_DEF_U, "<a>1</a><v><X><x/></X></v>", 1);
	expect(&asn_DEF_U, "<a>1</a><v><X><y/></X></v>", 0);
	expect(&asn_DEF_U, "<a>1</a><v><X><z/></X></v>", 0);
	round_trip(&asn_DEF_T, "<T><a>2</a><v><E><y/></E></v></T>");
	round_trip(&asn_DEF_U, "<U><a>1</a><v><X><x/></X></v></U>");
	random_values(&asn_DEF_T);
	random_values(&asn_DEF_U);
	return 0;
}
