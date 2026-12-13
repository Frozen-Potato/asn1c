/*
 * JER REAL (X.697 23). A base 10 value is the JSON object
 * {"base10Value": number} (23.1.5, 23.4) unless the effective value
 * constraint of the base includes only 10 (23.1.4), where it is a JSON
 * number (23.3). A base 2 value and zero are a JSON number (23.1.2), the
 * special values JSON strings (23.2). A decoder accepts every alternative
 * (6.3), so the object is read for every REAL type. The digits of a base 10
 * value are kept (X.690 8.5.8), not turned into a double. A REAL_t is made
 * here from its content octets; the value is a double only in a native type.
 * See 257-jer-real-base10value-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <REAL.h>
#include <Plain.h>
#include <Dbl.h>
#include <F32.h>
#include <Ten.h>
#include <Two.h>
#include <Either.h>
#include <ZeroOr10.h>
#include <Ten1p5.h>
#include <TenIsect.h>
#include <TenExt.h>
#include <TenExc.h>
#include <Holder.h>

/* Not the C library's isnan(): some of them are inline functions (MSYS2) */
#define	DNAN(x)	((x) != (x))

static int
dec(const asn_TYPE_descriptor_t *td, const char *text, void **st) {
	asn_dec_rval_t rv;
	*st = 0;
	rv = asn_decode(0, ATS_JER, td, st, text, strlen(text));
	/* Text left over after the value is not a value either */
	if(rv.code != RC_OK || rv.consumed != strlen(text)) {
		ASN_STRUCT_FREE(*td, *st);
		*st = 0;
		return 0;
	}
	return 1;
}

static int
dec_ok(const asn_TYPE_descriptor_t *td, const char *text) {
	void *st;
	int r = dec(td, text, &st);
	ASN_STRUCT_FREE(*td, st);
	return r;
}

/* Encode as JER (minified or not) into a static buffer */
static const char *
enc(const asn_TYPE_descriptor_t *td, const void *st, int minified) {
	static char buf[512];
	asn_enc_rval_t er = asn_encode_to_buffer(0,
		minified ? ATS_JER_MINIFIED : ATS_JER, td, st, buf,
		sizeof(buf) - 1);
	assert(er.encoded >= 0 && (size_t)er.encoded < sizeof(buf));
	buf[er.encoded] = 0;
	return buf;
}

/* A REAL_t with the given content octets (first octet, then text) */
static REAL_t *
make_real(int first, const char *text) {
	REAL_t *r = (REAL_t *)calloc(1, sizeof(*r));
	size_t n = strlen(text);
	assert(r);
	r->buf = (uint8_t *)malloc(n + 2);
	assert(r->buf);
	r->buf[0] = (uint8_t)first;
	memcpy(r->buf + 1, text, n);
	r->buf[n + 1] = 0;
	r->size = n + 1;
	return r;
}

#define	EXPECT(td, st, minified, exp)					\
	do {								\
		const char *got = enc(td, st, minified);		\
		if(strcmp(got, exp)) {					\
			fprintf(stderr, "line %d: got [%s] expected [%s]\n", \
				__LINE__, got, exp);			\
			exit(EXIT_FAILURE);				\
		}							\
	} while(0)

/* Decode text into td, encode it minified: must give exp */
#define	ROUND(td, text, exp)						\
	do {								\
		void *st_;						\
		if(!dec(td, text, &st_)) {				\
			fprintf(stderr, "line %d: refused [%s]\n", __LINE__, text); \
			exit(EXIT_FAILURE);				\
		}							\
		EXPECT(td, st_, 1, exp);				\
		ASN_STRUCT_FREE(*(td), st_);				\
	} while(0)

#define	ACCEPT(td, text)						\
	do { if(!dec_ok(td, text)) {					\
		fprintf(stderr, "line %d: refused [%s]\n", __LINE__, text); \
		exit(EXIT_FAILURE); } } while(0)
#define	REFUSE(td, text)						\
	do { if(dec_ok(td, text)) {					\
		fprintf(stderr, "line %d: accepted [%s]\n", __LINE__, text); \
		exit(EXIT_FAILURE); } } while(0)

static void
check_encoder(void) {
	REAL_t *r;
	double d;

	/* Unconstrained base: a base 10 value is the object (23.1.5) */
	r = make_real(0x03, "1.5E+3");
	EXPECT(&asn_DEF_Plain, r, 1, "{\"base10Value\":1.5E3}");
	EXPECT(&asn_DEF_Plain, r, 0, "{\n    \"base10Value\": 1.5E3\n}");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	/* NR1: spaces, plus sign and leading zeros are not JSON */
	r = make_real(0x01, "  +0012");
	EXPECT(&asn_DEF_Plain, r, 1, "{\"base10Value\":12}");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	r = make_real(0x01, "-5");
	EXPECT(&asn_DEF_Plain, r, 1, "{\"base10Value\":-5}");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	/* NR2: decimal comma, missing digits */
	r = make_real(0x02, ",5");
	EXPECT(&asn_DEF_Plain, r, 1, "{\"base10Value\":0.5}");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	r = make_real(0x02, "12.");
	EXPECT(&asn_DEF_Plain, r, 1, "{\"base10Value\":12}");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	r = make_real(0x02, "-0007,250");
	EXPECT(&asn_DEF_Plain, r, 1, "{\"base10Value\":-7.250}");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	/* NR3 */
	r = make_real(0x03, "-1.50E-2");
	EXPECT(&asn_DEF_Plain, r, 1, "{\"base10Value\":-1.50E-2}");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	/* More digits than a double has are kept */
	r = make_real(0x02, "0.12345678901234567890123");
	EXPECT(&asn_DEF_Plain, r, 1,
		"{\"base10Value\":0.12345678901234567890123}");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);

	/* Base 10 only (23.1.4): the number, with the same digits */
	r = make_real(0x03, "1.5E+3");
	EXPECT(&asn_DEF_Ten, r, 1, "1.5E3");
	ASN_STRUCT_FREE(asn_DEF_Ten, r);
	r = make_real(0x02, "0.12345678901234567890123");
	EXPECT(&asn_DEF_Ten, r, 1, "0.12345678901234567890123");
	ASN_STRUCT_FREE(asn_DEF_Ten, r);
	/* A base that may be 2 or 10: the object */
	r = make_real(0x01, "42");
	EXPECT(&asn_DEF_Either, r, 1, "{\"base10Value\":42}");
	ASN_STRUCT_FREE(asn_DEF_Either, r);

	/* Base 2, zero and the special values: as before (23.1.1, 23.1.2) */
	r = (REAL_t *)calloc(1, sizeof(*r));
	assert(r && asn_double2REAL(r, 0.5) == 0);
	EXPECT(&asn_DEF_Plain, r, 1, "0.5");
	EXPECT(&asn_DEF_Either, r, 1, "0.5");
	assert(asn_double2REAL(r, 0.0) == 0);
	EXPECT(&asn_DEF_Plain, r, 1, "0.0");
	assert(asn_double2REAL(r, -0.0) == 0);
	EXPECT(&asn_DEF_Plain, r, 1, "\"-0\"");
	d = 1.0; d = d / (d - d);	/* infinity */
	assert(asn_double2REAL(r, d) == 0);
	EXPECT(&asn_DEF_Plain, r, 1, "\"INF\"");
	assert(asn_double2REAL(r, -d) == 0);
	EXPECT(&asn_DEF_Plain, r, 1, "\"-INF\"");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	/* A decimal zero is the number zero, not an object (23.1.2) */
	r = make_real(0x01, "0");
	EXPECT(&asn_DEF_Plain, r, 1, "0.0");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
	r = make_real(0x03, "0.0E+5");
	EXPECT(&asn_DEF_Plain, r, 1, "0.0");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
}

/* X.697 7.2, 23.1.3, 23.1.4: when is the base "only 10" */
static void
check_visible(void) {
	REAL_t *r = make_real(0x03, "1.5E+3");
	/* 7.2.1 b: a visible special value (0) in a union: base 2 is there */
	EXPECT(&asn_DEF_ZeroOr10, r, 1, "{\"base10Value\":1.5E3}");
	/* 7.2.5: a union with another single value is not visible at all */
	EXPECT(&asn_DEF_Ten1p5, r, 1, "{\"base10Value\":1.5E3}");
	/* 7.2.2 g: an extensible base constraint is not visible */
	EXPECT(&asn_DEF_TenExt, r, 1, "{\"base10Value\":1.5E3}");
	/* 7.2.4: the part that is not visible is ignored: base 10 only */
	EXPECT(&asn_DEF_TenIsect, r, 1, "1.5E3");
	/* 7.2.6: EXCEPT is ignored */
	EXPECT(&asn_DEF_TenExc, r, 1, "1.5E3");
	EXPECT(&asn_DEF_Ten, r, 1, "1.5E3");
	ASN_STRUCT_FREE(asn_DEF_Plain, r);
}

static void
check_native(void) {
	void *st;
	double *dp;

	/* A native double has base 2: the number, as before */
	assert(dec(&asn_DEF_Dbl, "{\"base10Value\": 0.5}", &st));
	dp = (double *)st;
	assert(*dp == 0.5);
	EXPECT(&asn_DEF_Dbl, st, 1, "0.5");
	ASN_STRUCT_FREE(asn_DEF_Dbl, st);
	assert(dec(&asn_DEF_Dbl, "{\"base10Value\":1E2}", &st));
	assert(*(double *)st == 100.0);
	EXPECT(&asn_DEF_Dbl, st, 1, "100.0");
	ASN_STRUCT_FREE(asn_DEF_Dbl, st);
	assert(dec(&asn_DEF_Dbl, "0.5", &st));
	EXPECT(&asn_DEF_Dbl, st, 0, "0.5");
	ASN_STRUCT_FREE(asn_DEF_Dbl, st);
	/* The binary32 type (X.680 21.5) refuses a non float in either form */
	ACCEPT(&asn_DEF_F32, "{\"base10Value\": 0.5}");
	ACCEPT(&asn_DEF_F32, "0.5");
	REFUSE(&asn_DEF_F32, "{\"base10Value\": 0.1}");
	REFUSE(&asn_DEF_F32, "0.1");
	REFUSE(&asn_DEF_F32, "{\"base10Value\": 16777217}");
	assert(!DNAN(0.5));
}

static void
check_decoder(void) {
	/* Both alternatives for every REAL type (X.697 6.3) */
	ACCEPT(&asn_DEF_Plain, "1.5");
	ACCEPT(&asn_DEF_Plain, "{\"base10Value\": 1.5}");
	ACCEPT(&asn_DEF_Ten, "1.5");
	ACCEPT(&asn_DEF_Ten, "{\"base10Value\": 1.5}");
	ACCEPT(&asn_DEF_Two, "1.5");
	ACCEPT(&asn_DEF_Two, "{\"base10Value\": 1.5}");
	ACCEPT(&asn_DEF_Either, "{\"base10Value\": 1.5}");
	/* JSON whitespace around and inside; escapes in the member name */
	ACCEPT(&asn_DEF_Plain, " \t\r\n{ \n\"base10Value\"\t:\r 7 } \n");
	ACCEPT(&asn_DEF_Plain, "{\"base10\\u0056alue\":7}");
	ACCEPT(&asn_DEF_Plain, "{\"\\u0062ase10Value\":7}");
	ACCEPT(&asn_DEF_Plain, "{\"base10Value\":-7.25e-3}");
	ACCEPT(&asn_DEF_Plain, "{\"base10Value\":0}");
	ACCEPT(&asn_DEF_Plain, "{\"base10Value\":1.7976931348623157E308}");

	/* The digits are kept in the decoded value */
	ROUND(&asn_DEF_Plain, "{\"base10Value\": 1.50e+3}", "{\"base10Value\":1.50E3}");
	ROUND(&asn_DEF_Plain, "{\"base10Value\":15e2}", "{\"base10Value\":15.0E2}");
	ROUND(&asn_DEF_Plain, "{\"base10Value\":-0.10}", "{\"base10Value\":-0.10}");
	ROUND(&asn_DEF_Plain, "{\"base10Value\":123}", "{\"base10Value\":123}");
	ROUND(&asn_DEF_Plain,
		"{\"base10Value\":3.14159265358979323846264338327950288}",
		"{\"base10Value\":3.14159265358979323846264338327950288}");
	ROUND(&asn_DEF_Ten, "{\"base10Value\":2.5E1}", "2.5E1");
	ROUND(&asn_DEF_Either, "{\"base10Value\":2.5E1}",
		"{\"base10Value\":2.5E1}");
	/* The number form is a base 2 value, as before */
	ROUND(&asn_DEF_Plain, "1.5", "1.5");
	ROUND(&asn_DEF_Plain, "0", "0.0");
	ROUND(&asn_DEF_Plain, "{\"base10Value\":0}", "0.0");
	ROUND(&asn_DEF_Plain, "\"-INF\"", "\"-INF\"");
	ROUND(&asn_DEF_Plain, "\"NaN\"", "\"NaN\"");

	/* Refusals */
	REFUSE(&asn_DEF_Plain, "{}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":1,\"base10Value\":2}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":1,\"x\":2}");
	REFUSE(&asn_DEF_Plain, "{\"x\":1}");
	REFUSE(&asn_DEF_Plain, "{\"Base10Value\":1}");
	REFUSE(&asn_DEF_Plain, "{\"base10value\":1}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":\"1.5\"}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":\"INF\"}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":true}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":null}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":[1]}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":{\"base10Value\":1}}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":01}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":+1}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":1.}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":.5}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":1e}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":1,}");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":1} x");
	REFUSE(&asn_DEF_Plain, "{\"base10Value\":1");
	REFUSE(&asn_DEF_Plain, "{base10Value:1}");
	REFUSE(&asn_DEF_Plain, "[1.5]");
	/*
	 * Out of the range of a double: a number is a base 2 value, read exactly
	 * when it is a dyadic fraction (1E400 is, check-434) and refused when it is
	 * not (1E-400); the base10Value object is a base 10 value held by its
	 * digits (X.680 21.3; check-338).
	 */
	REFUSE(&asn_DEF_Plain, "1E-400");
}

static void
check_holder(void) {
	void *st;
	const char *in =
		"{\"a\":{\"base10Value\":1.5},\"b\":2.5E1,"
		"\"c\":{\"base10Value\":7},\"d\":{\"base10Value\":1E3}}";
	/* b is Ten, whose base is 10 only: a JSON number is a base 10 value
	 * (X.697 23.1.4), whose digits are kept, so it comes back as 2.5E1 */
	/* The constraint of the member decides, whatever the member's type */
	assert(dec(&asn_DEF_Holder, in, &st));
	EXPECT(&asn_DEF_Holder, st, 1,
		"{\"a\":{\"base10Value\":1.5},\"b\":2.5E1,"
		"\"c\":7,\"d\":{\"base10Value\":1.0E3}}");
	ASN_STRUCT_FREE(asn_DEF_Holder, st);
	assert(dec(&asn_DEF_Holder, "{\"a\":2.5,\"b\":{\"base10Value\":3},"
		"\"c\":4}", &st));
	EXPECT(&asn_DEF_Holder, st, 1, "{\"a\":2.5,\"b\":3,\"c\":4}");
	ASN_STRUCT_FREE(asn_DEF_Holder, st);
}

int
main(void) {
	check_encoder();
	check_visible();
	check_native();
	check_decoder();
	check_holder();
	printf("PASS: check-257\n");
	return 0;
}
