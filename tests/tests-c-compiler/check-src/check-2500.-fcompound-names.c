/*
 * REAL constraints written with integers (X.680 21.8, 51.4.2 NOTE, 51.4.3,
 * 50.2): each value is checked against each type.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <Closed.h>
#include <OpenLow.h>
#include <OpenHigh.h>
#include <BelowZero.h>
#include <UpToZero.h>
#include <FromZero.h>
#include <Negative.h>
#include <Gap.h>
#include <Singles.h>
#include <Except.h>
#include <AllButZero.h>
#include <Serial.h>
#include <FromRef.h>
#include <ToRef.h>
#include <Extensible.h>
#include <Contained.h>
#include <Float.h>
#include <Members.h>

static const char *values[] = {
	"<MINUS-INFINITY/>", "-5", "-0.5", "-0", "0", "0.5", "1.5", "2",
	"5", "10", "20", "<PLUS-INFINITY/>", "<NOT-A-NUMBER/>"
};
#define	NVALUES	(sizeof(values) / sizeof(values[0]))

static int
accepted(const asn_TYPE_descriptor_t *td, const char *xml) {
	void *st = NULL;
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	asn_dec_rval_t rv;
	int ret;

	rv = xer_decode(0, td, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	ret = asn_check_constraints(td, st, errbuf, &errlen);
	ASN_STRUCT_FREE(*td, st);
	return ret == 0;
}

/* `expect` has a 1 for each value of values[] that is in the type */
static void
check(const asn_TYPE_descriptor_t *td, const char *expect) {
	size_t i;

	assert(strlen(expect) == NVALUES);
	for(i = 0; i < NVALUES; i++) {
		char xml[128];
		snprintf(xml, sizeof(xml), "<%s>%s</%s>", td->xml_tag, values[i],
			td->xml_tag);
		if(accepted(td, xml) != (expect[i] == '1')) {
			fprintf(stderr, "%s: %s must be %s\n", td->name, values[i],
				expect[i] == '1' ? "accepted" : "refused");
			assert(!"constraint check");
		}
	}
}

int
main(void) {
	/*                 -inf -5 -.5 -0 0 .5 1.5 2 5 10 20 inf nan */
	check(&asn_DEF_Closed,     "0000111111100");
	check(&asn_DEF_OpenLow,    "0000011111000");
	check(&asn_DEF_OpenHigh,   "0000111110000");
	check(&asn_DEF_BelowZero,  "0111000000000");
	check(&asn_DEF_UpToZero,   "0011100000000");
	check(&asn_DEF_FromZero,   "0000111111111");
	check(&asn_DEF_Negative,   "1111000000000");
	check(&asn_DEF_Gap,        "0000110110000");
	check(&asn_DEF_Singles,    "0000100010000");
	check(&asn_DEF_Except,     "0000111101000");
	check(&asn_DEF_AllButZero, "1111011111111");
	check(&asn_DEF_Serial,     "0000111110000");
	check(&asn_DEF_FromRef,    "0000111111000");
	check(&asn_DEF_ToRef,      "0111100000000");
	check(&asn_DEF_Extensible, "1111111111111");
	check(&asn_DEF_Contained,  "0000111111100");
	check(&asn_DEF_Float,      "0000011111000");

	assert(accepted(&asn_DEF_Members,
		"<Members><m>0</m><l><REAL>5</REAL></l></Members>"));
	assert(!accepted(&asn_DEF_Members,
		"<Members><m>-0</m><l/></Members>"));
	assert(!accepted(&asn_DEF_Members,
		"<Members><l><REAL>0</REAL></l></Members>"));

	return 0;
}
