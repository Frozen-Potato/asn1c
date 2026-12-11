/*
 * REAL value ranges and single values are enforced by asn_check_constraints()
 * (see 308-real-range-constraint-OK.asn1), a REAL_t under -fwide-types: closed and open ends, MIN and MAX,
 * unions, serial application, intersection, EXCEPT, the special values and
 * the two zeros, in the order of X.680 51.4.2 NOTE.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Closed.h>
#include <Open.h>
#include <OpenLow.h>
#include <OpenHigh.h>
#include <Below.h>
#include <Above.h>
#include <Single.h>
#include <Union.h>
#include <Except.h>
#include <Zeros.h>
#include <NegOnly.h>
#include <MinusInf.h>
#include <Nan.h>
#include <InfOr.h>
#include <Serial.h>
#include <Inter.h>
#include <Mixed.h>
#include <Sub.h>
#include <Ext.h>
#include <Rec.h>

/* the specials are made at run time: no constant expression divides by zero */
static double
special(int which) {
	volatile double zero = 0.0;
	switch(which) {
	case 0: return -1.0 / zero;	/* MINUS-INFINITY */
	case 1: return 1.0 / zero;	/* PLUS-INFINITY */
	case 2: return zero / zero;	/* NOT-A-NUMBER */
	default: return -zero;		/* minus zero */
	}
}
#define MINF special(0)
#define PINF special(1)
#define NAN_ special(2)
#define MZERO special(3)

static int
check_d(const asn_TYPE_descriptor_t *td, double d) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	REAL_t v;
	int ok;
	memset(&v, 0, sizeof(v));
	assert(asn_double2REAL(&v, d) == 0);
	ok = asn_check_constraints(td, &v, errbuf, &errlen) == 0;
	free(v.buf);
	return ok;
}

/*
 * A single value is the base 10 value (X.680 21.8), and the base 2 value of
 * the same number is another abstract value (21.3 NOTE): the value of a
 * single value constraint is made from its text, ACCEPT10 and REFUSE10, and
 * the double (a base 2 value) is refused by it. A value range is by number.
 */
static int
check_t(const asn_TYPE_descriptor_t *td, const char *text) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	REAL_t v;
	int ok;
	memset(&v, 0, sizeof(v));
	assert(asn_REAL_set_decimal(&v, text, strlen(text)) == 0);
	ok = asn_check_constraints(td, &v, errbuf, &errlen) == 0;
	free(v.buf);
	return ok;
}

#define ACCEPT10(td, t) do { \
	if(!check_t(&asn_DEF_##td, (t))) { \
		fprintf(stderr, "%s: %s must be accepted\n", #td, (t)); \
		abort(); } } while(0)
#define REFUSE10(td, t) do { \
	if(check_t(&asn_DEF_##td, (t))) { \
		fprintf(stderr, "%s: %s must be refused\n", #td, (t)); \
		abort(); } } while(0)

#define ACCEPT(td, d) do { \
	if(!check_d(&asn_DEF_##td, (d))) { \
		fprintf(stderr, "%s: %g must be accepted\n", #td, (double)(d)); \
		abort(); } } while(0)
#define REFUSE(td, d) do { \
	if(check_d(&asn_DEF_##td, (d))) { \
		fprintf(stderr, "%s: %g must be refused\n", #td, (double)(d)); \
		abort(); } } while(0)

int
main(void) {
	/* (1.5..25) */
	ACCEPT(Closed, 1.5); ACCEPT(Closed, 2.0); ACCEPT(Closed, 25.0);
	REFUSE(Closed, 1.4999); REFUSE(Closed, 25.0001); REFUSE(Closed, 0.0);
	REFUSE(Closed, -2.0); REFUSE(Closed, MINF); REFUSE(Closed, PINF);
	REFUSE(Closed, NAN_);

	/* (1.5<..<2.5) */
	REFUSE(Open, 1.5); ACCEPT(Open, 2.0); REFUSE(Open, 2.5);
	ACCEPT(Open, 1.5000001); ACCEPT(Open, 2.4999999);
	REFUSE(OpenLow, 1.5); ACCEPT(OpenLow, 2.5); REFUSE(OpenLow, 2.6);
	ACCEPT(OpenHigh, 1.5); REFUSE(OpenHigh, 2.5); REFUSE(OpenHigh, 1.4);

	/* (MIN..-1.5): MINUS-INFINITY is the least value */
	ACCEPT(Below, -1.5); ACCEPT(Below, -100.0); ACCEPT(Below, MINF);
	REFUSE(Below, -1.0); REFUSE(Below, 0.0); REFUSE(Below, PINF);
	REFUSE(Below, NAN_);

	/* (1.5..MAX): PLUS-INFINITY and NOT-A-NUMBER are above all numbers */
	ACCEPT(Above, 1.5); ACCEPT(Above, 1e300); ACCEPT(Above, PINF);
	ACCEPT(Above, NAN_);
	REFUSE(Above, 1.0); REFUSE(Above, MINF);

	/* (2.5) */
	ACCEPT10(Single, "2.5"); REFUSE10(Single, "2.4"); REFUSE10(Single, "-2.5");
	REFUSE(Single, NAN_);
	REFUSE(Single, 2.5);	/* the base 2 value 2.5 */

	/* (1.5 | 3.5 | 10..20.5) */
	ACCEPT10(Union, "1.5"); ACCEPT10(Union, "3.5"); ACCEPT(Union, 10.0);
	ACCEPT(Union, 20.5); ACCEPT(Union, 15.0);
	REFUSE(Union, 1.5); REFUSE(Union, 3.5);	/* base 2 values */
	REFUSE(Union, 2.0); REFUSE(Union, 9.9); REFUSE(Union, 21.0);

	/* (1.5..9.5 EXCEPT 2.5..3.5) */
	ACCEPT(Except, 1.5); ACCEPT(Except, 2.4); ACCEPT(Except, 3.6);
	ACCEPT(Except, 9.5);
	REFUSE(Except, 2.5); REFUSE(Except, 3.0); REFUSE(Except, 3.5);
	REFUSE(Except, 9.6); REFUSE(Except, 1.0);

	/* (-0..0): minus zero is below plus zero, both are the ends */
	ACCEPT(Zeros, MZERO); ACCEPT(Zeros, 0.0);
	REFUSE(Zeros, 1e-300); REFUSE(Zeros, -1e-300);

	/* (-1.5..<-0): minus zero is not in */
	ACCEPT(NegOnly, -1.5); ACCEPT(NegOnly, -1e-300);
	REFUSE(NegOnly, MZERO); REFUSE(NegOnly, 0.0); REFUSE(NegOnly, -1.6);

	/* (MINUS-INFINITY..-1.5) */
	ACCEPT(MinusInf, MINF); ACCEPT(MinusInf, -1.5); ACCEPT(MinusInf, -9.0);
	REFUSE(MinusInf, -1.0); REFUSE(MinusInf, PINF);

	/* (NOT-A-NUMBER) */
	ACCEPT(Nan, NAN_);
	REFUSE(Nan, 0.0); REFUSE(Nan, PINF); REFUSE(Nan, MINF);

	/* (PLUS-INFINITY | 0.5) */
	ACCEPT(InfOr, PINF); ACCEPT10(InfOr, "0.5"); REFUSE(InfOr, 0.5);
	REFUSE(InfOr, MINF); REFUSE(InfOr, 0.0); REFUSE(InfOr, NAN_);

	/* (1.5..9.5)(2.5..20.5): serial application is an intersection */
	ACCEPT(Serial, 2.5); ACCEPT(Serial, 9.5);
	REFUSE(Serial, 2.0); REFUSE(Serial, 10.0);

	/* (1.5..9.5 ^ 5.5..20.5) */
	ACCEPT(Inter, 5.5); ACCEPT(Inter, 9.5);
	REFUSE(Inter, 5.0); REFUSE(Inter, 10.0);

	/* (0..1.5): an integer end and a real end */
	ACCEPT(Mixed, 0.0); ACCEPT(Mixed, 1.5); ACCEPT(Mixed, 0.75);
	REFUSE(Mixed, 1.6); REFUSE(Mixed, -0.1); REFUSE(Mixed, MZERO);

	/* Closed (2..3) */
	ACCEPT(Sub, 2.0); ACCEPT(Sub, 3.0);
	REFUSE(Sub, 1.9); REFUSE(Sub, 3.1);

	/* an extensible range: values beyond the root are not refused */
	ACCEPT(Ext, 5.0); ACCEPT(Ext, 100.0);

	/* a component of a SEQUENCE */
	{
		Rec_t r;
		REAL_t b;
		char errbuf[128];
		size_t errlen = sizeof(errbuf);
		memset(&r, 0, sizeof(r));
		memset(&b, 0, sizeof(b));
		assert(asn_double2REAL(&r.a, 2.0) == 0);
		assert(asn_check_constraints(&asn_DEF_Rec, &r, errbuf, &errlen) == 0);
		free(r.a.buf);
		memset(&r.a, 0, sizeof(r.a));
		assert(asn_double2REAL(&r.a, 30.0) == 0);
		errlen = sizeof(errbuf);
		assert(asn_check_constraints(&asn_DEF_Rec, &r, errbuf, &errlen) != 0);
		free(r.a.buf);
		memset(&r.a, 0, sizeof(r.a));
		assert(asn_double2REAL(&r.a, 2.0) == 0);
		assert(asn_double2REAL(&b, 3.0) == 0);
		r.b = &b;
		errlen = sizeof(errbuf);
		assert(asn_check_constraints(&asn_DEF_Rec, &r, errbuf, &errlen) != 0);
		free(b.buf);
		memset(&b, 0, sizeof(b));
		assert(asn_double2REAL(&b, 2.5) == 0);	/* base 2: not 2.5 */
		errlen = sizeof(errbuf);
		assert(asn_check_constraints(&asn_DEF_Rec, &r, errbuf, &errlen) != 0);
		assert(asn_REAL_set_decimal(&b, "2.5", 3) == 0);	/* base 10 */
		errlen = sizeof(errbuf);
		assert(asn_check_constraints(&asn_DEF_Rec, &r, errbuf, &errlen) == 0);
		free(b.buf);
		free(r.a.buf);
	}

	printf("OK\n");
	return 0;
}
