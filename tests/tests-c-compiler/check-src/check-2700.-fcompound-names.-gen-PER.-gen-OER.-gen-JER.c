/*
 * A row of a further object set whose type is used nowhere else
 * (2700-further-set-row-inline-OK.asn1, X.682 10.19, 10.21).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Closed.h>
#include <Ext.h>
#include <Open.h>
#include <Held.h>
#include <First.h>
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
	for(i = 0; i < 200; i++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 100) == 0);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

#define INT "<a>1</a><v><INTEGER>4</INTEGER></v>"
#define BOOL "<a>2</a><v><BOOLEAN><true/></BOOLEAN></v>"

int
main() {
	const asn_TYPE_descriptor_t *closed = &asn_DEF_Closed;
	const asn_TYPE_descriptor_t *ext = &asn_DEF_Ext;

	expect(closed, INT, 0);
	expect(closed, BOOL, 1);
	expect(closed, "<a>3</a><v><Q><x>3</x></Q></v>", 0);
	expect(closed, "<a>4</a><v><L><INTEGER>1</INTEGER></L></v>", 0);
	expect(ext, INT, 0);
	expect(ext, BOOL, 1);
	/* not in the further set, which is extensible (X.681 12.9) */
	expect(ext, "<a>3</a><v><Q><x>3</x></Q></v>", 1);
	expect(&asn_DEF_Open, INT, 1);
	expect(&asn_DEF_Held, "<SEQUENCE>" INT "</SEQUENCE>", 0);
	expect(&asn_DEF_Held, "<SEQUENCE>" BOOL "</SEQUENCE>", 1);
	round_trip(&asn_DEF_First,
		   "<First><a>1</a><v><SEQUENCE><x>7</x></SEQUENCE></v></First>");
	round_trip(&asn_DEF_First, "<First><a>4</a><v><SEQUENCE_OF>"
		   "<BOOLEAN><true/></BOOLEAN></SEQUENCE_OF></v></First>");
	random_values(&asn_DEF_First);
	random_values(closed);
	random_values(ext);
	random_values(&asn_DEF_Open);
	random_values(&asn_DEF_Held);
	return 0;
}
