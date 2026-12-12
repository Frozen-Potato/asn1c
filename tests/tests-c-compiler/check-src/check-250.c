/*
 * The XER REAL decoder reads exactly an XMLRealValue (X.680 21.6): a
 * "realnumber" (12.9), "-" and a "realnumber", or an empty-element special
 * value (BASIC-XER uses EmptyElementReal only, X.693 8.3.8; TextReal INF,
 * -INF and NaN are EXTENDED-XER only and are refused). A leading "+", a hexadecimal float, the C
 * library words (inf, nan, infinity in any case), a leading zero followed by
 * more digits, a "." without an integer part, trailing characters and a
 * zero that is not "0" or followed by a non-zero fraction digit are refused.
 * White-space around the value is kept. See 250-xer-real-strict-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>

/*
 * Not the libc isnan(): MSYS2 CLANG64 has an inline isnan() in math.h whose
 * unsigned arithmetic wraps by design, which trips
 * -fsanitize=unsigned-integer-overflow in the test.
 */
#undef isnan
#define isnan(x)    ((x) != (x))

#include <asn_application.h>
#include <REAL.h>
#include <NativeReal.h>
#include <Plain.h>
#include <Fx32.h>

/* Decodes <tag>text</tag>; returns 1 and the value on success, else 0 */
static int
dec(const asn_TYPE_descriptor_t *td, const char *text, double *out) {
	char buf[256];
	void *st = 0;
	asn_dec_rval_t rv;
	int ok;

	snprintf(buf, sizeof(buf), "<%s>%s</%s>", td->xml_tag, text,
	    td->xml_tag);
	rv = asn_decode(0, ATS_BASIC_XER, td, &st, buf, strlen(buf));
	ok = (rv.code == RC_OK);
	if(ok) {
		if(td == &asn_DEF_REAL) {
			if(asn_REAL2double((REAL_t *)st, out)) {
				fprintf(stderr, "\"%s\": no double\n", text);
				exit(EXIT_FAILURE);
			}
		} else if(td == &asn_DEF_Fx32) {
			*out = *(float *)st;
		} else {
			*out = *(double *)st;
		}
	}
	ASN_STRUCT_FREE(*td, st);
	return ok;
}

static void
good(const char *text, double expect) {
	const asn_TYPE_descriptor_t *tds[4];
	int i;
	tds[0] = &asn_DEF_Plain;
	tds[1] = &asn_DEF_NativeReal;
	tds[2] = &asn_DEF_Fx32;
	tds[3] = &asn_DEF_REAL;
	for(i = 0; i < 4; i++) {
		double v = 0;
		/* The float type holds only binary32 values */
		if(i == 2 && (float)expect != expect) continue;
		if(!dec(tds[i], text, &v)) {
			fprintf(stderr, "type %d: \"%s\" refused\n", i, text);
			exit(EXIT_FAILURE);
		}
		if(isnan(expect) ? !isnan(v) : v != expect) {
			fprintf(stderr, "type %d: \"%s\" read as %g\n", i, text, v);
			exit(EXIT_FAILURE);
		}
	}
}

static void
bad(const char *text) {
	const asn_TYPE_descriptor_t *tds[4];
	int i;
	tds[0] = &asn_DEF_Plain;
	tds[1] = &asn_DEF_NativeReal;
	tds[2] = &asn_DEF_Fx32;
	tds[3] = &asn_DEF_REAL;
	for(i = 0; i < 4; i++) {
		double v;
		if(dec(tds[i], text, &v)) {
			fprintf(stderr, "type %d: \"%s\" accepted as %g\n", i,
			    text, v);
			exit(EXIT_FAILURE);
		}
	}
}

/*
 * Not a double: refused by the types that hold a double; a REAL_t keeps the
 * digits of a base 10 value, also beyond the range of a double (X.680 21.3).
 */
static void
bad_double(const char *text) {
	const asn_TYPE_descriptor_t *tds[3];
	int i;
	REAL_t *st = 0;
	char buf[256];
	tds[0] = &asn_DEF_Plain;
	tds[1] = &asn_DEF_NativeReal;
	tds[2] = &asn_DEF_Fx32;
	for(i = 0; i < 3; i++) {
		double v;
		if(dec(tds[i], text, &v)) {
			fprintf(stderr, "type %d: \"%s\" accepted as %g\n", i,
			    text, v);
			exit(EXIT_FAILURE);
		}
	}
	snprintf(buf, sizeof(buf), "<REAL>%s</REAL>", text);
	assert(asn_decode(0, ATS_BASIC_XER, &asn_DEF_REAL, (void **)&st, buf,
	                  strlen(buf)).code == RC_OK);
	ASN_STRUCT_FREE(asn_DEF_REAL, st);
}

int
main(void) {
	/* realnumber (X.680 12.9) */
	good("0", 0.0);
	good("0.", 0.0);
	good("1", 1.0);
	good("1.", 1.0);
	good("10", 10.0);
	good("1.5", 1.5);
	good("0.5", 0.5);
	good("0.05", 0.05);
	good("0.0001", 0.0001);
	good("0.50", 0.5);
	good("0.5E2", 50.0);
	good("100.25", 100.25);
	good("1E5", 1e5);
	good("1e5", 1e5);
	good("1E+5", 1e5);
	good("1E-5", 1e-5);
	good("1.5E05", 150000.0);
	good("1.5E+05", 150000.0);
	good("1.0E0", 1.0);
	good("1.E2", 100.0);
	good("123456789", 123456789.0);
	/* "-" realnumber */
	good("-1", -1.0);
	good("-1.5", -1.5);
	good("-0.5", -0.5);
	good("-1.5E-3", -1.5e-3);
	{
		double v = 1.0;
		assert(dec(&asn_DEF_REAL, "-0", &v));
		assert(v == 0.0 && signbit(v));	/* minus zero */
		v = -1.0;
		assert(dec(&asn_DEF_REAL, "0", &v));
		assert(v == 0.0 && !signbit(v));
	}
	/* White-space around the value is kept */
	good(" 1.5 ", 1.5);
	good("\n\t1.5\r\n", 1.5);
	good(" -1.5", -1.5);
	/* EmptyElementReal */
	good("<PLUS-INFINITY/>", INFINITY);
	good("<MINUS-INFINITY/>", -INFINITY);
	good("<NOT-A-NUMBER/>", NAN);

	/* A leading plus */
	bad("+1");
	bad("+0");
	bad("+1.5");
	bad("+1E5");
	bad("1E++5");
	bad("1E+-5");
	bad("-+1");
	bad("--1");
	/* Hexadecimal floats */
	bad("0x1p3");
	bad("0X1P3");
	bad("0x10");
	bad("-0x1p3");
	bad("0x.8");
	/* C library words */
	bad("inf");
	bad("Inf");
	bad("INFINITY");
	bad("infinity");
	bad("Infinity");
	bad("-inf");
	bad("-infinity");
	/* TextReal is only for EXTENDED-XER (X.693 8.3.8, 34.3 e) */
	bad("INF");
	bad("-INF");
	bad("NaN");
	bad(" INF ");
	bad("+INF");
	bad("nan");
	bad("NAN");
	bad("-NaN");
	bad("+NaN");
	bad("NaN(1)");
	bad("nan(0x1)");
	bad("INF1");
	bad("INF INF");
	/* Trailing and embedded garbage */
	bad("1.5x");
	bad("1.5 x");
	bad("1.5.");
	bad("1..5");
	bad("1.5.5");
	bad("1 5");
	bad("1.5E5.0");
	bad("1,5");
	bad("1_0");
	bad("1.5f");
	bad("1.5L");
	bad("- 1");
	bad("-");
	bad("");
	bad("   ");
	/* No integer part, no exponent digits */
	bad(".");
	bad(".5");
	bad("-.5");
	bad("1e");
	bad("1E+");
	bad("1E-");
	bad("E5");
	bad("e5");
	bad("-E5");
	/* Leading zero (12.9) */
	bad("00");
	bad("01");
	bad("007.5");
	bad("00.5");
	bad("-01");
	bad("-00");
	bad("0.0");
	bad("-0.0");
	bad("0.00");
	bad("0.000");
	bad("0.0E5");
	bad("0E5");
	bad("0e0");
	bad("0.E5");
	/* Other white-space is not XML white-space */
	bad("\f1.5");
	bad("\v1.5");
	bad("1.5\f");
	/* Not a double: refused by the double types */
	bad_double("1E400");
	bad_double("-1E400");
	bad_double("1E-400");
	/* Special elements with extra text */
	bad("<PLUS-INFINITY/>1");
	bad("<plus-infinity/>");
	bad("<NOT-A-NUMBER>");
	bad("<INF/>");

	printf("PASS: check-250\n");
	return 0;
}
