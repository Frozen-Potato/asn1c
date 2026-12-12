/*
 * A REAL (WITH COMPONENTS { mantissa, base, exponent }) restriction is
 * enforced by asn_check_constraints() (X.680 21.3, 21.5, 51.8.9):
 * - a finite non-zero value belongs to the type if it can be written as
 *   M x B^E, B being a permitted base and M and E in their ranges; the
 *   zero, the infinities and NOT-A-NUMBER do not (21.5 NOTE 2), unless
 *   they are added by a union;
 * - serial constraints intersect, an extensible constraint refuses nothing;
 * - the same under -fwide-types, where the unnarrowed types are REAL_t.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <float.h>

#include <Rb10.h>
#include <Rb2.h>
#include <Rnar.h>
#include <Rmant.h>
#include <Rf32.h>
#include <Rf64.h>
#include <Rzero.h>
#include <Rspec.h>
#include <Rext.h>
#include <Rplain.h>

static volatile double zero = 0.0;	/* Keeps the compiler from folding */

static int
holds(const asn_TYPE_descriptor_t *td, const void *sptr) {
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, sptr, errbuf, &errlen) == 0;
}

/* Decode the XER text of a value of td and tell whether it satisfies td. */
static int
xer_holds(const asn_TYPE_descriptor_t *td, const char *text) {
	char xml[256];
	void *st = 0;
	asn_dec_rval_t rv;
	int r;

	snprintf(xml, sizeof(xml), "<%s>%s</%s>", td->xml_tag, text, td->xml_tag);
	rv = xer_decode(0, td, &st, xml, strlen(xml));
	if(rv.code != RC_OK) {
		/*
		 * A float-stored type refuses text that is not exactly a float
		 * (0.1): that is not a value of the type either (X.680 21.5).
		 */
		ASN_STRUCT_FREE(*td, st);
		return 0;
	}
	r = holds(td, st);
	ASN_STRUCT_FREE(*td, st);
	return r;
}

struct xcase {
	const asn_TYPE_descriptor_t *td;
	const char *text;
	int expect;
};

#define	X(td, text, expect)	{ &asn_DEF_##td, text, expect }

static const struct xcase xcases[] = {
	/* base 10, mantissa +-1000000, exponent -20..20 */
	X(Rb10, "1.5", 1),
	X(Rb10, "-1.5", 1),
	X(Rb10, "1000000", 1),
	X(Rb10, "-1000000", 1),
	X(Rb10, "1234567", 0),
	X(Rb10, "12345678", 0),
	X(Rb10, "-12345678", 0),
	X(Rb10, "1E20", 1),
	X(Rb10, "1E21", 1),	/* 10 x 10^20 */
	X(Rb10, "1E26", 1),	/* 1000000 x 10^20 */
	X(Rb10, "1E27", 0),
	X(Rb10, "1E30", 0),
	X(Rb10, "1E-20", 1),
	X(Rb10, "1E-21", 0),
	X(Rb10, "1E-30", 0),
	X(Rb10, "123456E-25", 0),	/* Needs the exponent -25 */
	X(Rb10, "0", 0),
	X(Rb10, "-0", 0),
	X(Rb10, "<PLUS-INFINITY/>", 0),
	X(Rb10, "<MINUS-INFINITY/>", 0),
	X(Rb10, "<NOT-A-NUMBER/>", 0),
	/* base 2, mantissa +-1000, exponent -10..10 */
	X(Rb2, "0.5", 1),
	X(Rb2, "1000", 1),
	X(Rb2, "1001", 0),
	X(Rb2, "1024", 1),
	X(Rb2, "2048", 1),	/* 2 x 2^10 */
	X(Rb2, "524288", 1),	/* 512 x 2^10 */
	X(Rb2, "1048576", 0),	/* 1024 x 2^10 */
	X(Rb2, "0.0009765625", 1),	/* 2^-10 */
	X(Rb2, "0.00048828125", 0),	/* 2^-11 */
	X(Rb2, "0.1", 0),	/* Not near a short binary fraction */
	X(Rb2, "0", 0),
	/* serial: base 2, mantissa +-10, exponent -4..4 */
	X(Rnar, "8", 1),
	X(Rnar, "32", 1),	/* 2 x 2^4 */
	X(Rnar, "160", 1),	/* 10 x 2^4 */
	X(Rnar, "176", 0),	/* 11 x 2^4 */
	X(Rnar, "0.0625", 1),
	X(Rnar, "0.03125", 0),
	X(Rnar, "1024", 0),
	/* only mantissa +-9, any base */
	X(Rmant, "9", 1),
	X(Rmant, "-9", 1),
	X(Rmant, "10", 1),	/* 1 x 10^1 */
	X(Rmant, "1E300", 1),
	X(Rmant, "1E-300", 1),
	X(Rmant, "0.1", 1),	/* 1 x 10^-1 */
	X(Rmant, "12345678", 0),
	X(Rmant, "0", 0),
	/* 0 added by a union */
	X(Rzero, "0", 1),
	X(Rzero, "-0", 0),
	X(Rzero, "1.5", 1),
	X(Rzero, "99999", 1),
	X(Rzero, "100001", 0),
	X(Rzero, "<PLUS-INFINITY/>", 0),
	X(Rzero, "<NOT-A-NUMBER/>", 0),
	/* special values added by a union */
	X(Rspec, "<PLUS-INFINITY/>", 1),
	X(Rspec, "<MINUS-INFINITY/>", 0),
	X(Rspec, "<NOT-A-NUMBER/>", 1),
	X(Rspec, "0", 0),
	X(Rspec, "5", 1),
	X(Rspec, "100", 1),
	X(Rspec, "1000", 1),	/* 10 x 10^2: any mantissa */
	X(Rspec, "0.5", 0),	/* Needs the exponent -1 */
	/* extensible: nothing is refused; unconstrained too */
	X(Rext, "3.14", 1),
	X(Rext, "0", 1),
	X(Rplain, "1E300", 1),
	X(Rplain, "0", 1),
	X(Rplain, "<NOT-A-NUMBER/>", 1),
};

int
main(void) {
	size_t i;
	double nan = zero / zero;
	double inf = 1.0 / zero;
	REAL_t real;
	int rc;

	for(i = 0; i < sizeof(xcases) / sizeof(xcases[0]); i++) {
		int got = xer_holds(xcases[i].td, xcases[i].text);
		if(got != xcases[i].expect) {
			fprintf(stderr, "%s %s: satisfied=%d, expected %d\n",
				xcases[i].td->name, xcases[i].text, got,
				xcases[i].expect);
			exit(EXIT_FAILURE);
		}
	}

	/* A REAL_t made from a native value (a binary encoding) */
	memset(&real, 0, sizeof(real));
	rc = asn_double2REAL(&real, 1.5);
	assert(rc == 0);
	/* a base 2 value is no value of a type restricted to base 10 (21.5 NOTE 2) */
	assert(!holds(&asn_DEF_Rb10, &real));
	assert(holds(&asn_DEF_Rmant, &real));
	rc = asn_double2REAL(&real, 1E30);
	assert(rc == 0);
	assert(!holds(&asn_DEF_Rb10, &real));
	/* the base 2 value 1E30 is M x 2^E only with a large M (X.680 21.3 NOTE) */
	assert(!holds(&asn_DEF_Rmant, &real));
	rc = asn_double2REAL(&real, 12345678.0);
	assert(rc == 0);
	assert(!holds(&asn_DEF_Rb10, &real));
	assert(!holds(&asn_DEF_Rmant, &real));
	rc = asn_double2REAL(&real, 0.0);
	assert(rc == 0);
	assert(!holds(&asn_DEF_Rb10, &real));
	rc = asn_double2REAL(&real, inf);
	assert(rc == 0);
	assert(!holds(&asn_DEF_Rb10, &real));
	assert(holds(&asn_DEF_Rspec, &real));
	rc = asn_double2REAL(&real, nan);
	assert(rc == 0);
	assert(!holds(&asn_DEF_Rb10, &real));
	assert(holds(&asn_DEF_Rspec, &real));
	ASN_STRUCT_RESET(asn_DEF_REAL, &real);

	printf("OK\n");
	return 0;
}
