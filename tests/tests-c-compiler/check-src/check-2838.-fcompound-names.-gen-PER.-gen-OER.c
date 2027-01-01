/*
 * 2838: single values of UTCTime and GeneralizedTime (X.680 51.2) are checked
 * as abstract values; a local time is not the time with "Z" (X.680 46).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Utc.h>
#include <Local.h>
#include <Both.h>
#include <ByName.h>
#include <Except.h>
#include <Narrower.h>
#include <Extended.h>
#include <Column.h>
#include <Record.h>
#include <InnerLocal.h>
#include <InnerExcept.h>
#include <Whole.h>
#include <NotWhole.h>
#include <Present.h>
#include <Each.h>
#include <Keyed.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *text;
	int valid;
} cases[] = {
	{&asn_DEF_Utc, "270101000000Z", 1},
	{&asn_DEF_Utc, "2701010000Z", 1},
	{&asn_DEF_Utc, "270101010000+0100", 1},
	{&asn_DEF_Utc, "280101000000Z", 1},
	{&asn_DEF_Utc, "270101000001Z", 0},
	{&asn_DEF_Local, "20270101000000", 1},
	{&asn_DEF_Local, "20270101000000.0", 1},
	{&asn_DEF_Both, "20270101000000Z", 1},
	{&asn_DEF_Both, "20270101010000+0100", 1},
	{&asn_DEF_Both, "20270101120000.50", 1},
	{&asn_DEF_Both, "20270101000000", 0},
	{&asn_DEF_ByName, "20270101120000.50Z", 1},
	{&asn_DEF_ByName, "20270101120000Z", 0},
	{&asn_DEF_Except, "202701010000Z", 0},
	{&asn_DEF_Except, "20270101000000", 1},
	{&asn_DEF_Except, "20270101000001Z", 1},
	{&asn_DEF_Narrower, "280101000000Z", 1},
	{&asn_DEF_Narrower, "270101000000Z", 0},
	{&asn_DEF_Extended, "270101000001Z", 1},
	{&asn_DEF_Column, "270101000000Z", 1},
	{&asn_DEF_Column, "271231230000Z", 1},
	{&asn_DEF_Column, "280101000000Z", 0},
};

/* WITH COMPONENTS { z (...) }: XER of the component z, and the results */
static const struct {
	const char *text;
	int local;	/* valid InnerLocal */
	int except;	/* valid InnerExcept */
} inner[] = {
	{"20270101000000", 1, 0},
	{"20270101000000Z", -1, 1},
	{"20270101000001", 0, 1},
};

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *body;
	int valid;
} whole[] = {
	{&asn_DEF_Present, "<a>270101000000Z</a><b>1</b>", 1},
	{&asn_DEF_Present, "<a>270101000001Z</a><b>1</b>", 0},
	{&asn_DEF_Present, "<b>1</b>", 0},
	{&asn_DEF_Each, "<UTCTime>2701010000Z</UTCTime>", 1},
	{&asn_DEF_Each, "<UTCTime>280101000000Z</UTCTime>", 0},
	{&asn_DEF_Whole, "<z>20270101000000</z>", 1},
	{&asn_DEF_Whole, "<z>20280101000000</z>", 0},
	{&asn_DEF_NotWhole, "<z>20270101000000</z>", 1},
	{&asn_DEF_NotWhole, "<z>20270101000000Z</z>", 1},
	/* the identifiers of an object set (X.682 10.19 a) */
	{&asn_DEF_Keyed, "<i>20270101000000Z</i>", 1},
	/* -1: on a machine on UTC it selects the identifier with "Z" */
	{&asn_DEF_Keyed, "<i>20270101000000</i>", -1},
	{&asn_DEF_Keyed, "<i>20280101000000</i>", 1},
	{&asn_DEF_Keyed, "<i>20280101000000Z</i>", 0},
};

static void
body_check(const asn_TYPE_descriptor_t *td, const char *body, int valid) {
	char xer[128];
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	void *st = 0;
	asn_dec_rval_t rv;

	snprintf(xer, sizeof(xer), "<%s>%s</%s>", td->xml_tag, body,
		td->xml_tag);
	rv = xer_decode(0, td, &st, xer, strlen(xer));
	assert(rv.code == RC_OK);
	if((asn_check_constraints(td, st, errbuf, &errlen) == 0) != valid
	   && valid >= 0) {
		fprintf(stderr, "%s %s\n", td->name, body);
		assert(!"wrong result");
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
inner_check(const asn_TYPE_descriptor_t *td, const char *text, int valid) {
	char xer[128];
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	void *st = 0;
	asn_dec_rval_t rv;

	snprintf(xer, sizeof(xer), "<%s><z>%s</z></%s>", td->xml_tag, text,
		td->xml_tag);
	rv = xer_decode(0, td, &st, xer, strlen(xer));
	assert(rv.code == RC_OK);
	/* -1: depends on the time zone of the machine (check-2838.sh) */
	assert(valid < 0
		|| (asn_check_constraints(td, st, errbuf, &errlen) == 0) == valid);
	ASN_STRUCT_FREE(*td, st);
}

static void
filled(const asn_TYPE_descriptor_t *td) {
	int i;

	for(i = 0; i < 100; i++) {
		void *st = 0;
		char errbuf[128];
		size_t errlen = sizeof(errbuf);
		assert(asn_random_fill(td, &st, 128) == 0);
		assert(asn_check_constraints(td, st, errbuf, &errlen) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main() {
	size_t i;

	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		const asn_TYPE_descriptor_t *td = cases[i].td;
		void *st = 0;
		char errbuf[128];
		size_t errlen = sizeof(errbuf);
		int ret;

		st = OCTET_STRING_new_fromBuf(td, cases[i].text, -1);
		assert(st);
		ret = asn_check_constraints(td, st, errbuf, &errlen);
		if((ret == 0) != cases[i].valid) {
			fprintf(stderr, "%s \"%s\": %s\n", td->name,
				cases[i].text, ret ? errbuf : "not refused");
			assert(!"wrong result");
		}
		ASN_STRUCT_FREE(*td, st);
	}

	for(i = 0; i < sizeof(inner) / sizeof(inner[0]); i++) {
		inner_check(&asn_DEF_InnerLocal, inner[i].text, inner[i].local);
		inner_check(&asn_DEF_InnerExcept, inner[i].text, inner[i].except);
	}

	for(i = 0; i < sizeof(whole) / sizeof(whole[0]); i++)
		body_check(whole[i].td, whole[i].body, whole[i].valid);

	filled(&asn_DEF_Present);
	filled(&asn_DEF_InnerLocal);
	filled(&asn_DEF_InnerExcept);
	filled(&asn_DEF_Utc);
	filled(&asn_DEF_Local);
	filled(&asn_DEF_Both);
	filled(&asn_DEF_ByName);
	filled(&asn_DEF_Except);
	filled(&asn_DEF_Narrower);
	filled(&asn_DEF_Column);
	filled(&asn_DEF_Record);

	return 0;
}
