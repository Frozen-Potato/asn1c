/*-
 * Copyright (c) 2003, 2004 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <UTCTime.h>
#include <GeneralizedTime.h>
#include <errno.h>

#ifdef	__CYGWIN__
#include "/usr/include/time.h"
#else
#include <time.h>
#endif	/* __CYGWIN__ */

#if !defined(ASN___INTERNAL_TEST_MODE) || !defined(ASN_DISABLE_PER_SUPPORT)
static const asn_per_constraints_t asn_DEF_UTCTime_constraints = {
        { APC_CONSTRAINED, 7, 7, 0x20, 0x7e },  /* Value */
        { APC_SEMI_CONSTRAINED, -1, -1, 0, 0 }, /* Size */
        0, 0
};
#endif

#ifndef	ASN___INTERNAL_TEST_MODE

/*
 * UTCTime basic type description.
 */
static const ber_tlv_tag_t asn_DEF_UTCTime_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (23 << 2)),	/* [UNIVERSAL 23] IMPLICIT ...*/
	(ASN_TAG_CLASS_UNIVERSAL | (26 << 2)),  /* [UNIVERSAL 26] IMPLICIT ...*/
	(ASN_TAG_CLASS_UNIVERSAL | (4 << 2))    /* ... OCTET STRING */
};
static int UTCTime_ioc_compare(const asn_TYPE_descriptor_t *td,
                               const void *aptr, const void *bptr);

asn_TYPE_operation_t asn_OP_UTCTime = {
	OCTET_STRING_free,
	UTCTime_print,
	UTCTime_compare,
	OCTET_STRING_decode_ber,    /* Implemented in terms of OCTET STRING */
	UTCTime_encode_der,         /* Canonical, via OCTET STRING */
	OCTET_STRING_decode_xer_utf8,
	UTCTime_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	OCTET_STRING_decode_oer,
	UTCTime_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	OCTET_STRING_decode_uper,
	UTCTime_encode_uper,
	OCTET_STRING_decode_aper,
	UTCTime_encode_aper,
#endif	/* ASN_DISABLE_PER_SUPPORT */
	UTCTime_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	OCTET_STRING_decode_jer_utf8,
	UTCTime_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	UTCTime_ioc_compare
};
asn_TYPE_descriptor_t asn_DEF_UTCTime = {
	"UTCTime",
	"UTCTime",
	&asn_OP_UTCTime,
	asn_DEF_UTCTime_tags,
	sizeof(asn_DEF_UTCTime_tags)
	  / sizeof(asn_DEF_UTCTime_tags[0]) - 2,
	asn_DEF_UTCTime_tags,
	sizeof(asn_DEF_UTCTime_tags)
	  / sizeof(asn_DEF_UTCTime_tags[0]),
	{ 0, &asn_DEF_UTCTime_constraints, UTCTime_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

static int
UTCTime_ioc_compare(const asn_TYPE_descriptor_t *td,
                    const void *aptr, const void *bptr) {
	const UTCTime_t *v = (const UTCTime_t *)aptr;
	const UTCTime_t *r = (const UTCTime_t *)bptr;

	(void)td;
	if(!v && !r) return 0;
	if(!v || !r) return 1;
	return UTCTime_default_cmp(v, r->buf, r->size);
}

static asn_TYPE_operation_t asn_OP_UTCTime_ioc = {
	OCTET_STRING_free,
	UTCTime_print,
	UTCTime_ioc_compare,
	OCTET_STRING_decode_ber,    /* Implemented in terms of OCTET STRING */
	UTCTime_encode_der,         /* Canonical, via OCTET STRING */
	OCTET_STRING_decode_xer_utf8,
	UTCTime_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	OCTET_STRING_decode_oer,
	UTCTime_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	OCTET_STRING_decode_uper,
	UTCTime_encode_uper,
	OCTET_STRING_decode_aper,
	UTCTime_encode_aper,
#endif	/* ASN_DISABLE_PER_SUPPORT */
	UTCTime_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	OCTET_STRING_decode_jer_utf8,
	UTCTime_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	UTCTime_ioc_compare
};
asn_TYPE_descriptor_t asn_DEF_UTCTime_ioc = {
	"UTCTime",
	"UTCTime",
	&asn_OP_UTCTime_ioc,
	asn_DEF_UTCTime_tags,
	sizeof(asn_DEF_UTCTime_tags)
	  / sizeof(asn_DEF_UTCTime_tags[0]) - 2,
	asn_DEF_UTCTime_tags,
	sizeof(asn_DEF_UTCTime_tags)
	  / sizeof(asn_DEF_UTCTime_tags[0]),
	{ 0, &asn_DEF_UTCTime_constraints, UTCTime_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

#endif	/* ASN___INTERNAL_TEST_MODE */

/*
 * X.680 47.1: YYMMDDhhmm[ss] followed by Z or (+|-)hhmm, nothing else (no
 * fraction, a time zone is mandatory).
 */
static int
UTCTime_is_x680_form(const UTCTime_t *st) {
	size_t i, n, digits;

	if(!st || !st->buf) return 0;
	n = st->size;
	for(i = 0; i < n && st->buf[i] >= 0x30 && st->buf[i] <= 0x39; i++) ;
	if(i != 10 && i != 12) return 0;
	if(i == n) return 0;
	if(st->buf[i] == 0x5A) return i + 1 == n;
	if(st->buf[i] != 0x2B && st->buf[i] != 0x2D) return 0;
	if(i + 5 != n) return 0;
	for(digits = i + 1; digits < n; digits++)
		if(st->buf[digits] < 0x30 || st->buf[digits] > 0x39) return 0;
	return 1;
}

/*
 * Check that the time looks like the time.
 */
int
UTCTime_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                   asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    const UTCTime_t *st = (const UTCTime_t *)sptr;
	time_t tloc;

	if(!UTCTime_is_x680_form(st)) {
		ASN__CTFAIL(app_key, td, sptr,
			"%s: Invalid time format: not YYMMDDhhmm[ss]Z or "
			"YYMMDDhhmm[ss](+|-)hhmm (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}

	errno = EPERM;			/* Just an unlikely error code */
	tloc = asn_UT2time(st, 0, 0);
	if(tloc == -1 && errno != EPERM) {
        ASN__CTFAIL(app_key, td, sptr, "%s: Invalid time format: %s (%s:%d)",
                    td->name, strerror(errno), __FILE__, __LINE__);
        return -1;
	}

	return 0;
}

/*
 * X.690 11.8: DER UTCTime is "YYMMDDHHMMSSZ", that is, in UTC, with the
 * seconds always present. A time zone offset is folded into the time
 * (without using the process time zone). A value whose UTC year falls out of
 * 1950..2049 cannot be encoded: the window (50..99 is 19YY, 00..49 is 20YY)
 * is the common convention (as in the RFC 5280 certificate profile), not
 * something X.680 or X.690 define; a 2-character year needs some choice.
 */
static UTCTime_t *
UTCTime_canonical(const UTCTime_t *st) {
    struct tm tm;

    errno = EPERM;
    if(asn_UT2time(st, &tm, 1) == -1 && errno != EPERM)
        return 0;

    /* YY: 50..99 is 19YY, 00..49 is 20YY. */
    if(tm.tm_year < 50 || tm.tm_year > 149)
        return 0;
    return asn_time2UT(0, &tm, 1);
}

asn_enc_rval_t
UTCTime_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                   int tag_mode, ber_tlv_tag_t tag,
                   asn_app_consume_bytes_f *cb, void *app_key) {
    UTCTime_t *st = UTCTime_canonical(sptr);
    asn_enc_rval_t rv;

    if(!st) ASN__ENCODE_FAILED;
    rv = OCTET_STRING_encode_der(td, st, tag_mode, tag, cb, app_key);
    /* a failure names the caller's structure, not the copy */
    if(rv.structure_ptr == st) rv.structure_ptr = sptr;
    OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
    return rv;
}

#ifndef ASN___INTERNAL_TEST_MODE
asn_enc_rval_t
UTCTime_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                   int ilevel, enum xer_encoder_flags_e flags,
                   asn_app_consume_bytes_f *cb, void *app_key) {
    if(flags & XER_F_CANONICAL) {
        UTCTime_t *st = UTCTime_canonical(sptr);
        asn_enc_rval_t rv;

        if(!st) ASN__ENCODE_FAILED;
        rv = OCTET_STRING_encode_xer_utf8(td, st, ilevel, flags, cb, app_key);
        /* a failure names the caller's structure, not the copy */
        if(rv.structure_ptr == st) rv.structure_ptr = sptr;
        OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
        return rv;
    }
    return OCTET_STRING_encode_xer_utf8(td, sptr, ilevel, flags, cb, app_key);
}
#endif /* ASN___INTERNAL_TEST_MODE */

#ifndef ASN_DISABLE_OER_SUPPORT
asn_enc_rval_t
UTCTime_encode_oer(const asn_TYPE_descriptor_t *td,
                   const asn_oer_constraints_t *constraints,
                   const void *sptr, asn_app_consume_bytes_f *cb,
                   void *app_key) {
    /* X.696 8.2.2 n), 31.11: use the converted text with a length determinant. */
    static const asn_oer_constraints_t unconstrained = { { 0, 0 }, -1 };
    UTCTime_t *st;
    asn_enc_rval_t rv;

    (void)constraints;
    if(!UTCTime_is_x680_form(sptr)) ASN__ENCODE_FAILED;
    st = UTCTime_canonical(sptr);
    if(!st) ASN__ENCODE_FAILED;
    rv = OCTET_STRING_encode_oer(td, &unconstrained, st, cb, app_key);
    OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
    if(rv.encoded < 0) ASN__ENCODE_FAILED;
    return rv;
}
#endif /* ASN_DISABLE_OER_SUPPORT */

#ifndef ASN_DISABLE_PER_SUPPORT
asn_enc_rval_t
UTCTime_encode_uper(const asn_TYPE_descriptor_t *td,
                    const asn_per_constraints_t *constraints,
                    const void *sptr, asn_per_outp_t *po) {
    UTCTime_t *st;
    asn_enc_rval_t rv;

    /* X.691 10.6.5: use the built-in alphabet and ignore subtype constraints. */
    (void)constraints;
    if(!UTCTime_is_x680_form(sptr)) ASN__ENCODE_FAILED;
    st = UTCTime_canonical(sptr);
    if(!st) ASN__ENCODE_FAILED;
    rv = OCTET_STRING_encode_uper(td, &asn_DEF_UTCTime_constraints, st, po);
    OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
    if(rv.encoded < 0) ASN__ENCODE_FAILED;
    return rv;
}

asn_enc_rval_t
UTCTime_encode_aper(const asn_TYPE_descriptor_t *td,
                    const asn_per_constraints_t *constraints,
                    const void *sptr, asn_per_outp_t *po) {
    UTCTime_t *st;
    asn_enc_rval_t rv;

    /* X.691 10.6.5: use the built-in alphabet and ignore subtype constraints. */
    (void)constraints;
    if(!UTCTime_is_x680_form(sptr)) ASN__ENCODE_FAILED;
    st = UTCTime_canonical(sptr);
    if(!st) ASN__ENCODE_FAILED;
    rv = OCTET_STRING_encode_aper(td, &asn_DEF_UTCTime_constraints, st, po);
    OCTET_STRING_free(td, st, ASFM_FREE_EVERYTHING);
    if(rv.encoded < 0) ASN__ENCODE_FAILED;
    return rv;
}

#endif /* ASN_DISABLE_PER_SUPPORT */

int
UTCTime_print(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
              asn_app_consume_bytes_f *cb, void *app_key) {
    const UTCTime_t *st = (const UTCTime_t *)sptr;

	(void)td;	/* Unused argument */
	(void)ilevel;	/* Unused argument */

	if(st && st->buf) {
		char buf[32];
		struct tm tm;
		int ret;

		errno = EPERM;
		if(asn_UT2time(st, &tm, 1) == -1 && errno != EPERM)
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
asn_UT2time(const UTCTime_t *st, struct tm *_tm, int as_gmt) {
	return asn_UT2time_gmtoff(st, _tm, 0, as_gmt);
}

time_t
asn_UT2time_gmtoff(const UTCTime_t *st, struct tm *_tm, long *opt_gmtoff, int as_gmt) {
	char buf[24];	/* "AAMMJJhhmmss+hhmm" + cushion */
	GeneralizedTime_t gt;

	if(!st || !st->buf
	|| st->size < 11 || st->size >= ((int)sizeof(buf) - 2)) {
		errno = EINVAL;
		return -1;
	}

	/*
	 * X.680 47.3: a UTCTime has no fraction. GeneralizedTime takes one
	 * (of a second, a minute or an hour), so refuse it here.
	 */
	{
		size_t i;
		for(i = 0; i < (size_t)st->size; i++) {
			if(st->buf[i] == 0x2C || st->buf[i] == 0x2E) {
				errno = EINVAL;
				return -1;
			}
		}
	}

	/* X.680 47.3 b) 2): ss is 00 to 59 (no leap second) */
	if(st->size >= 12 && st->buf[10] >= 0x36 && st->buf[10] <= 0x39
	   && st->buf[11] >= 0x30 && st->buf[11] <= 0x39) {
		errno = EINVAL;
		return -1;
	}

	gt.buf = (unsigned char *)buf;
	gt.size = st->size + 2;
	memcpy(gt.buf + 2, st->buf, st->size);
	if(st->buf[0] >= 0x35) {
		/* 19xx */
		gt.buf[0] = 0x31;
		gt.buf[1] = 0x39;
	} else {
		/* 20xx */
		gt.buf[0] = 0x32;
		gt.buf[1] = 0x30;
	}

	return asn_GT2time_gmtoff(&gt, _tm, opt_gmtoff, as_gmt);
}

static UTCTime_t *
asn_GT2UT_inplace(GeneralizedTime_t *gt) {
	if(gt == 0) return 0;

	assert(gt->size >= 2);
	gt->size -= 2;
	memmove(gt->buf, gt->buf + 2, gt->size + 1);

	return (UTCTime_t *)gt;
}

UTCTime_t *
asn_time2UT(UTCTime_t *opt_ut, const struct tm *tm, int force_gmt) {
	return asn_GT2UT_inplace(
		asn_time2GT((GeneralizedTime_t *)opt_ut, tm, force_gmt));
}

UTCTime_t *
asn_time2UT_gmtoff(UTCTime_t *opt_ut, const struct tm *tm, long gmtoff) {
	return asn_GT2UT_inplace(
		asn_time2GT_gmtoff((GeneralizedTime_t *)opt_ut, tm, gmtoff));
}


asn_random_fill_result_t
UTCTime_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                    const asn_encoding_constraints_t *constraints,
                    size_t max_length) {
    asn_random_fill_result_t result_ok = {ARFILL_OK, 1};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    static const char *values[] = {
        /* X.680 47.3: "Z" or a time difference is always present */
        "7001010000Z",   "700101000000-0000", "700101000000+0000",
        "700101000000Z", "821106210623Z",     "691106210827-0500",
        "821106210629Z",
    };
    size_t rnd = asn_random_between(0, sizeof(values)/sizeof(values[0])-1);

    (void)constraints;

    if(max_length < sizeof("yymmddhhmmss") && !*sptr) {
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

int
UTCTime_default_cmp(const UTCTime_t *st, const uint8_t *defv, size_t deflen) {
    UTCTime_t def;
    time_t rt, vt;
    int rerr, verr;

    if(!st) return -1;
    if(st->size == deflen
       && (deflen == 0 || (st->buf && memcmp(st->buf, defv, deflen) == 0)))
        return 0;
    if(!st->buf || !defv) return 1;

    def.buf = (uint8_t *)(uintptr_t)defv;
    def.size = deflen;
    if(!UTCTime_is_x680_form(&def) || !UTCTime_is_x680_form(st))
        return 1;

    errno = EPERM;
    rt = asn_UT2time(&def, 0, 0);
    rerr = errno;
    errno = EPERM;
    vt = asn_UT2time(st, 0, 0);
    verr = errno;

    if((rt == -1 && rerr != EPERM) || (vt == -1 && verr != EPERM))
        return 1;
    return (rt == vt) ? 0 : 1;
}

int
UTCTime_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                        const void *bptr) {
    const GeneralizedTime_t *a = aptr;
    const GeneralizedTime_t *b = bptr;

    (void)td;

    if(a && b) {
        time_t at, bt;
        int aerr, berr;

        errno = EPERM;
        at = asn_UT2time(a, 0, 0);
        aerr = errno;
        errno = EPERM;
        bt = asn_UT2time(b, 0, 0);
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
            return 0;
        }
    } else if(!a && !b) {
        return 0;
    } else if(!a) {
        return -1;
    } else {
        return 1;
    }
}

