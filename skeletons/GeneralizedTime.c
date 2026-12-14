/*-
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef _POSIX_PTHREAD_SEMANTICS
#define	_POSIX_PTHREAD_SEMANTICS	/* for Sun */
#endif
#ifndef _REENTRANT
#define	_REENTRANT			/* for Sun */
#endif
#ifndef __EXTENSIONS__
#define __EXTENSIONS__                  /* for Sun */
#endif
#ifndef _BSD_SOURCE
#define _BSD_SOURCE     /* for timegm(3) */
#endif
#include <asn_internal.h>
#include <GeneralizedTime.h>

#ifdef	__CYGWIN__
#include "/usr/include/time.h"
#else
#include <time.h>
#endif	/* __CYGWIN__ */

#include <stdio.h>
#include <errno.h>

#if	defined(_WIN32)
/*
 * The Windows C runtime (MSVC, mingw-w64) has thread-safe localtime_s() and
 * gmtime_s(), and _mkgmtime() in place of timegm(). Note that its
 * mktime(), localtime_s(), gmtime_s() and _mkgmtime() do not handle dates
 * before 1970-01-01. The UTC conversions (timegm() and gmtime_r()) are
 * therefore done here by calendar arithmetic, which works for any date.
 * Local time conversions go through the C runtime; where it refuses a date
 * before 1970 (or after 3000), the time zone's standard (non-DST) offset is
 * applied.
 */
#define	tzset()	_tzset()
#define	putenv(c)	_putenv(c)

/* Days since 1970-01-01 of a proleptic Gregorian date (month is 1..12). */
static long long asn_days_from_civil(long long y, int m, int d) {
	long long era, yoe, doy, doe;
	y -= m <= 2;
	era = (y >= 0 ? y : y - 399) / 400;
	yoe = y - era * 400;
	doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return era * 146097 + doe - 719468;
}

/* Inverse of the above. */
static void asn_civil_from_days(long long z, long long *y, int *m, int *d) {
	long long era, doe, yoe, doy, mp;
	z += 719468;
	era = (z >= 0 ? z : z - 146096) / 146097;
	doe = z - era * 146097;
	yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	mp = (5 * doy + 2) / 153;
	*d = (int)(doy - (153 * mp + 2) / 5 + 1);
	*m = (int)(mp < 10 ? mp + 3 : mp - 9);
	*y = yoe + era * 400 + (*m <= 2);
}

/* gmtime_r() for any time_t, including negative values. */
static struct tm *asn_win_gmtime_r(const time_t *tloc, struct tm *r) {
	long long t = (long long)*tloc;
	long long days = t / 86400, y;
	long long secs = t % 86400;
	int m, d;

	if(secs < 0) { secs += 86400; days--; }
	asn_civil_from_days(days, &y, &m, &d);
	if(y - 1900 < INT_MIN || y - 1900 > INT_MAX) return 0;
	r->tm_year = (int)(y - 1900);
	r->tm_mon = m - 1;
	r->tm_mday = d;
	r->tm_hour = (int)(secs / 3600);
	r->tm_min = (int)(secs % 3600 / 60);
	r->tm_sec = (int)(secs % 60);
	r->tm_wday = (int)((days % 7 + 11) % 7);	/* 1970-01-01 is Thursday */
	r->tm_yday = (int)(days - asn_days_from_civil(y, 1, 1));
	r->tm_isdst = 0;
	return r;
}

/* timegm() for any date; normalizes *tm like timegm() does. */
static time_t asn_win_timegm(struct tm *tm) {
	long long y = (long long)tm->tm_year + 1900;
	long long mon = tm->tm_mon;
	long long t;
	time_t ret;

	y += mon / 12;
	mon %= 12;
	if(mon < 0) { mon += 12; y--; }
	t = asn_days_from_civil(y, (int)mon + 1, 1) + (tm->tm_mday - 1);
	t = t * 86400 + tm->tm_hour * 3600LL + tm->tm_min * 60LL + tm->tm_sec;
	ret = (time_t)t;
	if((long long)ret != t) return (time_t)-1;
	if(!asn_win_gmtime_r(&ret, tm)) return (time_t)-1;
	return ret;
}

/* localtime_r(): the C runtime's, or standard time for dates before 1970. */
static struct tm *asn_win_localtime_r(const time_t *tloc, struct tm *r) {
	time_t t;
	int saved_errno = errno;
	if(localtime_s(r, tloc) == 0) return r;
	errno = saved_errno;
	_tzset();
	t = *tloc - (time_t)_timezone;
	return asn_win_gmtime_r(&t, r);
}

/* mktime(): the C runtime's, or standard time for dates before 1970. */
static time_t asn_win_mktime(struct tm *tm) {
	struct tm c = *tm;
	int saved_errno = errno;
	time_t t = mktime(tm);
	if(t != (time_t)-1) return t;
	errno = saved_errno;
	t = asn_win_timegm(&c);
	if(t == (time_t)-1) return t;
	_tzset();
	t += (time_t)_timezone;
	if(!asn_win_localtime_r(&t, tm)) return (time_t)-1;
	return t;
}

#undef	gmtime_r
#undef	localtime_r
#undef	mktime
#define	gmtime_r(t, r)	asn_win_gmtime_r((t), (r))
#define	localtime_r(t, r)	asn_win_localtime_r((t), (r))
#define	mktime(tm)	asn_win_mktime(tm)
#define	timegm(tm)	asn_win_timegm(tm)

#endif	/* _WIN32 */

#if	defined(sun) || defined(__sun) || defined(__solaris__)
#define	_EMULATE_TIMEGM
#endif

/*
 * Where to look for offset from GMT, Phase I.
 * Several platforms are known.
 */
#if defined(__FreeBSD__)				\
	|| (defined(__GNUC__) && defined(__APPLE_CC__))	\
	|| (defined __GLIBC__ && __GLIBC__ >= 2)
#undef	HAVE_TM_GMTOFF
#define	HAVE_TM_GMTOFF
#endif	/* BSDs and newer glibc */

/*
 * Where to look for offset from GMT, Phase II.
 */
#ifdef	HAVE_TM_GMTOFF
#define	GMTOFF(tm)	((tm).tm_gmtoff)
#else	/* HAVE_TM_GMTOFF */
#if	defined(_WIN32)
/*
 * struct tm has no tm_gmtoff here, so the offset of a struct tm cannot be
 * known. As with a glibc struct tm made by gmtime_r() or cleared by
 * memset(), it is taken as GMT, whatever the process time zone is. A time
 * in the local zone must be converted to GMT by the caller (gmtime_r()), or
 * made with asn_GT2time(..., as_gmt = 1).
 */
#define	GMTOFF(tm)	0L
#else
#define	GMTOFF(tm)	(-timezone)
#endif
#endif	/* HAVE_TM_GMTOFF */

#if	defined(_WIN32)
/* timegm() is asn_win_timegm(), see above */
#else
#if	(defined(_EMULATE_TIMEGM) || !defined(HAVE_TM_GMTOFF))
#warning "PLEASE STOP AND READ!"
#warning "  timegm() is implemented via getenv(\"TZ\")/setenv(\"TZ\"), which may be not thread-safe."
#warning "  "
#warning "  You must fix the code by inserting appropriate locking"
#warning "  if you want to use asn_GT2time() or asn_UT2time()."
#warning "PLEASE STOP AND READ!"
#endif	/* _EMULATE_TIMEGM */
#endif

/*
 * Override our GMTOFF decision for other known platforms.
 */
#ifdef __CYGWIN__
#undef	GMTOFF
static long GMTOFF(struct tm a){
	struct tm *lt;
	time_t local_time, gmt_time;
	long zone;

	tzset();
	gmt_time = time (NULL);

	lt = gmtime(&gmt_time);

	local_time = mktime(lt);
	return (gmt_time - local_time);
}
#define	_EMULATE_TIMEGM

#endif	/* __CYGWIN__ */

#define	ATZVARS do {							\
	char tzoldbuf[64];						\
	char *tzold
#define	ATZSAVETZ do {							\
	tzold = getenv("TZ");						\
	if(tzold) {							\
		size_t tzlen = strlen(tzold);				\
		if(tzlen < sizeof(tzoldbuf)) {				\
			tzold = memcpy(tzoldbuf, tzold, tzlen + 1);	\
		} else {						\
			char *dupptr = tzold;				\
			tzold = MALLOC(tzlen + 1);			\
			if(tzold) memcpy(tzold, dupptr, tzlen + 1);	\
		}							\
		setenv("TZ", "UTC", 1);					\
	}								\
	tzset();							\
} while(0)
#define	ATZOLDTZ do {							\
	if (tzold) {							\
		setenv("TZ", tzold, 1);					\
		*tzoldbuf = 0;						\
		if(tzold != tzoldbuf)					\
			FREEMEM(tzold);					\
	} else {							\
		unsetenv("TZ");						\
	}								\
	tzset();							\
} while(0); } while(0);

#ifndef HAVE_TIMEGM
#ifdef	_EMULATE_TIMEGM
#include <stdlib.h>
static time_t timegm(struct tm *tm) {
	time_t tloc;
	ATZVARS;
	ATZSAVETZ;
	tloc = mktime(tm);
	ATZOLDTZ;
	return tloc;
}
#endif	/* _EMULATE_TIMEGM */
#endif


#if !defined(ASN___INTERNAL_TEST_MODE) || !defined(ASN_DISABLE_PER_SUPPORT)
static const asn_per_constraints_t asn_DEF_GeneralizedTime_per_constraints = {
	{ APC_CONSTRAINED, 7, 7, 0x20, 0x7e },  /* Value */
	{ APC_SEMI_CONSTRAINED, -1, -1, 0, 0 }, /* Size */
	0, 0
};
#endif

#ifndef	ASN___INTERNAL_TEST_MODE

/*
 * GeneralizedTime basic type description.
 */
static const ber_tlv_tag_t asn_DEF_GeneralizedTime_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (24 << 2)),	/* [UNIVERSAL 24] IMPLICIT ...*/
	(ASN_TAG_CLASS_UNIVERSAL | (26 << 2)),  /* [UNIVERSAL 26] IMPLICIT ...*/
	(ASN_TAG_CLASS_UNIVERSAL | (4 << 2))    /* ... OCTET STRING */
};
asn_TYPE_operation_t asn_OP_GeneralizedTime = {
	OCTET_STRING_free,
	GeneralizedTime_print,
	GeneralizedTime_compare,
	OCTET_STRING_decode_ber,    /* Implemented in terms of OCTET STRING */
	GeneralizedTime_encode_der,
	OCTET_STRING_decode_xer_utf8,
	GeneralizedTime_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	OCTET_STRING_decode_oer,
	GeneralizedTime_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	OCTET_STRING_decode_uper,
	GeneralizedTime_encode_uper,
	OCTET_STRING_decode_aper,
	GeneralizedTime_encode_aper,
#endif	/* ASN_DISABLE_PER_SUPPORT */
	GeneralizedTime_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	OCTET_STRING_decode_jer_utf8,
	GeneralizedTime_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};
asn_TYPE_descriptor_t asn_DEF_GeneralizedTime = {
	"GeneralizedTime",
	"GeneralizedTime",
	&asn_OP_GeneralizedTime,
	asn_DEF_GeneralizedTime_tags,
	sizeof(asn_DEF_GeneralizedTime_tags)
	  / sizeof(asn_DEF_GeneralizedTime_tags[0]) - 2,
	asn_DEF_GeneralizedTime_tags,
	sizeof(asn_DEF_GeneralizedTime_tags)
	  / sizeof(asn_DEF_GeneralizedTime_tags[0]),
	{ 0, &asn_DEF_GeneralizedTime_per_constraints, GeneralizedTime_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

#endif	/* ASN___INTERNAL_TEST_MODE */

/*
 * Check that the time looks like the time.
 */
int
GeneralizedTime_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                           asn_app_constraint_failed_f *ctfailcb,
                           void *app_key) {
    const GeneralizedTime_t *st = (const GeneralizedTime_t *)sptr;
	time_t tloc;

	errno = EPERM;			/* Just an unlikely error code */
	tloc = asn_GT2time(st, 0, 0);
	if(tloc == -1 && errno != EPERM) {
		ASN__CTFAIL(app_key, td, sptr,
			"%s: Invalid time format: %s (%s:%d)",
			td->name, strerror(errno), __FILE__, __LINE__);
		return -1;
	}

	return 0;
}

#if !defined(ASN_DISABLE_PER_SUPPORT) || !defined(ASN_DISABLE_OER_SUPPORT)
/* The parser has validated the syntax. Keep the full seconds fraction. */
static GeneralizedTime_t *
GeneralizedTime_canonical_seconds(const GeneralizedTime_t *st,
                                  const struct tm *tm) {
    const uint8_t *seconds_end = st->buf + 14;
    const uint8_t *end = st->buf + st->size;
    const uint8_t *fraction = seconds_end;
    const uint8_t *fraction_end = fraction;
    GeneralizedTime_t *out;
    size_t digits;
    uint8_t *buf;

    if(fraction < end && (*fraction == '.' || *fraction == ',')) {
        fraction++;
        fraction_end = fraction;
        while(fraction_end < end && *fraction_end >= '0' && *fraction_end <= '9')
            fraction_end++;
        while(fraction_end > fraction && fraction_end[-1] == '0')
            fraction_end--;
    }
    digits = fraction_end - fraction;

    if(end[-1] == 'Z') {
        /* In particular, keep a UTC leap second as written. */
        out = CALLOC(1, sizeof(*out));
    } else {
        /* Use the legacy conversion for an offset leap second or local time. */
        out = asn_time2GT(0, tm, 1);
    }
    if(!out) return 0;

    if(digits > SIZE_MAX - 17) {
        ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, out);
        return 0;
    }
    buf = MALLOC(16 + (digits ? digits + 1 : 0));
    if(!buf) {
        ASN_STRUCT_FREE(asn_DEF_GeneralizedTime, out);
        return 0;
    }
    memcpy(buf, out->buf ? out->buf : st->buf, 14);
    out->size = 14;
    if(digits) {
        buf[out->size++] = '.';
        memcpy(buf + out->size, fraction, digits);
        out->size += digits;
    }
    buf[out->size++] = 'Z';
    buf[out->size] = 0;
    FREEMEM(out->buf);
    out->buf = buf;
    return out;
}
#endif

static GeneralizedTime_t *
GeneralizedTime_canonical(const GeneralizedTime_t *st, int preserve_seconds) {
    struct tm tm;
    int fv, fd;

    errno = EPERM;
    if(asn_GT2time_frac(st, &fv, &fd, &tm, 1) == -1 && errno != EPERM)
        return 0;
#if !defined(ASN_DISABLE_PER_SUPPORT) || !defined(ASN_DISABLE_OER_SUPPORT)
    if(preserve_seconds && st->size >= 14
       && st->buf[10] >= '0' && st->buf[10] <= '9'
       && st->buf[12] >= '0' && st->buf[12] <= '9')
        return GeneralizedTime_canonical_seconds(st, &tm);
#else
    (void)preserve_seconds;
#endif
    return asn_time2GT_frac(0, &tm, fv, fd, 1);
}

asn_enc_rval_t
GeneralizedTime_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                           int tag_mode, ber_tlv_tag_t tag,
                           asn_app_consume_bytes_f *cb, void *app_key) {
    GeneralizedTime_t *st = GeneralizedTime_canonical(sptr, 0);
    asn_enc_rval_t rv;

    if(!st) ASN__ENCODE_FAILED;
    rv = OCTET_STRING_encode_der(td, st, tag_mode, tag, cb, app_key);
    OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
    return rv;
}

#ifndef ASN___INTERNAL_TEST_MODE
asn_enc_rval_t
GeneralizedTime_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                           int ilevel, enum xer_encoder_flags_e flags,
                           asn_app_consume_bytes_f *cb, void *app_key) {
    if(flags & XER_F_CANONICAL) {
        GeneralizedTime_t *st = GeneralizedTime_canonical(sptr, 0);
        asn_enc_rval_t rv;

        if(!st) ASN__ENCODE_FAILED;
        rv = OCTET_STRING_encode_xer_utf8(td, st, ilevel, flags, cb, app_key);
        OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
        return rv;
    }
    return OCTET_STRING_encode_xer_utf8(td, sptr, ilevel, flags, cb, app_key);
}
#endif /* ASN___INTERNAL_TEST_MODE */

#ifndef ASN_DISABLE_OER_SUPPORT
asn_enc_rval_t
GeneralizedTime_encode_oer(const asn_TYPE_descriptor_t *td,
                           const asn_oer_constraints_t *constraints,
                           const void *sptr, asn_app_consume_bytes_f *cb,
                           void *app_key) {
    /* X.696 8.2.2 n), 31.11: use the converted text with a length determinant. */
    static const asn_oer_constraints_t unconstrained = { { 0, 0 }, -1 };
    GeneralizedTime_t *st;
    asn_enc_rval_t rv;

    (void)constraints;
    st = GeneralizedTime_canonical(sptr, 1);
    if(!st) ASN__ENCODE_FAILED;
    rv = OCTET_STRING_encode_oer(td, &unconstrained, st, cb, app_key);
    OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
    if(rv.encoded < 0) ASN__ENCODE_FAILED;
    return rv;
}
#endif /* ASN_DISABLE_OER_SUPPORT */

#ifndef ASN_DISABLE_PER_SUPPORT
asn_enc_rval_t
GeneralizedTime_encode_uper(const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            const void *sptr, asn_per_outp_t *po) {
    GeneralizedTime_t *st;
    asn_enc_rval_t rv;

    /* X.691 10.6.5: use the built-in alphabet and ignore subtype constraints. */
    (void)constraints;
    st = GeneralizedTime_canonical(sptr, 1);
    if(!st) ASN__ENCODE_FAILED;
    rv = OCTET_STRING_encode_uper(td, &asn_DEF_GeneralizedTime_per_constraints, st, po);
    OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
    if(rv.encoded < 0) ASN__ENCODE_FAILED;
    return rv;
}

asn_enc_rval_t
GeneralizedTime_encode_aper(const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            const void *sptr, asn_per_outp_t *po) {
    GeneralizedTime_t *st;
    asn_enc_rval_t rv;

    /* X.691 10.6.5: use the built-in alphabet and ignore subtype constraints. */
    (void)constraints;
    st = GeneralizedTime_canonical(sptr, 1);
    if(!st) ASN__ENCODE_FAILED;
    rv = OCTET_STRING_encode_aper(td, &asn_DEF_GeneralizedTime_per_constraints, st, po);
    OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
    if(rv.encoded < 0) ASN__ENCODE_FAILED;
    return rv;
}

#endif /* ASN_DISABLE_PER_SUPPORT */

int
GeneralizedTime_print(const asn_TYPE_descriptor_t *td, const void *sptr,
                      int ilevel, asn_app_consume_bytes_f *cb, void *app_key) {
    const GeneralizedTime_t *st = (const GeneralizedTime_t *)sptr;

	(void)td;	/* Unused argument */
	(void)ilevel;	/* Unused argument */

	if(st && st->buf) {
		char buf[32];
		struct tm tm;
		int ret;

		errno = EPERM;
		if(asn_GT2time(st, &tm, 1) == -1 && errno != EPERM)
			return (cb("<bad-value>", 11, app_key) < 0) ? -1 : 0;

		ret = snprintf(buf, sizeof(buf),
			"%04d-%02d-%02d %02d:%02d:%02d (GMT)",
			tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
			tm.tm_hour, tm.tm_min, tm.tm_sec);
		assert(ret > 0 && ret < (int)sizeof(buf));
		return (cb(buf, ret, app_key) < 0) ? -1 : 0;
	} else {
		return (cb("<absent>", 8, app_key) < 0) ? -1 : 0;
	}
}

time_t
asn_GT2time(const GeneralizedTime_t *st, struct tm *ret_tm, int as_gmt) {
	return asn_GT2time_frac(st, 0, 0, ret_tm, as_gmt);
}

time_t
asn_GT2time_prec(const GeneralizedTime_t *st, int *frac_value, int frac_digits, struct tm *ret_tm, int as_gmt) {
	time_t tloc;
	int fv, fd = 0;

	if(frac_value)
		tloc = asn_GT2time_frac(st, &fv, &fd, ret_tm, as_gmt);
	else
		return asn_GT2time_frac(st, 0, 0, ret_tm, as_gmt);
	if(fd == 0 || frac_digits <= 0) {
		*frac_value = 0;
	} else {
		while(fd > frac_digits)
			fv /= 10, fd--;
		while(fd < frac_digits) {
			if(fv < INT_MAX / 10) {
				fv *= 10;
				fd++;
			} else {
				/* Too long precision request */
				fv = 0;
				break;
			}
		}

		*frac_value = fv;
	}

	return tloc;
}

time_t
asn_GT2time_gmtoff(const GeneralizedTime_t *st, struct tm *ret_tm, long *opt_gmtoff, int as_gmt) {
	return asn_GT2time_frac_gmtoff(st, 0, 0, ret_tm, opt_gmtoff, as_gmt);
}

time_t
asn_GT2time_frac(const GeneralizedTime_t *st, int *frac_value, int *frac_digits, struct tm *ret_tm, int as_gmt) {
	return asn_GT2time_frac_gmtoff(st, frac_value, frac_digits, ret_tm, 0, as_gmt);
}

/*
 * X.680 46.2 and 46.3 a) 2): the decimal sign (',' or '.') followed by at
 * least one digit. Reads the digits at *bufp (which points at the sign) up
 * to the end of the digits, adds them to *fvalue and *fdigits (digits that
 * do not fit are dropped) and leaves *bufp after the last digit.
 */
static int
asn_GT_fraction(uint8_t **bufp, uint8_t *end, int *fvalue, int *fdigits) {
	uint8_t *buf = *bufp;

	if(buf + 1 == end || buf[1] < 0x30 || buf[1] > 0x39)
		return -1;
	for(buf++; buf < end && *buf >= 0x30 && *buf <= 0x39; buf++) {
		if(*fvalue < INT_MAX/10) {
			*fvalue = *fvalue * 10 + (*buf - 0x30);
			(*fdigits)++;
		} else {
			/* Not enough precision, ignore */
		}
	}
	*bufp = buf;
	return 0;
}

/*
 * timegm() and mktime() answer -1 both for an error and for the instant
 * 1969-12-31 23:59:59 UTC. Tell the two apart: the fields in *in (before
 * normalization) are that instant if one second later is the epoch.
 */
static int
asn_GT_is_minus_one(const struct tm *in, int utc) {
	struct tm c = *in;

	c.tm_sec += 1;
	return (utc ? timegm(&c) : mktime(&c)) == 0;
}

/* Days in the month of the (proleptic Gregorian) year, month is 1..12. */
static int
asn_GT_mdays(int year, int mon) {
	static const int days[12] = {31, 28, 31, 30, 31, 30,
	                             31, 31, 30, 31, 30, 31};
	if(mon == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0))
		return 29;
	return days[mon - 1];
}

time_t
asn_GT2time_frac_gmtoff(const GeneralizedTime_t *st, int *frac_value, int *frac_digits, struct tm *ret_tm, long *opt_gmtoff, int as_gmt) {
	struct tm tm_s;
	int saved_errno = errno;
	long out_gmtoff = 0;
	uint8_t *buf;
	uint8_t *end;
	int gmtoff_h = 0;
	int gmtoff_m = 0;
	int gmtoff = 0;	/* h + m */
	int offset_specified = 0;
	int fvalue = 0;
	int fdigits = 0;
	int funit = 1;	/* Seconds in the unit the fraction is of */
	struct tm in_s;
	time_t tloc;

	if(!st || !st->buf) {
		errno = EINVAL;
		return -1;
	} else {
		buf = st->buf;
		end = buf + st->size;
	}

	if(st->size < 10) {
		errno = EINVAL;
		return -1;
	}

	/*
	 * Decode first 10 bytes: "AAAAMMJJhh"
	 */
	memset(&tm_s, 0, sizeof(tm_s));
#undef	B2F
#undef	B2T
#define	B2F(var)	do {					\
		unsigned ch = *buf;				\
		if(ch < 0x30 || ch > 0x39) {			\
			errno = EINVAL;				\
			return -1;				\
		} else {					\
			var = var * 10 + (ch - 0x30);		\
			buf++;					\
		}						\
	} while(0)
#define	B2T(var)	B2F(tm_s.var)

	B2T(tm_year);	/* 1: A */
	B2T(tm_year);	/* 2: A */
	B2T(tm_year);	/* 3: A */
	B2T(tm_year);	/* 4: A */
	B2T(tm_mon);	/* 5: M */
	B2T(tm_mon);	/* 6: M */
	B2T(tm_mday);	/* 7: J */
	B2T(tm_mday);	/* 8: J */
	B2T(tm_hour);	/* 9: h */
	B2T(tm_hour);	/* 0: h */

	if(buf == end) goto local_finish;

	/*
	 * Parse hh[(.|,)ffff] or [mm[ss[(.|,)ffff]]]
	 *         ^                 ^^
	 */
	switch(*buf) {
	case 0x2C: case 0x2E: /* (.|,) */
		/* X.680 46.3 a) 3): a decimal fraction of an hour */
		funit = 3600;
		if(asn_GT_fraction(&buf, end, &fvalue, &fdigits) < 0) {
			errno = EINVAL;
			return -1;
		}
		goto after_fraction;
	case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
	case 0x35: case 0x36: case 0x37: case 0x38: case 0x39:
		tm_s.tm_min = (*buf++) - 0x30;
		if(buf == end) { errno = EINVAL; return -1; }
		B2T(tm_min);
		break;
	case 0x2B: case 0x2D:	/* +, - */
		goto offset;
	case 0x5A:		/* Z */
		goto utc_finish;
	default:
		errno = EINVAL;
		return -1;
	}

	if(buf == end) goto local_finish;

	/*
	 * Parse mm[(.|,)ffff] or [ss[(.|,)ffff]]
	 *          ^                ^^
	 */
	switch(*buf) {
	case 0x2C: case 0x2E: /* (.|,) */
		/* X.680 46.3 a) 3): a decimal fraction of a minute */
		funit = 60;
		if(asn_GT_fraction(&buf, end, &fvalue, &fdigits) < 0) {
			errno = EINVAL;
			return -1;
		}
		goto after_fraction;
	case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
	case 0x35: case 0x36: case 0x37: case 0x38: case 0x39:
		tm_s.tm_sec = (*buf++) - 0x30;
		if(buf == end) { errno = EINVAL; return -1; }
		B2T(tm_sec);
		break;
	case 0x2B: case 0x2D:	/* +, - */
		goto offset;
	case 0x5A:		/* Z */
		goto utc_finish;
	default:
		errno = EINVAL;
		return -1;
	}

	if(buf == end) goto local_finish;

	/*
	 * Parse [mm[ss[(.|,)ffff]]]
	 *               ^ ^
	 */
	switch(*buf) {
	case 0x2C: case 0x2E: /* (.|,) */
		/* Fractions of seconds (X.680 46.2: at least one digit) */
		if(asn_GT_fraction(&buf, end, &fvalue, &fdigits) < 0) {
			errno = EINVAL;
			return -1;
		}
	}

after_fraction:
	if(buf == end) goto local_finish;

	switch(*buf) {
	case 0x2B: case 0x2D:	/* +, - */
		goto offset;
	case 0x5A:		/* Z */
		goto utc_finish;
	default:
		errno = EINVAL;
		return -1;
	}


offset:

	if(end - buf < 3) {
		errno = EINVAL;
		return -1;
	}
	buf++;
	B2F(gmtoff_h);
	B2F(gmtoff_h);
	if(gmtoff_h > 23) {	/* ISO 8601: hours 00 to 23 */
		errno = EINVAL;
		return -1;
	}
	if(buf[-3] == 0x2D)	/* Negative */
		gmtoff = -1;
	else
		gmtoff = 1;

	if((end - buf) == 2) {
		B2F(gmtoff_m);
		B2F(gmtoff_m);
		if(gmtoff_m > 59) {	/* ISO 8601: minutes 00 to 59 */
			errno = EINVAL;
			return -1;
		}
	} else if(end != buf) {
		errno = EINVAL;
		return -1;
	}

	gmtoff = gmtoff * (3600 * gmtoff_h + 60 * gmtoff_m);

	/* Fall through */
utc_finish:

	offset_specified = 1;

	/* "Z" is the last character, there is no text after the zone. */
	if(buf < end && *buf == 0x5A) buf++;
	if(buf != end) {
		errno = EINVAL;
		return -1;
	}

	/* Fall through */
local_finish:

	/*
	 * Validation.
	 */
	if((tm_s.tm_mon > 12 || tm_s.tm_mon < 1)
	|| (tm_s.tm_mday < 1
	    || tm_s.tm_mday > asn_GT_mdays(tm_s.tm_year, tm_s.tm_mon))
	|| (tm_s.tm_hour > 23)
	|| (tm_s.tm_min > 59)
	|| (tm_s.tm_sec > 60)
	) {
		errno = EINVAL;
		return -1;
	}

	/*
	 * A fraction of an hour or of a minute is a number of seconds and a
	 * fraction of a second: fvalue / 10^fdigits * funit, exactly.
	 */
	if(funit > 1) {
		long long scaled, p10 = 1;
		int n;

		while(fdigits > 9) fvalue /= 10, fdigits--;
		for(n = 0; n < fdigits; n++) p10 *= 10;
		scaled = (long long)fvalue * funit;
		tm_s.tm_sec += (int)(scaled / p10);
		fvalue = (int)(scaled % p10);
		if(fvalue == 0) fdigits = 0;
	}

	/* Canonicalize */
	tm_s.tm_mon -= 1;	/* 0 - 11 */
	tm_s.tm_year -= 1900;
	tm_s.tm_isdst = -1;

	tm_s.tm_sec -= gmtoff;

	/*** AT THIS POINT tm_s is either GMT or local (unknown) ****/

	in_s = tm_s;
	if(offset_specified) {
		tloc = timegm(&tm_s);
	} else {
		/*
		 * Without an offset (or "Z"),
		 * we can only guess that it is a local zone.
		 * Interpret it in this fashion.
		 */
		tloc = mktime(&tm_s);
	}
	if(tloc == -1) {
		/* -1 is also the valid instant 1969-12-31 23:59:59 UTC */
		if(!asn_GT_is_minus_one(&in_s, offset_specified)) {
			errno = EINVAL;
			return -1;
		}
		errno = saved_errno;
	}

	if(ret_tm || opt_gmtoff) {
		struct tm tm_l;
		struct tm *r = ret_tm ? ret_tm : &tm_l;

		if(as_gmt) {
			if(offset_specified) {
				*r = tm_s;
			} else {
				if(gmtime_r(&tloc, r) == 0) {
					errno = EINVAL;
					return -1;
				}
			}
		} else {
			if(localtime_r(&tloc, r) == 0) {
				errno = EINVAL;
				return -1;
			}
			if(opt_gmtoff) {
				/*
				 * The offset of the local struct tm: its fields
				 * read as GMT, less the instant. Same on every
				 * platform (no tm_gmtoff is needed).
				 */
				struct tm tm_c = *r;
				time_t tg;
				struct tm tm_i = tm_c;
				tg = timegm(&tm_c);
				if(tg == -1 && !asn_GT_is_minus_one(&tm_i, 1)) {
					errno = EINVAL;
					return -1;
				}
				errno = saved_errno;
				out_gmtoff = (long)((long long)tg - (long long)tloc);
			}
		}
	}
	if(opt_gmtoff) *opt_gmtoff = out_gmtoff;

	/* Fractions of seconds */
	if(frac_value) *frac_value = fvalue;
	if(frac_digits) *frac_digits = fdigits;

	if(tloc == -1) errno = saved_errno;
	return tloc;
}

GeneralizedTime_t *
asn_time2GT(GeneralizedTime_t *opt_gt, const struct tm *tm, int force_gmt) {
	return asn_time2GT_frac(opt_gt, tm, 0, 0, force_gmt);
}

GeneralizedTime_t *
asn_time2GT_gmtoff(GeneralizedTime_t *opt_gt, const struct tm *tm, long gmtoff) {
	return asn_time2GT_frac_gmtoff(opt_gt, tm, 0, 0, gmtoff);
}

static GeneralizedTime_t *
asn_time2GT_impl(GeneralizedTime_t *opt_gt, const struct tm *tm, int frac_value, int frac_digits, int force_gmt, long gmtoff);

GeneralizedTime_t *
asn_time2GT_frac_gmtoff(GeneralizedTime_t *opt_gt, const struct tm *tm, int frac_value, int frac_digits, long gmtoff) {
	/* Whole minutes only, and "+hhmm" has to stay within a day. */
	if(gmtoff <= -86400L || gmtoff >= 86400L || gmtoff % 60) {
		errno = EINVAL;
		return 0;
	}
	return asn_time2GT_impl(opt_gt, tm, frac_value, frac_digits, 0, gmtoff);
}

GeneralizedTime_t *
asn_time2GT_frac(GeneralizedTime_t *opt_gt, const struct tm *tm, int frac_value, int frac_digits, int force_gmt) {
	/* Check arguments */
	if(!tm) {
		errno = EINVAL;
		return 0;
	}
	return asn_time2GT_impl(opt_gt, tm, frac_value, frac_digits, force_gmt, GMTOFF(*tm));
}

/*
 * With force_gmt = 0, gmtoff is the offset to write; the caller has made
 * sure it is a valid one. With force_gmt, *tm is local time at gmtoff.
 */
static GeneralizedTime_t *
asn_time2GT_impl(GeneralizedTime_t *opt_gt, const struct tm *tm, int frac_value, int frac_digits, int force_gmt, long gmtoff) {
	struct tm tm_s;
	const unsigned int buf_size =
		4 + 2 + 2	/* yyyymmdd */
		+ 2 + 2 + 2	/* hhmmss */
		+ 1 + 9		/* .fffffffff */
		+ 1 + 4		/* +hhmm */
		+ 1		/* '\0' */
		;
	char *buf = NULL;
	char *p = NULL;
	int size = 0;

	/* Check arguments */
	if(!tm) {
		errno = EINVAL;
		return 0;
	}

	/* Pre-allocate a buffer of sufficient yet small length */
	buf = (char *)MALLOC(buf_size);
	if(!buf) return 0;

	if(force_gmt && gmtoff) {
		tm_s = *tm;
		tm_s.tm_sec -= gmtoff;
		timegm(&tm_s);	/* Fix the time */
		tm = &tm_s;
#ifdef	HAVE_TM_GMTOFF
		assert(!GMTOFF(tm_s));	/* Will fix itself */
#else	/* !HAVE_TM_GMTOFF */
		gmtoff = 0;
#endif
	}

	size = snprintf(buf, buf_size, "%04d%02d%02d%02d%02d%02d",
		tm->tm_year + 1900,
		tm->tm_mon + 1,
		tm->tm_mday,
		tm->tm_hour,
		tm->tm_min,
		tm->tm_sec
	);
	if(size != 14) {
		/* Could be assert(size == 14); */
		FREEMEM(buf);
		errno = EINVAL;
		return 0;
	}

	p = buf + size;

	/*
	 * Deal with fractions.
	 */
	if(frac_value > 0 && frac_digits > 0) {
		char *end = p + 1 + 9;	/* '.' + maximum 9 digits */
		char *z = p;
		long fbase;
		*z++ = '.';

		/* Place bounds on precision */
		while(frac_digits-- > 9)
			frac_value /= 10;

		/* emulate fbase = pow(10, frac_digits) */
		for(fbase = 1; frac_digits--;)
			fbase *= 10;

		do {
			int digit = frac_value / fbase;
			if(digit > 9) { z = 0; break; }
			*z++ = digit + 0x30;
			frac_value %= fbase;
			fbase /= 10;
		} while(fbase > 0 && frac_value > 0 && z < end);
		if(z) {
			for(--z; *z == 0x30; --z);	/* Strip zeroes */
			p = z + (*z != '.');
			size = p - buf;
		}
	}

	if(force_gmt) {
		*p++ = 0x5a;	/* "Z" */
		*p++ = 0;
		size++;
	} else {
		int ret;
		gmtoff %= 86400;
		/* The sign is apart: -0030 has no hours to carry it */
		ret = snprintf(p, buf_size - size, "%c%02ld%02ld",
			gmtoff < 0 ? '-' : '+',
			labs(gmtoff) / 3600, labs(gmtoff % 3600) / 60);
		if(ret != 5) {
			FREEMEM(buf);
			errno = EINVAL;
			return 0;
		}
		size += ret;
	}

	if(opt_gt) {
		if(opt_gt->buf)
			FREEMEM(opt_gt->buf);
	} else {
		opt_gt = (GeneralizedTime_t *)CALLOC(1, sizeof *opt_gt);
		if(!opt_gt) { FREEMEM(buf); return 0; }
	}

	opt_gt->buf = (unsigned char *)buf;
	opt_gt->size = size;

	return opt_gt;
}

asn_random_fill_result_t
GeneralizedTime_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                              const asn_encoding_constraints_t *constraints,
                              size_t max_length) {
    asn_random_fill_result_t result_ok = {ARFILL_OK, 1};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    static const char *values[] = {
        "19700101000000",    "19700101000000-0000",   "19700101000000+0000",
        "19700101000000Z",   "19700101000000.3Z",     "19821106210623.3",
        "19821106210629.3Z", "19691106210827.3-0500", "19821106210629.456",
    };
    size_t rnd = asn_random_between(0, sizeof(values)/sizeof(values[0])-1);

    (void)constraints;

    if(max_length < sizeof("yyyymmddhhmmss") && !*sptr) {
        return result_skipped;
    }

    if(*sptr) {
        if(OCTET_STRING_fromBuf(*sptr, values[rnd], -1) != 0) {
            return result_failed;
        }
    } else {
        *sptr = OCTET_STRING_new_fromBuf(td, values[rnd], -1);
        if(!*sptr) return result_failed;
    }

    return result_ok;
}

/*
 * The fractions of a second av / 10^ad and bv / 10^bd (av, bv are not
 * negative), exactly: trailing zeros do not matter and no fraction is a zero
 * fraction. No overflow: the scaled value is below 2^31 * 10^9.
 */
static int
GT_compare_fraction(int av, int ad, int bv, int bd) {
    uint64_t a, b;
    int diff;

    while(av != 0 && av % 10 == 0) av /= 10, ad--;
    while(bv != 0 && bv % 10 == 0) bv /= 10, bd--;
    if(av == 0) ad = 0;
    if(bv == 0) bd = 0;
    if(av == 0 || bv == 0) {
        return (av > 0) - (bv > 0);
    }
    a = (uint64_t)av;
    b = (uint64_t)bv;
    if(ad < bd) {
        /* a has fewer digits: a * 10^diff against b */
        diff = bd - ad;
        if(diff > 9) return 1;  /* a * 10^diff >= 10^10 > b */
        while(diff-- > 0) a *= 10;
    } else if(bd < ad) {
        diff = ad - bd;
        if(diff > 9) return -1;
        while(diff-- > 0) b *= 10;
    }
    return (a > b) - (a < b);
}

int
GeneralizedTime_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                        const void *bptr) {
    const GeneralizedTime_t *a = aptr;
    const GeneralizedTime_t *b = bptr;

    (void)td;

    if(a && b) {
        int afrac_value, afrac_digits;
        int bfrac_value, bfrac_digits;
        int aerr, berr;
        time_t at, bt;

        errno = EPERM;
        at = asn_GT2time_frac(a, &afrac_value, &afrac_digits, 0, 0);
        aerr = errno;
        errno = EPERM;
        bt = asn_GT2time_frac(b, &bfrac_value, &bfrac_digits, 0, 0);
        berr = errno;

        if(at == -1 && aerr != EPERM) {
            if(bt == -1 && berr != EPERM) {
                return OCTET_STRING_compare(td, aptr, bptr);
            } else {
                return -1;
            }
        } else if(bt == -1 && berr != EPERM) {
            return 1;
        } else {
            /* Both values are valid. */
        }

        if(at < bt) {
            return -1;
        } else if(at > bt) {
            return 1;
        } else {
            return GT_compare_fraction(afrac_value, afrac_digits,
                                       bfrac_value, bfrac_digits);
        }
    } else if(!a && !b) {
        return 0;
    } else if(!a) {
        return -1;
    } else {
        return 1;
    }

}

