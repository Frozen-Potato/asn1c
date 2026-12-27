/*
 * KNOWN-ISSUES row 815: a type taken from a class field with WITH COMPONENTS
 * accepts the same values as a type reference with it (X.680 51.8): those of
 * the subtype, extension additions of the type and values of an extensible
 * constraint. A component listed in a full specification with no presence
 * constraint is PRESENT (51.8.10.3 a).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <DP2296.h>
#include <RP2296.h>
#include <DF2296.h>
#include <RF2296.h>
#include <DE2296.h>
#include <RE2296.h>
#include <DS2296.h>
#include <RS2296.h>
#include <DA2296.h>
#include <RA2296.h>

static void
check(const asn_TYPE_descriptor_t *td, const char *expected) {
	static const char *values[] = {"<x>7</x>", "<x>8</x>", "<x>25</x>",
		"<x>7</x><y><true/></y>", "<x>7</x><z>3</z>", "<x>8</x><z>3</z>"};
	size_t i;

	for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
		char text[200];
		void *st = 0;
		asn_dec_rval_t rv;

		snprintf(text, sizeof(text), "<%s>%s</%s>", td->xml_tag, values[i],
				 td->xml_tag);
		rv = asn_decode(0, ATS_BASIC_XER, td, &st, text, strlen(text));
		assert(rv.code == RC_OK);
		if(!asn_check_constraints(td, st, 0, 0) != (expected[i] == '+')) {
			fprintf(stderr, "%s %s: expected %c\n", td->name, values[i],
					expected[i]);
			assert(0);
		}
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	check(&asn_DEF_DP2296, "+--++-");
	check(&asn_DEF_RP2296, "+--++-");
	check(&asn_DEF_DF2296, "----+-");
	check(&asn_DEF_RF2296, "----+-");
	check(&asn_DEF_DE2296, "++++++");
	check(&asn_DEF_RE2296, "++++++");
	check(&asn_DEF_DS2296, "++++++");
	check(&asn_DEF_RS2296, "++++++");
	check(&asn_DEF_DA2296, "++++++");
	check(&asn_DEF_RA2296, "++++++");
	return 0;
}
