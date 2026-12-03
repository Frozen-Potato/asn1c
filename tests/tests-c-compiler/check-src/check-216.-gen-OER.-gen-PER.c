/*
 * The constraint check of UTCTime and GeneralizedTime accepts exactly the
 * strings of X.680 clauses 47.3 and 46.3: nothing may follow the time zone,
 * a second zone or other trailing text is refused (see 216-time-strict-OK.asn1).
 *
 * UTCTime (47.3): YYMMDD, hhmm or hhmmss, then "Z" or ("+" | "-") hhmm; the
 * zone is mandatory and there is no fraction.
 * GeneralizedTime (46.3): YYYYMMDD, hh[mm[ss]] with an optional fraction
 * after the seconds (',' or '.', at least one digit), then nothing (local
 * time), "Z", or ("+" | "-") hh[mm]. A fraction of an hour or of a minute
 * (46.3 a) 3)) is not covered here: this implementation refuses it.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <TUtc.h>
#include <TGen.h>

static int
chk(const asn_TYPE_descriptor_t *td, const char *s) {
	char err[200];
	size_t errlen = sizeof(err);
	OCTET_STRING_t os;
	uint8_t buf[64];
	size_t n = strlen(s);
	assert(n < sizeof(buf));
	memcpy(buf, s, n);
	memset(&os, 0, sizeof(os));
	os.buf = buf;
	os.size = n;
	return asn_check_constraints(td, &os, err, &errlen);
}

static void
expect(const asn_TYPE_descriptor_t *td, const char *s, int ok) {
	int r = chk(td, s);
	if(ok ? (r != 0) : (r == 0)) {
		fprintf(stderr, "%s \"%s\": expected %s, got %d\n", td->name, s,
			ok ? "accepted" : "refused", r);
		exit(1);
	}
}

int
main(void) {
	static const char *const utc_ok[] = {
		"2501020304Z", "250102030405Z", "2501020304+0100",
		"250102030405-0530", "250102030405+0000", "9912312359Z"
	};
	static const char *const utc_bad[] = {
		"250102030405ZZ", "250102030405Z ", "250102030405Zjunk",
		"250102030405Z+0100", "250102030405+0100Z",
		"250102030405+0100 ", "250102030405+010", "250102030405+01",
		"250102030405+01000", "250102030405", "2501020304",
		"250102030405.5Z", "250102030405,5Z", "25010203Z",
		"2501020304050Z", "250102030405 Z", "25010203040Z", "Z", "",
		"250102030405z", "250102030405+01a0"
	};
	static const char *const gt_ok[] = {
		"20250102030405Z", "20250102030405", "20250102030405+0100",
		"20250102030405-0530", "20250102030405+01",
		"20250102030405.5Z", "20250102030405,5Z", "20250102030405.5",
		"20250102030405,5", "20250102030405.123456789012Z",
		"20250102030405.5+0100", "20250102030405,5-01",
		"202501020304Z", "202501020304", "202501020304+0100",
		"2025010203Z", "2025010203", "2025010203+0100"
	};
	static const char *const gt_bad[] = {
		"20250102030405ZZ", "20250102030405Z ", "20250102030405Zjunk",
		"20250102030405Z+0100", "20250102030405+0100Z",
		"20250102030405+0100+0100", "20250102030405+0100 ",
		"20250102030405+010", "20250102030405+01000",
		"20250102030405.", "20250102030405,", "20250102030405.Z",
		"20250102030405.5 ", "20250102030405.5Zjunk",
		"20250102030405.5.5Z", "20250102030405.5,5Z",
		"20250102030405.5x", "20250102030405.5ZZ",
		"20250102030405.5+0100Z", "20250102030405 ",
		"202501020304Zjunk", "2025010203ZZ", "20250102Z", "",
		"20250102030405z", "20250102030405+01a0", "2025010203Z "
	};
	size_t i;

	for(i = 0; i < sizeof(utc_ok) / sizeof(utc_ok[0]); i++)
		expect(&asn_DEF_TUtc, utc_ok[i], 1);
	for(i = 0; i < sizeof(utc_bad) / sizeof(utc_bad[0]); i++)
		expect(&asn_DEF_TUtc, utc_bad[i], 0);
	for(i = 0; i < sizeof(gt_ok) / sizeof(gt_ok[0]); i++)
		expect(&asn_DEF_TGen, gt_ok[i], 1);
	for(i = 0; i < sizeof(gt_bad) / sizeof(gt_bad[0]); i++)
		expect(&asn_DEF_TGen, gt_bad[i], 0);
	return 0;
}
