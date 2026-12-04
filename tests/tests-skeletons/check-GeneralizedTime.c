#include <stdio.h>
#include <assert.h>
#include <time.h>

#include <GeneralizedTime.c>
#include <math.h>	/* for pow(3) */

static void
recognize(char *time_str, time_t expect, int as_gmt) {
	GeneralizedTime_t gt;
	struct tm tm;
	time_t tloc;
	int fv, fp;

	gt.buf = (uint8_t *)time_str;
	gt.size = strlen(time_str);

	tloc = asn_GT2time_frac(&gt, &fv, &fp, &tm, as_gmt);
	printf("%s: [%s] -> %ld == %ld\n",
		as_gmt?"GMT":"ofs", time_str, (long)tloc, (long)expect);

	if(tloc != -1) {
		printf("\t%04d-%02d-%02dT%02d:%02d:%02d.%f(%d/%d)%+03ld%02ld\n",
		tm.tm_year + 1900,
		tm.tm_mon + 1,
		tm.tm_mday,
		tm.tm_hour,
		tm.tm_min,
		tm.tm_sec,
		(double)fv * pow(0.1, fp), fv, fp,
		(GMTOFF(tm) / 3600),
		labs(GMTOFF(tm) % 3600)
		);
	}
	assert(tloc == expect);

#ifdef	HAVE_TM_GMTOFF
	assert(tloc == -1 || as_gmt == 0 || GMTOFF(tm) == 0);
#endif

	if(!as_gmt) recognize(time_str, expect, 1);
}

static void
encode(time_t tloc, const char *expect, int force_gmt) {
	GeneralizedTime_t *gt;
	struct tm tm, *tmp;

	/* A GMT struct tm is the same on every platform (no tm_gmtoff on Windows) */
	tmp = force_gmt ? gmtime_r(&tloc, &tm) : localtime_r(&tloc, &tm);
	assert(tmp);

	gt = asn_time2GT(0, &tm, force_gmt);
	if(gt) {
		assert(expect);
		printf("[%s] vs [%s] (%d)\n",
			gt->buf, expect, force_gmt);
		assert(gt->size == strlen((char *)gt->buf));
		assert(!strcmp((char *)gt->buf, expect));
	} else {
		assert(!expect);
	}
	ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, gt);
}

#define	RECODE(foo, bar)	recode(__LINE__, foo, bar)

static void
recode(int lineno, char *time_str, const char *expect) {
	int frac_value, frac_digits;
	GeneralizedTime_t gt;
	struct tm tm;
	time_t tloc;
	char *tz;

	gt.buf = (uint8_t *)time_str;
	gt.size = strlen(time_str);

	tloc = asn_GT2time_frac(&gt, &frac_value, &frac_digits, &tm, 1);
	assert(tloc != -1);

	gt.buf = 0;
	asn_time2GT_frac(&gt, &tm, frac_value, frac_digits, 1);
	assert(gt.buf);

	tz = getenv("TZ");
	printf("%d: [%s] (%ld) => [%s] == [%s] (%d, %d) (TZ=%s)\n",
		lineno, time_str, (long)tloc, gt.buf,
		expect, frac_value, frac_digits,
		tz ? tz : "");

	assert(strcmp((char *)gt.buf, expect) == 0);
	FREEMEM(gt.buf);
}

static void
check_fractions() {
	GeneralizedTime_t *gt = 0;
	struct tm tm;
	int fv, fd;
	time_t tloc;

	memset(&tm, 0, sizeof tm);
	tm.tm_year = 70;
	tm.tm_mday = 1;

	gt = asn_time2GT_frac(gt, &tm, -1, -1, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000Z") == 0);

	gt = asn_time2GT_frac(gt, &tm, 0, 0, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000Z") == 0);

	gt = asn_time2GT_frac(gt, &tm, 0, -1, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000Z") == 0);

	gt = asn_time2GT_frac(gt, &tm, -1, 0, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000Z") == 0);

	gt = asn_time2GT_frac(gt, &tm, 10, 0, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000Z") == 0);

	/* Normalization should happen prior to calling the _frac() */
	gt = asn_time2GT_frac(gt, &tm, 55, 2, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000.55Z") == 0);

	gt = asn_time2GT_frac(gt, &tm, 5, 2, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000.05Z") == 0);

	/* Normalization should happen prior calling the _frac() */
	gt = asn_time2GT_frac(gt, &tm, 900, 2, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000Z") == 0);

	gt = asn_time2GT_frac(gt, &tm, 90, 2, 1);
	assert(gt);
	printf("[%s]\n", gt->buf);
	assert(strcmp((char *)gt->buf, "19700101000000.9Z") == 0);

	tloc = asn_GT2time_prec(gt, &fv, 0, 0, 1);
	assert(tloc == 0);
	assert(fv == 0);

	tloc = asn_GT2time_prec(gt, &fv, 1, 0, 1);
	assert(tloc == 0);
	assert(fv == 9);

	tloc = asn_GT2time_prec(gt, &fv, 2, 0, 1);
	assert(tloc == 0);
	assert(fv == 90);

	tloc = asn_GT2time_frac(gt, &fv, &fd, 0, 1);
	assert(tloc == 0);
	assert(fv == 9);
	assert(fd == 1);

	gt->buf[gt->size-1] = '0';
	gt->buf[gt->size++] = 'Z';
	gt->buf[gt->size] = '\0';

	tloc = asn_GT2time_frac(gt, &fv, &fd, 0, 1);
	assert(tloc == 0);
	assert(fd == 2);
	assert(fv == 90);

	tloc = asn_GT2time_prec(gt, &fv, 1, 0, 1);
	assert(tloc == 0);
	assert(fv == 9);

	tloc = asn_GT2time_prec(gt, &fv, 100, 0, 1);
	assert(tloc == 0);
	assert(fv == 0);

	FREEMEM(gt->buf);
	FREEMEM(gt);
}

static void
compare(int lineno, int cmp_control, const char *astr, const char *bstr) {
    GeneralizedTime_t a = {(uint8_t *)strdup(astr), strlen(astr), {0, 0, 0, 0, 0}};
    GeneralizedTime_t b = {(uint8_t *)strdup(bstr), strlen(bstr), {0, 0, 0, 0, 0}};
    int cmp_result = asn_DEF_GeneralizedTime.op->compare_struct(
        &asn_DEF_GeneralizedTime, &a, &b);
    if(cmp_result != cmp_control) {
        fprintf(stderr, "%03d: [%s] == [%s] = %d, expected %d\n", lineno, astr,
                bstr, cmp_result, cmp_control);
        assert(cmp_result == cmp_control);
    }
    ASN_STRUCT_RESET(asn_DEF_GeneralizedTime, &a);
    ASN_STRUCT_RESET(asn_DEF_GeneralizedTime, &b);
}

/*
 * A GMT struct tm (gmtime_r() or a cleared one) passed to asn_time2GT() is
 * GMT whatever the process time zone is, also across 1970, 2038, 3000 and
 * year 9999 (Windows has no tm_gmtoff, and its C runtime has no gmtime_r()
 * for dates outside 1970..3000; the skeleton does this itself).
 */
static void
check_gmt_tm(void) {
	static const struct {
		long long tloc;
		const char *gt;
	} v[] = {
		{ -62135596800LL, "00010101000000Z" },
		{ -11644473600LL, "16010101000000Z" },
		{ -631152000LL, "19500101000000Z" },
		{ -2, "19691231235958Z" },
		{ 0, "19700101000000Z" },
		{ 1, "19700101000001Z" },
		{ 86399, "19700101235959Z" },
		{ 951782400LL, "20000229000000Z" },
		{ 1075023007LL, "20040125093007Z" },
		{ 2147483647LL, "20380119031407Z" },
		{ 2147483648LL, "20380119031408Z" },
		{ 4102444800LL, "21000101000000Z" },
		{ 32503680000LL, "30000101000000Z" },
		{ 32535215999LL, "30001231235959Z" },
		{ 253402300799LL, "99991231235959Z" },
	};
	size_t i;
	for(i = 0; i < sizeof(v)/sizeof(v[0]); i++) {
		GeneralizedTime_t gt;
		struct tm tm, tm2;
		time_t t = (time_t)v[i].tloc;
		time_t back;
		GeneralizedTime_t *r;

		if((long long)t != v[i].tloc) continue;	/* 32-bit time_t */
		memset(&tm, 0, sizeof tm);
		assert(gmtime_r(&t, &tm) == &tm);
		r = asn_time2GT(0, &tm, 1);
		assert(r);
		printf("gmt tm %lld => [%s] vs [%s]\n", v[i].tloc, r->buf, v[i].gt);
		assert(strcmp((char *)r->buf, v[i].gt) == 0);

		/* and back (-1 is not a usable time_t result) */
		gt.buf = r->buf;
		gt.size = r->size;
		memset(&tm2, 0, sizeof tm2);
		back = asn_GT2time(&gt, &tm2, 1);
		assert(back == t);
		assert(tm2.tm_year == tm.tm_year && tm2.tm_mon == tm.tm_mon
			&& tm2.tm_mday == tm.tm_mday && tm2.tm_hour == tm.tm_hour
			&& tm2.tm_min == tm.tm_min && tm2.tm_sec == tm.tm_sec);
		ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, r);
	}

	/* A hand-made GMT struct tm */
	{
		struct tm tm;
		GeneralizedTime_t *r;
		memset(&tm, 0, sizeof tm);
		tm.tm_year = 2038 - 1900; tm.tm_mon = 0; tm.tm_mday = 19;
		tm.tm_hour = 3; tm.tm_min = 14; tm.tm_sec = 8;
		r = asn_time2GT(0, &tm, 1);
		assert(r && strcmp((char *)r->buf, "20380119031408Z") == 0);
		ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, r);
		r = asn_time2GT(0, &tm, 0);
		assert(r && strcmp((char *)r->buf, "20380119031408+0000") == 0);
		ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, r);
	}
}

/*
 * asn_time2GT_gmtoff() takes a struct tm as local time at an explicit offset,
 * on every platform and in every process time zone.
 */
static void
check_gmtoff(void) {
	static const struct {
		long gmtoff;
		const char *gt;
		const char *gmt;
	} v[] = {
		{ 19800L, "20040125093007+0530", "20040125040007Z" },
		{ -28800L, "20040125093007-0800", "20040125173007Z" },
		{ 0L, "20040125093007+0000", "20040125093007Z" },
		{ 3600L, "20040125093007+0100", "20040125083007Z" },
		{ -1800L, "20040125093007-0030", "20040125100007Z" },
	};
	static const char *const rt[] = {
		"20040125093007+0530", "19500101000000Z", "19491231230000-0100",
		"19691231235958Z", "19700101000000Z", "20380119031408Z",
		"20380119031408-0800", "20500615120000+0530", "21001231235959Z",
		"19600229120000.25-0800", "20380119031408.5Z", "30000101000000Z",
		"16010101000000Z", "20050702123312", "19500615120000",
		"20500615120000", "20040125093007.123456789+0530",
	};
	size_t i;
	GeneralizedTime_t *r;
	struct tm tm;

	for(i = 0; i < sizeof(v)/sizeof(v[0]); i++) {
		GeneralizedTime_t g;
		char tmpb[64];
		struct tm gm;
		time_t t, t2;

		memset(&tm, 0, sizeof tm);
		tm.tm_year = 2004 - 1900; tm.tm_mon = 0; tm.tm_mday = 25;
		tm.tm_hour = 9; tm.tm_min = 30; tm.tm_sec = 7;
		tm.tm_isdst = 1;	/* ignored */
		r = asn_time2GT_gmtoff(0, &tm, v[i].gmtoff);
		assert(r);
		printf("gmtoff %ld => [%s] vs [%s]\n", v[i].gmtoff, r->buf, v[i].gt);
		assert(strcmp((char *)r->buf, v[i].gt) == 0);
		/* The same instant as through the GMT path */
		t = asn_GT2time(r, 0, 1);
		strcpy(tmpb, v[i].gmt); g.buf = (uint8_t *)tmpb; g.size = strlen(tmpb);
		t2 = asn_GT2time(&g, &gm, 1);
		assert(t != -1 && t == t2);
		ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, r);
		/* The struct tm is not changed */
		assert(tm.tm_hour == 9 && tm.tm_isdst == 1);
	}

	/* Fractions */
	r = asn_time2GT_frac_gmtoff(0, &tm, 5, 1, 19800L);
	assert(r && strcmp((char *)r->buf, "20040125093007.5+0530") == 0);
	ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, r);

	/* Reusing a value */
	r = asn_time2GT_gmtoff(0, &tm, 0);
	assert(r && asn_time2GT_gmtoff(r, &tm, -28800L) == r);
	assert(strcmp((char *)r->buf, "20040125093007-0800") == 0);
	ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, r);

	/* Bad arguments */
	errno = 0;
	assert(asn_time2GT_gmtoff(0, 0, 0) == 0 && errno == EINVAL);
	errno = 0;
	assert(asn_time2GT_gmtoff(0, &tm, 86400L) == 0 && errno == EINVAL);
	errno = 0;
	assert(asn_time2GT_gmtoff(0, &tm, -86400L) == 0 && errno == EINVAL);
	errno = 0;
	assert(asn_time2GT_gmtoff(0, &tm, 3601L) == 0 && errno == EINVAL);
	r = asn_time2GT_gmtoff(0, &tm, 86340L);
	assert(r && strcmp((char *)r->buf, "20040125093007+2359") == 0);
	ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, r);

	/* Decoding: as_gmt gives offset 0 */
	for(i = 0; i < sizeof(rt)/sizeof(rt[0]); i++) {
		GeneralizedTime_t g;
		char tmpb[64];
		struct tm lt, gm;
		time_t t, tl, tg;
		long off = 12345, goff = 12345;
		int fv = 0, fd = 0, fv2 = 0, fd2 = 0;
		GeneralizedTime_t *w;

		strcpy(tmpb, rt[i]); g.buf = (uint8_t *)tmpb; g.size = strlen(tmpb);
		t = asn_GT2time(&g, 0, 1);
		if(t == -1) {	/* out of a 32-bit time_t */
			assert(sizeof(time_t) < 8);
			continue;
		}

		tg = asn_GT2time_gmtoff(&g, &gm, &goff, 1);
		assert(tg == t && goff == 0);

		memset(&lt, 0, sizeof lt);
		tl = asn_GT2time_gmtoff(&g, &lt, &off, 0);
		assert(tl == t);
		assert(asn_GT2time_gmtoff(&g, 0, &goff, 0) == t && goff == off);
#ifdef	HAVE_TM_GMTOFF
		assert(off == GMTOFF(lt));
#endif
		/* The offset belongs to the filled struct tm */
		{
			struct tm c = lt;
			assert((long long)timegm(&c) - t == off);
		}
		printf("roundtrip [%s] local offset %ld\n", rt[i], off);

		/* ... and back, with the fractions */
		assert(asn_GT2time_frac_gmtoff(&g, &fv, &fd, &lt, &off, 0) == t);
		assert(asn_GT2time_frac(&g, &fv2, &fd2, 0, 0) == t
			&& fv == fv2 && fd == fd2);
		w = asn_time2GT_frac_gmtoff(0, &lt, fv, fd, off);
		if(off % 60) {
			assert(w == 0 && errno == EINVAL);	/* e.g. LMT */
		} else {
			assert(w);
			assert(asn_GT2time_frac(w, &fv2, &fd2, 0, 1) == t);
			assert(fv == fv2 && fd == fd2);
			ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, w);
		}
	}

	/* Errors leave the offset alone */
	{
		GeneralizedTime_t g;
		long off = 777;
		g.buf = (uint8_t *)"2004012"; g.size = 7;
		assert(asn_GT2time_gmtoff(&g, &tm, &off, 0) == -1 && off == 777);
	}
}

int
main(int ac, char **av) {
	char *tz = getenv("TZ");

	(void)av;

	printf("TZ = [%s]\n", tz ? tz : "");

	check_fractions();

	recognize("200401250", -1, 0);
	recognize("2004012509300", -1, 0);
	recognize("20040125093000-", -1, 0);
	recognize("20040125093007-0", -1, 0);
	recognize("20040125093007-080", -1, 0);
	/* X.680 46.3 a) 3): 0.01 minute is 0.6 second */
	recognize("200401250930.01Z", 1075023000, 0);
	recognize("200401250930,5Z", 1075023030, 0);
	recognize("2004012509.5Z", 1075023000, 0);
	recognize("200401250930.Z", -1, 0);
	recognize("2004012509.", -1, 0);

	/* These six are from X.690:11.7.5 */
	recognize("19920520240000Z", -1, 0);  /* midnight represented incorrectly */
	recognize("19920622123421.0Z", 709216461, 0);  /* spurious trailing zeros */
	recognize("19920722132100.30Z", 711811260, 0); /* spurious trailing zeros */
	recognize("19920521000000Z", 706406400, 0);
	recognize("19920622123421Z", 709216461, 0);
	recognize("19920722132100.3Z", 711811260, 0);

	recognize("20040125093007Z", 1075023007, 0);
	recognize("20040125093007+00", 1075023007, 0);
	recognize("20040125093007.01+0000", 1075023007, 0);
	recognize("20040125093007,1+0000", 1075023007, 0);
	recognize("20040125093007-0800", 1075051807, 0);

	recognize("19920722132100.123000123Z", 711811260, 0);
	recognize("19920722132100.1230000123Z", 711811260, 0);
	recognize("19920722132100.12300000123Z", 711811260, 0);

	encode(1075023007, "20040125093007Z", 1);

	/* Dates before 1970-01-01 and far in the future */
	recognize("19500101000000Z", -631152000, 0);
	recognize("19491231230000-0100", -631152000, 0);
	recognize("19500101010000+0100", -631152000, 0);
	recognize("16010101000000Z", -11644473600LL, 0);
	recognize("00010101000000Z", -62135596800LL, 0);
	recognize("99991231235959Z", 253402300799LL, 0);
	recognize("19691231235959Z", -1, 0);	/* time_t of -1 is an error */
	encode(-631152000, "19500101000000Z", 1);
	encode(-62135596800LL, "00010101000000Z", 1);

	if(ac > 1) {
		/* These will be valid only inside PST time zone */
		recognize("20040125093007", 1075051807, 0);
		recognize("200401250930", 1075051800, 0);
		recognize("20040125093000,01", 1075051800, 0);
		recognize("20040125093000,1234", 1075051800, 0);

		encode(1075023007, "20040125013007-0800", 0);
		RECODE("20050702123312", "20050702193312Z");
	}

#if defined(sun) || defined(__sun) || defined(_sun_) || defined(__solaris__)
	printf("Solaris does not have a decent timegm() function.\n");
#else	/* !solaris */
	RECODE("20050702123312Z", "20050702123312Z");
	RECODE("19491231235958Z", "19491231235958Z");
	RECODE("19500101000000+0100", "19491231230000Z");
	RECODE("16000229120000.5Z", "16000229120000.5Z");
	RECODE("00010101000000Z", "00010101000000Z");
	RECODE("99991231235959Z", "99991231235959Z");
	RECODE("20050702123312+01", "20050702113312Z");
	RECODE("20050702123312,0+01", "20050702113312Z");
	RECODE("20050702123312,1+01", "20050702113312.1Z");
	RECODE("20050702123312.01+01", "20050702113312.01Z");
	RECODE("20050702123312.00+01", "20050702113312Z");
	RECODE("20050702123312.30+01", "20050702113312.3Z");
	RECODE("20050702123312,30000+01", "20050702113312.3Z");
	RECODE("20050702123312,300000000+01", "20050702113312.3Z");
	RECODE("20050702123312.123456+01", "20050702113312.123456Z");
	RECODE("20050702123312.1234567+01", "20050702113312.1234567Z");
	RECODE("20050702123312.12345678+01", "20050702113312.12345678Z");
	RECODE("20050702123312.123456789+01", "20050702113312.123456789Z");
	RECODE("20050702123312.1234567891+01", "20050702113312.123456789Z");
	RECODE("20050702123312.2000000000+01", "20050702113312.2Z");
	RECODE("20050702123312.3000000000+01", "20050702113312.3Z");
	RECODE("20050702123312.4000000000+01", "20050702113312.4Z");
	RECODE("20050702123312.5000000000+01", "20050702113312.5Z");
	RECODE("20050702123312.5000000011+01", "20050702113312.500000001Z");
	RECODE("20050702123312.5000000001+01", "20050702113312.5Z");
	RECODE("20050702123312.000000001+01", "20050702113312.000000001Z");
	RECODE("20050702123312.0000000001Z", "20050702123312Z");
	RECODE("20050702123312.0000000100Z", "20050702123312.00000001Z");
	RECODE("20050702123312.0080000010+1056", "20050702013712.008000001Z");
#endif

	check_gmt_tm();
	check_gmtoff();

    compare(__LINE__, 0, "20040125093007", "20040125093007");
    compare(__LINE__, 0, "20040125093007-0000", "20040125093007Z");
    compare(__LINE__, 1, "20040125093008", "20040125093007");
    compare(__LINE__, 1, "20040125093008-0000", "20040125093007-0000");
    compare(__LINE__, 0, "20040125093008-0000", "20040125093008-0000");
    compare(__LINE__, 1, "20040125093008-0000", "20040125093007Z");
    compare(__LINE__, 0, "20040125093007-0000", "20040125093007+0000");
    compare(__LINE__, 1, "20040125093007-0030", "20040125093007Z");
    compare(__LINE__, -1, "20040125093007+0030", "20040125093007Z");

	return 0;
}

