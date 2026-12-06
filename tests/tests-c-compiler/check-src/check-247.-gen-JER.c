/*
 * The XER decoder of INTEGER reads X.680 19.9 XMLSignedNumber: "number" or
 * "-" "number". A "number" has no leading zero unless it is the single digit 0
 * (12.8), and "-" is not used with zero (19.13). A "+" sign, a hexadecimal
 * form ("1a", "0x1A", "1a:2b") and other text are refused (X.693 8.3.6,
 * 10.2.6 a). White-space around the number stays accepted (X.693 8.1.4).
 * The JER decoder reads a JSON integer (X.697 21). INTEGER_t and native
 * integer types alike. See 247-xer-integer-strict-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <INTEGER.h>
#include <Wide.h>
#include <Small.h>
#include <Named.h>
#include <Enu.h>

static int failures;

static asn_dec_rval_t
dec_text(const asn_TYPE_descriptor_t *td, void **st, enum asn_transfer_syntax ats,
         const char *name, const char *body) {
	char buf[300];
	int n;
	if(ats == ATS_JER)
		n = snprintf(buf, sizeof(buf), "%s", body);
	else
		n = snprintf(buf, sizeof(buf), "<%s>%s</%s>", name, body, name);
	assert(n >= 0 && (size_t)n < sizeof(buf));
	return asn_decode(0, ats, td, st, buf, (size_t)n);
}

static int
accepts(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
        const char *name, const char *body, void **out) {
	void *st = 0;
	asn_dec_rval_t rv = dec_text(td, &st, ats, name, body);
	if(rv.code == RC_OK && out) {
		*out = st;
		return 1;
	}
	if(st) ASN_STRUCT_FREE(*td, st);
	return rv.code == RC_OK;
}

static void
want_refused(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
             const char *name, const char *body) {
	if(accepts(td, ats, name, body, 0)) {
		fprintf(stderr, "FAIL: %s syntax %d accepted \"%s\"\n", name,
			(int)ats, body);
		failures++;
	}
}

static void
want_accepted(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
              const char *name, const char *body) {
	if(!accepts(td, ats, name, body, 0)) {
		fprintf(stderr, "FAIL: %s syntax %d refused \"%s\"\n", name,
			(int)ats, body);
		failures++;
	}
}

int
main(void) {
	static const enum asn_transfer_syntax xer[] = {
		ATS_BASIC_XER, ATS_CANONICAL_XER
	};
	static const char *const good[] = {
		"0", "-1", "1", "10", "123", "-123", "100", "9223372036854775807",
		"-9223372036854775808"
	};
	static const char *const xer_good_ws[] = { " 5", "5 ", "\n\t5\r\n" };
	static const char *const bad[] = {
		"+1", "+0", "+", "1a", "A", "0x1A", "0X1a", "1a:2b", "12:34", "01",
		"00", "-01", "-0", "-00", "", " ", "-", "1 2", "- 1", "1.0", "1e2",
		"0x", "--1", "1-", "ff", "+ 1"
	};
	static const char *const jer_bad[] = {
		"+1", "1a", "0x1A", "01", "00", "-01", "", " ", "-", "1 2", "- 1",
		"1.0", "1e2", "ff", "+ 1"
	};
	size_t i, k;

	for(k = 0; k < 2; k++) {
		for(i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
			want_accepted(&asn_DEF_Wide, xer[k], "Wide", good[i]);
			want_accepted(&asn_DEF_Named, xer[k], "Named", good[i]);
		}
		for(i = 0; i < sizeof(xer_good_ws) / sizeof(xer_good_ws[0]); i++)
			want_accepted(&asn_DEF_Wide, xer[k], "Wide", xer_good_ws[i]);
		want_accepted(&asn_DEF_INTEGER, xer[k], "INTEGER",
			"123456789012345678901234567890");
		want_accepted(&asn_DEF_INTEGER, xer[k], "INTEGER",
			"-123456789012345678901234567890");
		want_accepted(&asn_DEF_Small, xer[k], "Small", "-100");
		want_accepted(&asn_DEF_Small, xer[k], "Small", "100");
		want_accepted(&asn_DEF_Small, xer[k], "Small", "0");
		want_accepted(&asn_DEF_Small, xer[k], "Small", "-1");
		/*
		 * ENUMERATED shares the body decoder: the identifier form is
		 * read, a number is read as before and gets the same checks.
		 */
		want_accepted(&asn_DEF_Enu, xer[k], "Enu", "<b/>");
		want_accepted(&asn_DEF_Enu, xer[k], "Enu", "<a/>");
		want_refused(&asn_DEF_Enu, xer[k], "Enu", "<nosuch/>");
		want_accepted(&asn_DEF_Enu, xer[k], "Enu", "5");
		want_refused(&asn_DEF_Enu, xer[k], "Enu", "+5");
		want_refused(&asn_DEF_Enu, xer[k], "Enu", "05");
		want_refused(&asn_DEF_Enu, xer[k], "Enu", "0x5");
		want_refused(&asn_DEF_Enu, xer[k], "Enu", "-0");

		for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
			want_refused(&asn_DEF_INTEGER, xer[k], "INTEGER", bad[i]);
			want_refused(&asn_DEF_Wide, xer[k], "Wide", bad[i]);
			want_refused(&asn_DEF_Small, xer[k], "Small", bad[i]);
			want_refused(&asn_DEF_Named, xer[k], "Named", bad[i]);
		}
		want_refused(&asn_DEF_INTEGER, xer[k], "INTEGER", "+123456789012345678901234567890");
		want_refused(&asn_DEF_INTEGER, xer[k], "INTEGER", "0123456789012345678901234567890");
		want_refused(&asn_DEF_INTEGER, xer[k], "INTEGER", "-0123456789012345678901234567890");
	}

	/* The decoded values are right */
	{
		void *st = 0;
		intmax_t v = 0;
		assert(accepts(&asn_DEF_Small, ATS_BASIC_XER, "Small", " -42 ", &st));
		assert(*(asn_int_t *)st == -42);
		ASN_STRUCT_FREE(asn_DEF_Small, st);
		st = 0;
		assert(accepts(&asn_DEF_INTEGER, ATS_BASIC_XER, "INTEGER", "-7", &st));
		assert(asn_INTEGER2imax((INTEGER_t *)st, &v) == 0 && v == -7);
		ASN_STRUCT_FREE(asn_DEF_INTEGER, st);
		st = 0;
		assert(accepts(&asn_DEF_Wide, ATS_BASIC_XER, "Wide", "0", &st));
		assert(*(asn_int_t *)st == 0);
		ASN_STRUCT_FREE(asn_DEF_Wide, st);
	}

	/* JER */
	for(i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
		want_accepted(&asn_DEF_Wide, ATS_JER, "Wide", good[i]);
		want_accepted(&asn_DEF_Named, ATS_JER, "Named", good[i]);
	}
	want_accepted(&asn_DEF_INTEGER, ATS_JER, "INTEGER",
		"123456789012345678901234567890");
	want_accepted(&asn_DEF_Small, ATS_JER, "Small", "-100");
	for(i = 0; i < sizeof(jer_bad) / sizeof(jer_bad[0]); i++) {
		want_refused(&asn_DEF_INTEGER, ATS_JER, "INTEGER", jer_bad[i]);
		want_refused(&asn_DEF_Wide, ATS_JER, "Wide", jer_bad[i]);
		want_refused(&asn_DEF_Small, ATS_JER, "Small", jer_bad[i]);
		want_refused(&asn_DEF_Named, ATS_JER, "Named", jer_bad[i]);
	}

	if(failures) {
		fprintf(stderr, "check-247: %d failure(s)\n", failures);
		return 1;
	}
	printf("check-247: PASS\n");
	return 0;
}
