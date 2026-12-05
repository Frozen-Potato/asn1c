/*
 * GeneralizedTime with a decimal fraction of an hour or of a minute
 * (X.680 46.3 a) 3), examples 46.3 d) and e)): the constraint check accepts
 * it (with Z, with a time difference and as local time), asn_GT2time_frac()
 * gives the same instant as the form with seconds, and the DER encoder
 * writes the canonical form of X.690 11.7 (seconds present, a fraction of
 * seconds without trailing zeros, "Z"), that is the converted value.
 * JER writes the string as it is; canonical XER writes the converted
 * value as DER does (X.693 9.10). See 221-gt-fraction-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>

#include <asn_application.h>
#include <TGen.h>

static OCTET_STRING_t *
mk(const char *s) {
	return OCTET_STRING_new_fromBuf(&asn_DEF_TGen, s, (int)strlen(s));
}

static int
chk(const char *s) {
	char err[200];
	size_t errlen = sizeof(err);
	OCTET_STRING_t *os = mk(s);
	int r;
	assert(os);
	r = asn_check_constraints(&asn_DEF_TGen, os, err, &errlen);
	ASN_STRUCT_FREE(asn_DEF_TGen, os);
	return r;
}

static void
expect(const char *s, int ok) {
	int r = chk(s);
	if(ok ? (r != 0) : (r == 0)) {
		fprintf(stderr, "\"%s\": expected %s, got %d\n", s,
			ok ? "accepted" : "refused", r);
		exit(1);
	}
}

/*
 * The instant of s equals that of t (the form with seconds); the fraction of
 * a second of s is fv with fd digits (t may write it with fewer digits).
 */
static void
same(const char *s, const char *t, int fv, int fd) {
	OCTET_STRING_t *a = mk(s), *b = mk(t);
	int afv = -1, afd = -1, bfv = -1, bfd = -1;
	struct tm atm, btm;
	time_t at, bt;
	assert(a && b);
	at = asn_GT2time_frac(a, &afv, &afd, &atm, 1);
	bt = asn_GT2time_frac(b, &bfv, &bfd, &btm, 1);
	if(at == (time_t)-1 || at != bt || afv != fv || afd != fd
	   || atm.tm_sec != btm.tm_sec || atm.tm_min != btm.tm_min
	   || atm.tm_hour != btm.tm_hour || atm.tm_mday != btm.tm_mday) {
		fprintf(stderr, "\"%s\" vs \"%s\": %ld/%d.%d vs %ld/%d.%d\n", s, t,
			(long)at, afv, afd, (long)bt, bfv, bfd);
		exit(1);
	}
	ASN_STRUCT_FREE(asn_DEF_TGen, a);
	ASN_STRUCT_FREE(asn_DEF_TGen, b);
}

static void
enc(enum asn_transfer_syntax syn, const char *s, const char *want, size_t wlen) {
	OCTET_STRING_t *os = mk(s);
	asn_encode_to_new_buffer_result_t er;
	assert(os);
	er = asn_encode_to_new_buffer(0, syn, &asn_DEF_TGen, os);
	if(er.result.encoded < 0 || (size_t)er.result.encoded != wlen
	   || memcmp(er.buffer, want, wlen) != 0) {
		fprintf(stderr, "encode \"%s\": %ld bytes\n", s,
			(long)er.result.encoded);
		exit(1);
	}
	free(er.buffer);
	ASN_STRUCT_FREE(asn_DEF_TGen, os);
}

static void
refuse_enc(enum asn_transfer_syntax syn, const char *s) {
	OCTET_STRING_t *os = mk(s);
	asn_encode_to_new_buffer_result_t er;
	assert(os);
	er = asn_encode_to_new_buffer(0, syn, &asn_DEF_TGen, os);
	assert(er.result.encoded < 0);
	free(er.buffer);
	ASN_STRUCT_FREE(asn_DEF_TGen, os);
}

int
main(void) {
	static const char *const ok[] = {
		"2025010203.5Z", "2025010203,5Z", "2025010203.5", "2025010203,5",
		"2025010203.5+0100", "2025010203.5-05", "2025010203.123456789Z",
		"2025010203.12345678901234567890Z",
		"202501020304.5Z", "202501020304,5Z", "202501020304.5",
		"202501020304,5-0530", "202501020304.999999999+01",
		"1985110621.14159", "198511062106.456",
		"2025010223.9999999Z", "202501022359.999999Z"
	};
	static const char *const bad[] = {
		"2025010203.", "2025010203,", "2025010203.Z", "2025010203,+0100",
		"2025010203.5.5Z", "2025010203.5,5Z", "2025010203.5ZZ",
		"2025010203.5 ", "2025010203.5Z ", "2025010203.5x",
		"2025010203.5+0100Z", "2025010203.5+010", "2025010203.5+0100+01",
		"202501020304.", "202501020304,Z", "202501020304.5.5Z",
		"202501020304.5Zjunk", "202501020304.5 ", "202501020304.5+01000",
		"2025010203.5 Z", "2025010224.5Z", "2025010203.53.04Z",
		"20250102030405.5.5Z", ".5Z", "20250102.5Z", "2025010203.z"
	};
	size_t i;

	for(i = 0; i < sizeof(ok) / sizeof(ok[0]); i++)
		expect(ok[i], 1);
	for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		expect(bad[i], 0);

	/* The same instants as the forms with seconds */
	same("2025010203.5Z", "20250102033000Z", 0, 0);
	same("2025010203,5Z", "20250102033000Z", 0, 0);
	same("202501020304.5Z", "20250102030430Z", 0, 0);
	same("202501020304,25Z", "20250102030415Z", 0, 0);
	same("2025010203.00005Z", "20250102030000.18Z", 18000, 5);
	same("2025010203.5+0100", "20250102023000Z", 0, 0);
	same("202501020304.5-0530", "20250102083430Z", 0, 0);
	same("2025010223.5Z", "20250102233000Z", 0, 0);
	same("2025010223.9999999Z", "20250102235959.99964Z", 9996400, 7);
	same("202501022359.5Z", "20250102235930Z", 0, 0);
	/* 46.3 e): 0.14159 h is 509.724 s, 8 min 29.724 s */
	same("1985110621.14159Z", "19851106210829.724Z", 72400, 5);
	/* 46.3 d): 0.456 min is 27.36 s */
	same("198511062106.456Z", "19851106210627.36Z", 360, 3);
	/* local time: same conversion as for the form with seconds */
	same("2025010203.5", "20250102033000", 0, 0);
	same("202501020304.5", "20250102030430", 0, 0);
	same("202501020304,25", "20250102030415", 0, 0);

	/* DER (X.690 11.7): seconds present, Z, fraction without trailing 0 */
	enc(ATS_DER, "2025010203.5Z", "\x18\x0f" "20250102033000Z", 17);
	enc(ATS_DER, "202501020304.5+0100", "\x18\x0f" "20250102020430Z", 17);
	enc(ATS_DER, "202501020304.25Z", "\x18\x0f" "20250102030415Z", 17);
	enc(ATS_DER, "202501020304.01Z", "\x18\x11" "20250102030400.6Z", 19);
	enc(ATS_DER, "2025010203.14159Z", "\x18\x13" "20250102030829.724Z", 21);
	/* JER: the string as it is */
	enc(ATS_JER_MINIFIED, "2025010203.5Z", "\"2025010203.5Z\"", 15);
	/* canonical XER (X.693 9.10): the converted value */
	enc(ATS_CANONICAL_XER, "202501020304,5Z",
		"<TGen>20250102030430Z</TGen>", 28);
	/* A refused value is still refused by the encoders */
	refuse_enc(ATS_DER, "2025010203.Z");
	refuse_enc(ATS_JER_MINIFIED, "202501020304.Z");
	refuse_enc(ATS_CANONICAL_XER, "2025010203.5ZZ");
	return 0;
}
