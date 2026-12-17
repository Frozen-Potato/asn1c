#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <CENTURY.h>
#include <ANY-CENTURY.h>
#include <YEAR.h>
#include <ANY-YEAR.h>
#include <YEAR-MONTH.h>
#include <ANY-YEAR-MONTH.h>
#include <YEAR-MONTH-DAY.h>
#include <ANY-YEAR-MONTH-DAY.h>
#include <YEAR-WEEK.h>
#include <ANY-YEAR-WEEK.h>
#include <YEAR-WEEK-DAY.h>
#include <ANY-YEAR-WEEK-DAY.h>
#include <HOURS.h>
#include <HOURS-UTC.h>
#include <HOURS-AND-DIFF.h>
#include <MINUTES.h>
#include <MINUTES-UTC.h>
#include <MINUTES-AND-DIFF.h>
#include <SECONDS.h>
#include <SECONDS-UTC.h>
#include <SECONDS-AND-DIFF.h>
#include <HOURS-AND-FRACTION.h>
#include <HOURS-UTC-AND-FRACTION.h>
#include <HOURS-AND-DIFF-AND-FRACTION.h>
#include <MINUTES-AND-FRACTION.h>
#include <MINUTES-UTC-AND-FRACTION.h>
#include <MINUTES-AND-DIFF-AND-FRACTION.h>
#include <SECONDS-AND-FRACTION.h>
#include <SECONDS-UTC-AND-FRACTION.h>
#include <SECONDS-AND-DIFF-AND-FRACTION.h>
#include <START-END-DATE-INTERVAL.h>
#include <START-END-TIME-INTERVAL.h>
#include <START-END-DATE-TIME-INTERVAL.h>
#include <START-DATE-DURATION-INTERVAL.h>
#include <START-TIME-DURATION-INTERVAL.h>
#include <START-DATE-TIME-DURATION-INTERVAL.h>
#include <DURATION-END-DATE-INTERVAL.h>
#include <DURATION-END-TIME-INTERVAL.h>
#include <DURATION-END-DATE-TIME-INTERVAL.h>
#include <REC-START-END-DATE-INTERVAL.h>
#include <REC-START-END-TIME-INTERVAL.h>
#include <REC-START-END-DATE-TIME-INTERVAL.h>
#include <REC-DURATION-INTERVAL.h>
#include <REC-START-DATE-DURATION-INTERVAL.h>
#include <REC-START-TIME-DURATION-INTERVAL.h>
#include <REC-START-DATE-TIME-DURATION-INTERVAL.h>
#include <REC-DURATION-END-DATE-INTERVAL.h>
#include <REC-DURATION-END-TIME-INTERVAL.h>
#include <REC-DURATION-END-DATE-TIME-INTERVAL.h>
#include <CENTURY-SUBSET.h>
#include <ANY-CENTURY-SUBSET.h>
#include <YEAR-SUBSET.h>
#include <ANY-YEAR-SUBSET.h>
#include <YEAR-MONTH-SUBSET.h>
#include <ANY-YEAR-MONTH-SUBSET.h>
#include <YEAR-MONTH-DAY-SUBSET.h>
#include <ANY-YEAR-MONTH-DAY-SUBSET.h>
#include <YEAR-WEEK-SUBSET.h>
#include <ANY-YEAR-WEEK-SUBSET.h>
#include <YEAR-WEEK-DAY-SUBSET.h>
#include <ANY-YEAR-WEEK-DAY-SUBSET.h>
#include <HOURS-SUBSET.h>
#include <HOURS-UTC-SUBSET.h>
#include <HOURS-AND-DIFF-SUBSET.h>
#include <MINUTES-SUBSET.h>
#include <MINUTES-UTC-SUBSET.h>
#include <MINUTES-AND-DIFF-SUBSET.h>
#include <SECONDS-SUBSET.h>
#include <SECONDS-UTC-SUBSET.h>
#include <SECONDS-AND-DIFF-SUBSET.h>
#include <HOURS-AND-FRACTION-SUBSET.h>
#include <HOURS-UTC-AND-FRACTION-SUBSET.h>
#include <HOURS-AND-DIFF-AND-FRACTION-SUBSET.h>
#include <MINUTES-AND-FRACTION-SUBSET.h>
#include <MINUTES-UTC-AND-FRACTION-SUBSET.h>
#include <MINUTES-AND-DIFF-AND-FRACTION-SUBSET.h>
#include <SECONDS-AND-FRACTION-SUBSET.h>
#include <SECONDS-UTC-AND-FRACTION-SUBSET.h>
#include <SECONDS-AND-DIFF-AND-FRACTION-SUBSET.h>
#include <APPLICATION-DATE-TIME.h>
#include <Together.h>
#include <Plain.h>

/* The 79 types of X.680 Annex B in every codec of the compiler */

struct one { const asn_TYPE_descriptor_t *td; const char *name, *value; };
static const struct one all[] = {
	{ &asn_DEF_CENTURY, "CENTURY", "19C" },
	{ &asn_DEF_ANY_CENTURY, "ANY-CENTURY", "-05C" },
	{ &asn_DEF_YEAR, "YEAR", "1985" },
	{ &asn_DEF_ANY_YEAR, "ANY-YEAR", "-0044" },
	{ &asn_DEF_YEAR_MONTH, "YEAR-MONTH", "1985-04" },
	{ &asn_DEF_ANY_YEAR_MONTH, "ANY-YEAR-MONTH", "-0044-03" },
	{ &asn_DEF_YEAR_MONTH_DAY, "YEAR-MONTH-DAY", "1985-04-12" },
	{ &asn_DEF_ANY_YEAR_MONTH_DAY, "ANY-YEAR-MONTH-DAY", "-0044-03-15" },
	{ &asn_DEF_YEAR_WEEK, "YEAR-WEEK", "2010-W15" },
	{ &asn_DEF_ANY_YEAR_WEEK, "ANY-YEAR-WEEK", "-0044-W11" },
	{ &asn_DEF_YEAR_WEEK_DAY, "YEAR-WEEK-DAY", "2026-W53-7" },
	{ &asn_DEF_ANY_YEAR_WEEK_DAY, "ANY-YEAR-WEEK-DAY", "-0044-W11-2" },
	{ &asn_DEF_HOURS, "HOURS", "10" },
	{ &asn_DEF_HOURS_UTC, "HOURS-UTC", "10Z" },
	{ &asn_DEF_HOURS_AND_DIFF, "HOURS-AND-DIFF", "10+01" },
	{ &asn_DEF_MINUTES, "MINUTES", "10:15" },
	{ &asn_DEF_MINUTES_UTC, "MINUTES-UTC", "10:15Z" },
	{ &asn_DEF_MINUTES_AND_DIFF, "MINUTES-AND-DIFF", "10:15-05:30" },
	{ &asn_DEF_SECONDS, "SECONDS", "15:27:46" },
	{ &asn_DEF_SECONDS_UTC, "SECONDS-UTC", "15:27:46Z" },
	{ &asn_DEF_SECONDS_AND_DIFF, "SECONDS-AND-DIFF", "15:27:46+01" },
	{ &asn_DEF_HOURS_AND_FRACTION, "HOURS-AND-FRACTION", "10.250" },
	{ &asn_DEF_HOURS_UTC_AND_FRACTION, "HOURS-UTC-AND-FRACTION", "10.250Z" },
	{ &asn_DEF_HOURS_AND_DIFF_AND_FRACTION, "HOURS-AND-DIFF-AND-FRACTION", "10.250-03:15" },
	{ &asn_DEF_MINUTES_AND_FRACTION, "MINUTES-AND-FRACTION", "10:15.125" },
	{ &asn_DEF_MINUTES_UTC_AND_FRACTION, "MINUTES-UTC-AND-FRACTION", "10:15.125Z" },
	{ &asn_DEF_MINUTES_AND_DIFF_AND_FRACTION, "MINUTES-AND-DIFF-AND-FRACTION", "10:15.125+00:30" },
	{ &asn_DEF_SECONDS_AND_FRACTION, "SECONDS-AND-FRACTION", "10:15:30.999" },
	{ &asn_DEF_SECONDS_UTC_AND_FRACTION, "SECONDS-UTC-AND-FRACTION", "10:15:30.999Z" },
	{ &asn_DEF_SECONDS_AND_DIFF_AND_FRACTION, "SECONDS-AND-DIFF-AND-FRACTION", "10:15:30.001-12" },
	{ &asn_DEF_START_END_DATE_INTERVAL, "START-END-DATE-INTERVAL", "1985-04-12/1985-04-20" },
	{ &asn_DEF_START_END_TIME_INTERVAL, "START-END-TIME-INTERVAL", "15:27:46/16:27:46" },
	{ &asn_DEF_START_END_DATE_TIME_INTERVAL, "START-END-DATE-TIME-INTERVAL", "1985-04-12T15:27:46/1985-04-20T16:27:46" },
	{ &asn_DEF_START_DATE_DURATION_INTERVAL, "START-DATE-DURATION-INTERVAL", "1985-04-12/P2W" },
	{ &asn_DEF_START_TIME_DURATION_INTERVAL, "START-TIME-DURATION-INTERVAL", "15:27:46/P2W" },
	{ &asn_DEF_START_DATE_TIME_DURATION_INTERVAL, "START-DATE-TIME-DURATION-INTERVAL", "1985-04-12T15:27:46/P2W" },
	{ &asn_DEF_DURATION_END_DATE_INTERVAL, "DURATION-END-DATE-INTERVAL", "P40D/1985-04-12" },
	{ &asn_DEF_DURATION_END_TIME_INTERVAL, "DURATION-END-TIME-INTERVAL", "P40D/15:27:46" },
	{ &asn_DEF_DURATION_END_DATE_TIME_INTERVAL, "DURATION-END-DATE-TIME-INTERVAL", "P40D/1985-04-12T15:27:46" },
	{ &asn_DEF_REC_START_END_DATE_INTERVAL, "REC-START-END-DATE-INTERVAL", "R5/1985-04-12/1985-04-20" },
	{ &asn_DEF_REC_START_END_TIME_INTERVAL, "REC-START-END-TIME-INTERVAL", "R5/15:27:46/16:27:46" },
	{ &asn_DEF_REC_START_END_DATE_TIME_INTERVAL, "REC-START-END-DATE-TIME-INTERVAL", "R5/1985-04-12T15:27:46/1985-04-20T16:27:46" },
	{ &asn_DEF_REC_DURATION_INTERVAL, "REC-DURATION-INTERVAL", "R5/P1Y6M" },
	{ &asn_DEF_REC_START_DATE_DURATION_INTERVAL, "REC-START-DATE-DURATION-INTERVAL", "R5/1985-04-12/P2W" },
	{ &asn_DEF_REC_START_TIME_DURATION_INTERVAL, "REC-START-TIME-DURATION-INTERVAL", "R5/15:27:46/P2W" },
	{ &asn_DEF_REC_START_DATE_TIME_DURATION_INTERVAL, "REC-START-DATE-TIME-DURATION-INTERVAL", "R5/1985-04-12T15:27:46/P2W" },
	{ &asn_DEF_REC_DURATION_END_DATE_INTERVAL, "REC-DURATION-END-DATE-INTERVAL", "R5/P40D/1985-04-12" },
	{ &asn_DEF_REC_DURATION_END_TIME_INTERVAL, "REC-DURATION-END-TIME-INTERVAL", "R5/P40D/15:27:46" },
	{ &asn_DEF_REC_DURATION_END_DATE_TIME_INTERVAL, "REC-DURATION-END-DATE-TIME-INTERVAL", "R5/P40D/1985-04-12T15:27:46" },
	{ &asn_DEF_CENTURY_SUBSET, "CENTURY-SUBSET", "19C" },
	{ &asn_DEF_ANY_CENTURY_SUBSET, "ANY-CENTURY-SUBSET", "-05C" },
	{ &asn_DEF_YEAR_SUBSET, "YEAR-SUBSET", "1985" },
	{ &asn_DEF_ANY_YEAR_SUBSET, "ANY-YEAR-SUBSET", "-0044" },
	{ &asn_DEF_YEAR_MONTH_SUBSET, "YEAR-MONTH-SUBSET", "1985-04" },
	{ &asn_DEF_ANY_YEAR_MONTH_SUBSET, "ANY-YEAR-MONTH-SUBSET", "-0044-03" },
	{ &asn_DEF_YEAR_MONTH_DAY_SUBSET, "YEAR-MONTH-DAY-SUBSET", "1985-04-12" },
	{ &asn_DEF_ANY_YEAR_MONTH_DAY_SUBSET, "ANY-YEAR-MONTH-DAY-SUBSET", "-0044-03-15" },
	{ &asn_DEF_YEAR_WEEK_SUBSET, "YEAR-WEEK-SUBSET", "2010-W15" },
	{ &asn_DEF_ANY_YEAR_WEEK_SUBSET, "ANY-YEAR-WEEK-SUBSET", "-0044-W11" },
	{ &asn_DEF_YEAR_WEEK_DAY_SUBSET, "YEAR-WEEK-DAY-SUBSET", "2026-W53-7" },
	{ &asn_DEF_ANY_YEAR_WEEK_DAY_SUBSET, "ANY-YEAR-WEEK-DAY-SUBSET", "-0044-W11-2" },
	{ &asn_DEF_HOURS_SUBSET, "HOURS-SUBSET", "10" },
	{ &asn_DEF_HOURS_UTC_SUBSET, "HOURS-UTC-SUBSET", "10Z" },
	{ &asn_DEF_HOURS_AND_DIFF_SUBSET, "HOURS-AND-DIFF-SUBSET", "10+01" },
	{ &asn_DEF_MINUTES_SUBSET, "MINUTES-SUBSET", "10:15" },
	{ &asn_DEF_MINUTES_UTC_SUBSET, "MINUTES-UTC-SUBSET", "10:15Z" },
	{ &asn_DEF_MINUTES_AND_DIFF_SUBSET, "MINUTES-AND-DIFF-SUBSET", "10:15-05:30" },
	{ &asn_DEF_SECONDS_SUBSET, "SECONDS-SUBSET", "15:27:46" },
	{ &asn_DEF_SECONDS_UTC_SUBSET, "SECONDS-UTC-SUBSET", "15:27:46Z" },
	{ &asn_DEF_SECONDS_AND_DIFF_SUBSET, "SECONDS-AND-DIFF-SUBSET", "15:27:46+01" },
	{ &asn_DEF_HOURS_AND_FRACTION_SUBSET, "HOURS-AND-FRACTION-SUBSET", "10.250" },
	{ &asn_DEF_HOURS_UTC_AND_FRACTION_SUBSET, "HOURS-UTC-AND-FRACTION-SUBSET", "10.250Z" },
	{ &asn_DEF_HOURS_AND_DIFF_AND_FRACTION_SUBSET, "HOURS-AND-DIFF-AND-FRACTION-SUBSET", "10.250-03:15" },
	{ &asn_DEF_MINUTES_AND_FRACTION_SUBSET, "MINUTES-AND-FRACTION-SUBSET", "10:15.125" },
	{ &asn_DEF_MINUTES_UTC_AND_FRACTION_SUBSET, "MINUTES-UTC-AND-FRACTION-SUBSET", "10:15.125Z" },
	{ &asn_DEF_MINUTES_AND_DIFF_AND_FRACTION_SUBSET, "MINUTES-AND-DIFF-AND-FRACTION-SUBSET", "10:15.125+00:30" },
	{ &asn_DEF_SECONDS_AND_FRACTION_SUBSET, "SECONDS-AND-FRACTION-SUBSET", "10:15:30.999" },
	{ &asn_DEF_SECONDS_UTC_AND_FRACTION_SUBSET, "SECONDS-UTC-AND-FRACTION-SUBSET", "10:15:30.999Z" },
	{ &asn_DEF_SECONDS_AND_DIFF_AND_FRACTION_SUBSET, "SECONDS-AND-DIFF-AND-FRACTION-SUBSET", "10:15:30.001-12" },
};

static const enum asn_transfer_syntax syns[] = {ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER};

static void
set(OCTET_STRING_t *s, const char *t) { assert(OCTET_STRING_fromString(s, t) == 0); }

static size_t
enc(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td, const void *p, unsigned char *buf, size_t cap) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, syn, td, p, buf, cap);
	assert(er.encoded >= 0);
	return (size_t)er.encoded;
}

int
main(void) {
	size_t i, k;
	for(i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
		OCTET_STRING_t v;
		memset(&v, 0, sizeof(v));
		set(&v, all[i].value);
		if(asn_check_constraints(all[i].td, &v, 0, 0)) { fprintf(stderr, "%s: %s is not of the type\n", all[i].name, all[i].value); abort(); }
		for(k = 0; k < sizeof(syns) / sizeof(syns[0]); k++) {
			unsigned char buf[1024];
			void *back = 0;
			size_t n = enc(syns[k], all[i].td, &v, buf, sizeof(buf));
			asn_dec_rval_t dr;
			dr = asn_decode(0, syns[k], all[i].td, &back, buf, n);
			if(dr.code != RC_OK) { fprintf(stderr, "%s syntax %d: not decoded (%d)\n", all[i].name, (int)syns[k], dr.code); abort(); }
			assert(asn_check_constraints(all[i].td, back, 0, 0) == 0);
			assert(all[i].td->op->compare_struct(all[i].td, &v, back) == 0);
			ASN_STRUCT_FREE(*all[i].td, back);
		}
		free(v.buf);
	}
	{	/* the rows of X.691 Table 2: YEAR-MONTH-DAY is row 7 and has the bytes of DATE */
		OCTET_STRING_t v; unsigned char a[64], b[64]; size_t j;
		static const enum asn_transfer_syntax s3[] = {ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER};
		memset(&v, 0, sizeof(v)); set(&v, "1985-04-12");
		for(j = 0; j < 3; j++) { size_t na = enc(s3[j], &asn_DEF_YEAR_MONTH_DAY, &v, a, sizeof(a)), nb = enc(s3[j], &asn_DEF_DATE, &v, b, sizeof(b)); assert(na == nb && !memcmp(a, b, na)); }
		free(v.buf); memset(&v, 0, sizeof(v)); set(&v, "15:27:46");
		for(j = 0; j < 3; j++) { size_t na = enc(s3[j], &asn_DEF_SECONDS, &v, a, sizeof(a)), nb = enc(s3[j], &asn_DEF_TIME_OF_DAY, &v, b, sizeof(b)); assert(na == nb && !memcmp(a, b, na)); }
		free(v.buf);
	}
	{	Together_t t; unsigned char buf[256]; void *back = 0; size_t n; memset(&t, 0, sizeof(t));
		set(&t.year, "1985"); set(&t.day, "1985-04-12"); set(&t.app, "1985-04-12T15:27:46");
		assert(asn_check_constraints(&asn_DEF_Together, &t, 0, 0) == 0);
		for(k = 0; k < sizeof(syns) / sizeof(syns[0]); k++) { n = enc(syns[k], &asn_DEF_Together, &t, buf, sizeof(buf)); back = 0; assert(asn_decode(0, syns[k], &asn_DEF_Together, &back, buf, n).code == RC_OK); ASN_STRUCT_FREE(asn_DEF_Together, back); }
		set(&t.app, "1985-04-12T15:27"); assert(asn_check_constraints(&asn_DEF_Together, &t, 0, 0) != 0);
		ASN_STRUCT_RESET(asn_DEF_Together, &t);
	}
	printf("PASS\n");
	return 0;
}
