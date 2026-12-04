#include <stdio.h>
#include <assert.h>
#include <time.h>

#include <GeneralizedTime.c>
#include <UTCTime.h>

static void
check(char *time_str, time_t sample, int as_gmt) {
	UTCTime_t gt;
	struct tm tm;
	time_t tloc;

	gt.buf = (uint8_t *)time_str;
	gt.size = strlen(time_str);

	tloc = asn_UT2time(&gt, &tm, as_gmt);
	printf("[%s] -> %ld == %ld\n", time_str, (long)tloc, (long)sample);
	if(tloc != -1)
	printf("\t%d-%d-%dT%02d:%02d:%02d %ld\n",
		tm.tm_year + 1900,
		tm.tm_mon + 1,
		tm.tm_mday,
		tm.tm_hour,
		tm.tm_min,
		tm.tm_sec,
		GMTOFF(tm)
	);
	assert(tloc == sample);

	assert(tloc == -1 || as_gmt == 0 || GMTOFF(tm) == 0);

	if(as_gmt) check(time_str, sample, as_gmt);
}

static void
compare(int lineno, int cmp_control, const char *astr, const char *bstr) {
    UTCTime_t a = {(uint8_t *)strdup(astr), strlen(astr), {0, 0, 0, 0, 0}};
    UTCTime_t b = {(uint8_t *)strdup(bstr), strlen(bstr), {0, 0, 0, 0, 0}};
    int cmp_result =
        asn_DEF_UTCTime.op->compare_struct(&asn_DEF_UTCTime, &a, &b);
    if(cmp_result != cmp_control) {
        fprintf(stderr, "%03d: [%s] == [%s] = %d, expected %d\n", lineno, astr,
                bstr, cmp_result, cmp_control);
        assert(cmp_result == cmp_control);
    }
    ASN_STRUCT_RESET(asn_DEF_UTCTime, &a);
    ASN_STRUCT_RESET(asn_DEF_UTCTime, &b);
}

/* The UTCTime twins of asn_time2GT_gmtoff() and asn_GT2time_gmtoff() */
static void
check_gmtoff(void) {
	static const struct {
		long gmtoff;
		const char *ut;
		const char *gmt;
	} v[] = {
		{ 19800L, "040125093007+0530", "040125040007Z" },
		{ -28800L, "040125093007-0800", "040125173007Z" },
		{ 0L, "040125093007+0000", "040125093007Z" },
	};
	static const char *const rt[] = {
		"040125093007+0530", "500101000000Z", "491231230000-0100",
		"691231235958Z", "700101000000Z", "380119031408Z",
		"380119031408-0800", "500615120000+0530", "990615120000-0800",
		"600229120000-0800", "050702123312", "550615120000",
	};
	size_t i;
	UTCTime_t *r;
	struct tm tm;

	for(i = 0; i < sizeof(v)/sizeof(v[0]); i++) {
		UTCTime_t u;
		char tmpb[64];
		time_t t, t2;

		memset(&tm, 0, sizeof tm);
		tm.tm_year = 2004 - 1900; tm.tm_mon = 0; tm.tm_mday = 25;
		tm.tm_hour = 9; tm.tm_min = 30; tm.tm_sec = 7;
		r = asn_time2UT_gmtoff(0, &tm, v[i].gmtoff);
		assert(r);
		printf("gmtoff %ld => [%s] vs [%s]\n", v[i].gmtoff, r->buf, v[i].ut);
		assert(strcmp((char *)r->buf, v[i].ut) == 0);
		assert((int)r->size == (int)strlen(v[i].ut));
		t = asn_UT2time(r, 0, 1);
		strcpy(tmpb, v[i].gmt); u.buf = (uint8_t *)tmpb; u.size = strlen(tmpb);
		t2 = asn_UT2time(&u, 0, 1);
		assert(t != -1 && t == t2);
		ASN_STRUCT_FREE(asn_DEF_UTCTime, r);
	}

	errno = 0;
	assert(asn_time2UT_gmtoff(0, &tm, 86400L) == 0 && errno == EINVAL);
	errno = 0;
	assert(asn_time2UT_gmtoff(0, 0, 0) == 0 && errno == EINVAL);

	for(i = 0; i < sizeof(rt)/sizeof(rt[0]); i++) {
		UTCTime_t u;
		char tmpb[64];
		struct tm lt;
		time_t t;
		long off = 12345, goff = 12345;

		strcpy(tmpb, rt[i]); u.buf = (uint8_t *)tmpb; u.size = strlen(tmpb);
		t = asn_UT2time(&u, 0, 1);
		if(t == -1) { assert(sizeof(time_t) < 8); continue; }
		assert(asn_UT2time_gmtoff(&u, &lt, &goff, 1) == t && goff == 0);
		assert(asn_UT2time_gmtoff(&u, &lt, &off, 0) == t);
		{
			struct tm c = lt;
			assert((long long)timegm(&c) - t == off);
		}
		printf("roundtrip [%s] local offset %ld\n", rt[i], off);
		/* A UTCTime names years 1950..2049 only */
		if(lt.tm_year < 50 || lt.tm_year > 149) continue;
		r = asn_time2UT_gmtoff(0, &lt, off);
		if(off % 60) {
			assert(r == 0 && errno == EINVAL);
		} else {
			assert(r && asn_UT2time(r, 0, 1) == t);
			ASN_STRUCT_FREE(asn_DEF_UTCTime, r);
		}
	}

	{
		UTCTime_t u;
		long off = 777;
		u.buf = (uint8_t *)"0401250"; u.size = 7;
		assert(asn_UT2time_gmtoff(&u, &tm, &off, 0) == -1 && off == 777);
	}
}

int
main(int ac, char **av) {

	(void)av;

	check("0401250", -1, 0);
	check("0401250930", -1, 0);	/* "Z" or "(+|-)hhmm" required */
	check("04012509300", -1, 0);
	check("040125093000-", -1, 0);
	check("040125093007-0", -1, 0);
	check("040125093007-080", -1, 0);
	check("0401250930.01Z", -1, 0);
	check("040125093000.5Z", -1, 0);
	check("040125093000,5+0100", -1, 0);

	check("040125093007Z", 1075023007, 0);
	check("040125093007+00", 1075023007, 0);
	check("040125093007-0800", 1075051807, 0);

	/* UTCTime years 60..69 are 1960..1969, before the Unix epoch */
	check("600101000000Z", -315619200, 0);
	check("600101010000+0100", -315619200, 0);
	check("691231235958Z", -2, 0);
	check("691231235959Z", -1, 0);	/* time_t of -1 is an error */
	check("700101000000Z", 0, 0);

	if(ac > 1) {
		/* These will be valid only inside PST time zone */
		check("040125093007", 1075051807, 0);
		check("040125093000,01", 1075051800, 0);
		check("040125093000,1234", 1075051800, 0);
	}

	check_gmtoff();

    compare(__LINE__, 0, "040125093007", "040125093007");
    compare(__LINE__, 0, "040125093007-0000", "040125093007Z");
    compare(__LINE__, 1, "040125093008", "040125093007");
    compare(__LINE__, 1, "040125093008-0000", "040125093007-0000");
    compare(__LINE__, 0, "040125093008-0000", "040125093008-0000");
    compare(__LINE__, 1, "040125093008-0000", "040125093007Z");
    compare(__LINE__, 0, "040125093007-0000", "040125093007+0000");
    compare(__LINE__, 1, "040125093007-0030", "040125093007Z");
    compare(__LINE__, -1, "040125093007+0030", "040125093007Z");

	return 0;
}

