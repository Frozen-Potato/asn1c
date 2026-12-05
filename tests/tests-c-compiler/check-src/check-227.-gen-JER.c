/*
 * UTCTime and GeneralizedTime (see 227-time-strict-OK.asn1):
 *
 * - the constraint check refuses minutes 60 to 99, a day that the month does
 *   not have (leap years included), a time difference with hours above 23 or
 *   minutes above 59, and for UTCTime seconds 60 (X.680 47.3 b) 2));
 * - it accepts the instant 1969-12-31 23:59:59 UTC (time_t -1) and the
 *   encoders and asn_GT2time() keep errno as the caller set it;
 * - GeneralizedTime_compare() compares fractions of a second exactly;
 * - canonical XER writes the converted form (X.693 9.10, 9.11): Z, seconds
 *   present, no trailing zeros of the fraction, "." as the decimal sign.
 *   Basic XER and JER write the string as stored.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <time.h>

#include <asn_application.h>
#include <TGen.h>
#include <TUtc.h>

static OCTET_STRING_t *
mk(const asn_TYPE_descriptor_t *td, const char *s) {
	return OCTET_STRING_new_fromBuf(td, s, (int)strlen(s));
}

static void
expect(const asn_TYPE_descriptor_t *td, const char *s, int ok) {
	char err[200];
	size_t errlen = sizeof(err);
	OCTET_STRING_t *os = mk(td, s);
	int r;
	assert(os);
	r = asn_check_constraints(td, os, err, &errlen);
	if(ok ? (r != 0) : (r == 0)) {
		fprintf(stderr, "%s \"%s\": expected %s, got %d\n", td->name, s,
			ok ? "accepted" : "refused", r);
		exit(1);
	}
	ASN_STRUCT_FREE(*td, os);
}

static void
enc(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
    const char *s, const char *want) {
	OCTET_STRING_t *os = mk(td, s);
	asn_encode_to_new_buffer_result_t er;
	size_t wlen = strlen(want);
	assert(os);
	er = asn_encode_to_new_buffer(0, syn, td, os);
	if(er.result.encoded < 0 || (size_t)er.result.encoded != wlen
	   || memcmp(er.buffer, want, wlen) != 0) {
		fprintf(stderr, "%s encode \"%s\" (%d): %ld bytes: \"%.*s\", "
			"wanted \"%s\"\n", td->name, s, (int)syn,
			(long)er.result.encoded,
			er.result.encoded > 0 ? (int)er.result.encoded : 0,
			er.buffer ? (const char *)er.buffer : "", want);
		exit(1);
	}
	free(er.buffer);
	ASN_STRUCT_FREE(*td, os);
}

static void
refuse_enc(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
           const char *s) {
	OCTET_STRING_t *os = mk(td, s);
	asn_encode_to_new_buffer_result_t er;
	assert(os);
	er = asn_encode_to_new_buffer(0, syn, td, os);
	if(er.result.encoded >= 0) {
		fprintf(stderr, "%s encode \"%s\" (%d): not refused\n",
			td->name, s, (int)syn);
		exit(1);
	}
	free(er.buffer);
	ASN_STRUCT_FREE(*td, os);
}

static void
cmp(const asn_TYPE_descriptor_t *td, const char *a, const char *b, int want) {
	OCTET_STRING_t *x = mk(td, a), *y = mk(td, b);
	int r, r2;
	assert(x && y);
	r = td->op->compare_struct(td, x, y);
	r2 = td->op->compare_struct(td, y, x);
	if(r != want || r2 != -want) {
		fprintf(stderr, "compare \"%s\" \"%s\": %d (%d), wanted %d\n",
			a, b, r, r2, want);
		exit(1);
	}
	ASN_STRUCT_FREE(*td, x);
	ASN_STRUCT_FREE(*td, y);
}

int
main(void) {
	static const char *const gt_ok[] = {
		"20250102030405Z", "20240229000000Z", "20000229000000Z",
		"20250228235959Z", "20251231235959Z", "20250430000000Z",
		"20250102030459Z", "202501020359Z", "20250102235960Z",
		"20250102030405+2359", "20250102030405-2359",
		"20250102030405+0059", "20250102030405+23", "20250102030405-00",
		"19691231235959Z", "19691231235959.5Z", "19691231235959+0000",
		"2025010203.9999Z", "202501020359.5Z"
	};
	static const char *const gt_bad[] = {
		"20250102036000Z", "20250102039900Z", "202501020360Z",
		"202501020399Z", "20250102030461Z", "20250102030499Z",
		"20250102036000", "202501020360", "20250102030405.5+0060",
		"20250231000000Z", "20230229000000Z", "19000229000000Z",
		"21000229000000Z", "20250431000000Z", "20250631000000Z",
		"20250931000000Z", "20251131000000Z", "20250132000000Z",
		"20250100000000Z", "20250001000000Z", "20251301000000Z",
		"20250230", "2025023100",
		"20250102030405+2400", "20250102030405+2500",
		"20250102030405+9959", "20250102030405+0160",
		"20250102030405-0199", "20250102030405-2360",
		"20250102030405+24", "20250102030405-99",
		"20250102240000Z", "2025010224Z", "202501022400Z"
	};
	static const char *const ut_ok[] = {
		"250102030405Z", "2501020304Z", "240229000000Z", "000229000000Z",
		"250102030459Z", "250102030405+2359", "250102030405-0059",
		"691231235959Z", "6912312359Z", "250102030405-0000"
	};
	static const char *const ut_bad[] = {
		"250102030460Z", "250102030499Z", "250102030461+0100",
		"2501020360Z", "2501020399Z", "250102036000Z",
		"250231000000Z", "230229000000Z", "010229000000Z",
		"250431000000Z", "250132000000Z", "250102240000Z",
		"250102030405+2400", "250102030405+0160", "250102030405-9999",
		"2501020304+2400"
	};
	size_t i;
	OCTET_STRING_t *os;
	struct tm tm;
	time_t t;
	int fv = -1, fd = -1;

	for(i = 0; i < sizeof(gt_ok) / sizeof(gt_ok[0]); i++)
		expect(&asn_DEF_TGen, gt_ok[i], 1);
	for(i = 0; i < sizeof(gt_bad) / sizeof(gt_bad[0]); i++)
		expect(&asn_DEF_TGen, gt_bad[i], 0);
	for(i = 0; i < sizeof(ut_ok) / sizeof(ut_ok[0]); i++)
		expect(&asn_DEF_TUtc, ut_ok[i], 1);
	for(i = 0; i < sizeof(ut_bad) / sizeof(ut_bad[0]); i++)
		expect(&asn_DEF_TUtc, ut_bad[i], 0);

	/* The instant -1: not an error, errno is left as it was */
	os = mk(&asn_DEF_TGen, "19691231235959Z");
	errno = EPERM;
	t = asn_GT2time_frac(os, &fv, &fd, &tm, 1);
	assert(t == (time_t)-1 && errno == EPERM);
	assert(tm.tm_year == 69 && tm.tm_mon == 11 && tm.tm_mday == 31);
	assert(tm.tm_hour == 23 && tm.tm_min == 59 && tm.tm_sec == 59);
	assert(fv == 0 && fd == 0);
	ASN_STRUCT_FREE(asn_DEF_TGen, os);
	os = mk(&asn_DEF_TUtc, "691231235959Z");
	errno = EPERM;
	t = asn_UT2time(os, &tm, 1);
	assert(t == (time_t)-1 && errno == EPERM);
	assert(tm.tm_year == 69 && tm.tm_sec == 59);
	ASN_STRUCT_FREE(asn_DEF_TUtc, os);
	/* and an error is still an error */
	os = mk(&asn_DEF_TGen, "19691231236059Z");
	errno = EPERM;
	t = asn_GT2time_frac(os, &fv, &fd, &tm, 1);
	assert(t == (time_t)-1 && errno != EPERM);
	ASN_STRUCT_FREE(asn_DEF_TGen, os);
	enc(&asn_DEF_TGen, ATS_DER, "19691231235959Z",
	    "\x18\x0f" "19691231235959Z");
	enc(&asn_DEF_TUtc, ATS_DER, "691231235959Z", "\x17\x0d" "691231235959Z");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "19691231235959+0000",
	    "<TGen>19691231235959Z</TGen>");

	/* GeneralizedTime_compare: fractions are compared as numbers */
	cmp(&asn_DEF_TGen, "20250102030405.5Z", "20250102030405.50Z", 0);
	cmp(&asn_DEF_TGen, "20250102030405.5Z", "20250102030405,500Z", 0);
	cmp(&asn_DEF_TGen, "20250102030405Z", "20250102030405.0Z", 0);
	cmp(&asn_DEF_TGen, "20250102030405Z", "20250102030405.000Z", 0);
	cmp(&asn_DEF_TGen, "20250102030405.0Z", "20250102030405.00Z", 0);
	cmp(&asn_DEF_TGen, "20250102030405.5Z", "20250102020405.50-0100", 0);
	cmp(&asn_DEF_TGen, "20250102030405Z", "20250102030405.1Z", -1);
	cmp(&asn_DEF_TGen, "20250102030405.5Z", "20250102030405.25Z", 1);
	cmp(&asn_DEF_TGen, "20250102030405.05Z", "20250102030405.5Z", -1);
	cmp(&asn_DEF_TGen, "20250102030405.05Z", "20250102030405.1Z", -1);
	cmp(&asn_DEF_TGen, "20250102030405.4Z", "20250102030405.35Z", 1);
	cmp(&asn_DEF_TGen, "20250102030405.123Z", "20250102030405.12Z", 1);
	cmp(&asn_DEF_TGen, "20250102030405.12Z", "20250102030405.1201Z", -1);
	cmp(&asn_DEF_TGen, "20250102030405.999999999Z",
	    "20250102030405.1Z", 1);
	cmp(&asn_DEF_TGen, "20250102030405.1Z",
	    "20250102030405.000000000000000000001Z", 1);
	cmp(&asn_DEF_TGen, "20250102030405.5Z",
	    "20250102030405.0000000000000001Z", 1);
	cmp(&asn_DEF_TGen, "20250102030405.5Z", "20250102030406Z", -1);
	cmp(&asn_DEF_TGen, "19691231235959Z", "19691231235959.5Z", -1);
	cmp(&asn_DEF_TGen, "19691231235959Z", "19691231235959.00Z", 0);
	/* the minute and hour fractions of 46.3 a) 3) too */
	cmp(&asn_DEF_TGen, "202501020304.5Z", "20250102030430Z", 0);
	cmp(&asn_DEF_TGen, "2025010203.5Z", "20250102033000.0Z", 0);

	/* Canonical XER: X.693 9.10.1 to 9.10.5 */
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102030405Z",
	    "<TGen>20250102030405Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102030405.50Z",
	    "<TGen>20250102030405.5Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102030405.000Z",
	    "<TGen>20250102030405Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102030405,5Z",
	    "<TGen>20250102030405.5Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102030405.26000Z",
	    "<TGen>20250102030405.26Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "2025010203Z",
	    "<TGen>20250102030000Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "202501020304Z",
	    "<TGen>20250102030400Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102030405+0100",
	    "<TGen>20250102020405Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102030405.5-0530",
	    "<TGen>20250102083405.5Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "2025010203.5+0100",
	    "<TGen>20250102023000Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "202501020304,25Z",
	    "<TGen>20250102030415Z</TGen>");
	/* midnight is YYYYMMDD000000Z, the day after the midnight */
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102000000Z",
	    "<TGen>20250102000000Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250102000000+0100",
	    "<TGen>20250101230000Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250101230000-0100",
	    "<TGen>20250102000000Z</TGen>");
	enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "2025010100Z",
	    "<TGen>20250101000000Z</TGen>");
	refuse_enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250101240000Z");
	refuse_enc(&asn_DEF_TGen, ATS_CANONICAL_XER, "20250231000000Z");
	/* Basic XER and JER: as stored */
	enc(&asn_DEF_TGen, ATS_BASIC_XER, "20250102030405.50+0100",
	    "<TGen>20250102030405.50+0100</TGen>\n");
	enc(&asn_DEF_TGen, ATS_JER_MINIFIED, "20250102030405.50+0100",
	    "\"20250102030405.50+0100\"");
	refuse_enc(&asn_DEF_TGen, ATS_JER_MINIFIED, "20250102036000Z");
	refuse_enc(&asn_DEF_TGen, ATS_DER, "20250231000000Z");

	/* UTCTime: X.693 9.11 */
	enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "250102030405Z",
	    "<TUtc>250102030405Z</TUtc>");
	enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "2501020304Z",
	    "<TUtc>250102030400Z</TUtc>");
	enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "2501020304+0100",
	    "<TUtc>250102020400Z</TUtc>");
	enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "250102030405-0530",
	    "<TUtc>250102083405Z</TUtc>");
	enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "250102000000+0100",
	    "<TUtc>250101230000Z</TUtc>");
	enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "250101230000-0100",
	    "<TUtc>250102000000Z</TUtc>");
	enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "691231235959Z",
	    "<TUtc>691231235959Z</TUtc>");
	enc(&asn_DEF_TUtc, ATS_BASIC_XER, "2501020304+0100",
	    "<TUtc>2501020304+0100</TUtc>\n");
	enc(&asn_DEF_TUtc, ATS_JER_MINIFIED, "2501020304+0100",
	    "\"2501020304+0100\"");
	/* a UTC year out of 1950..2049 cannot be written (as DER) */
	refuse_enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "4912312330-0100");
	refuse_enc(&asn_DEF_TUtc, ATS_DER, "4912312330-0100");
	refuse_enc(&asn_DEF_TUtc, ATS_CANONICAL_XER, "250102030460Z");
	refuse_enc(&asn_DEF_TUtc, ATS_JER_MINIFIED, "250231000000Z");
	return 0;
}
