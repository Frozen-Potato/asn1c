/*
 * A REAL (WITH COMPONENTS { mantissa, base, exponent }) restriction is
 * enforced by asn_check_constraints() (X.680 21.3, 21.5, 51.8.9):
 * - a finite non-zero value belongs to the type if it can be written as
 *   M x B^E, B being a permitted base and M and E in their ranges; the
 *   zero, the infinities and NOT-A-NUMBER do not (21.5 NOTE 2), unless
 *   they are added by a union;
 * - serial constraints intersect, an extensible constraint refuses nothing;
 * - members and elements are checked, and so are float and double types.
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
#include <Rseq.h>
#include <Rlist.h>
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
	double negzero = -zero;
	Rb10_t b10;
	Rf32_t f32;
	Rf64_t f64;
	Rzero_t rz;
	Rspec_t rs;
	Rseq_t seq;
	Rlist_t *list;
	Rb10_t *el;

	for(i = 0; i < sizeof(xcases) / sizeof(xcases[0]); i++) {
		int got = xer_holds(xcases[i].td, xcases[i].text);
		if(got != xcases[i].expect) {
			fprintf(stderr, "%s %s: satisfied=%d, expected %d\n",
				xcases[i].td->name, xcases[i].text, got,
				xcases[i].expect);
			exit(EXIT_FAILURE);
		}
	}

	/* Native values, the special ones included. */
	b10 = 1.5;
	assert(holds(&asn_DEF_Rb10, &b10));
	b10 = 1E30;
	assert(!holds(&asn_DEF_Rb10, &b10));
	b10 = 0.0;
	assert(!holds(&asn_DEF_Rb10, &b10));
	b10 = negzero;
	assert(!holds(&asn_DEF_Rb10, &b10));
	b10 = inf;
	assert(!holds(&asn_DEF_Rb10, &b10));
	b10 = -inf;
	assert(!holds(&asn_DEF_Rb10, &b10));
	b10 = nan;
	assert(!holds(&asn_DEF_Rb10, &b10));
	b10 = 0.1;	/* The double nearest to 1 x 10^-1 */
	assert(holds(&asn_DEF_Rb10, &b10));

	/* binary32: every finite non-zero float is M x 2^E in range */
	f32 = 3.14159f;
	assert(holds(&asn_DEF_Rf32, &f32));
	f32 = 16777216.0f;
	assert(holds(&asn_DEF_Rf32, &f32));
	f32 = FLT_MAX;
	assert(holds(&asn_DEF_Rf32, &f32));
	f32 = -FLT_MAX;
	assert(holds(&asn_DEF_Rf32, &f32));
	f32 = FLT_MIN;
	assert(holds(&asn_DEF_Rf32, &f32));
	f32 = 1.0e-45f;	/* The smallest subnormal, 2^-149 */
	assert(holds(&asn_DEF_Rf32, &f32));
	f32 = 0.0f;
	assert(!holds(&asn_DEF_Rf32, &f32));
	f32 = (float)negzero;
	assert(!holds(&asn_DEF_Rf32, &f32));
	f32 = (float)inf;
	assert(!holds(&asn_DEF_Rf32, &f32));
	f32 = (float)nan;
	assert(!holds(&asn_DEF_Rf32, &f32));

	/* binary64 */
	f64 = 3.14159;
	assert(holds(&asn_DEF_Rf64, &f64));
	f64 = DBL_MAX;
	assert(holds(&asn_DEF_Rf64, &f64));
	f64 = DBL_MIN;
	assert(holds(&asn_DEF_Rf64, &f64));
	f64 = 9007199254740993.0;	/* 2^53 + 1 is read as 2^53 */
	assert(holds(&asn_DEF_Rf64, &f64));
	f64 = 0.0;
	assert(!holds(&asn_DEF_Rf64, &f64));
	f64 = nan;
	assert(!holds(&asn_DEF_Rf64, &f64));

	/* 0 | WITH COMPONENTS: plus zero only */
	rz = 0.0f;
	assert(holds(&asn_DEF_Rzero, &rz));
	rz = (float)negzero;
	assert(!holds(&asn_DEF_Rzero, &rz));
	rz = (float)inf;
	assert(!holds(&asn_DEF_Rzero, &rz));
	rz = (float)nan;
	assert(!holds(&asn_DEF_Rzero, &rz));

	/* | PLUS-INFINITY | NOT-A-NUMBER */
	rs = inf;
	assert(holds(&asn_DEF_Rspec, &rs));
	rs = -inf;
	assert(!holds(&asn_DEF_Rspec, &rs));
	rs = nan;
	assert(holds(&asn_DEF_Rspec, &rs));
	rs = 0.0;
	assert(!holds(&asn_DEF_Rspec, &rs));

	/* A member is checked: base 10, mantissa +-9, exponent 0..2 */
	memset(&seq, 0, sizeof(seq));
	seq.a = 5;
	assert(holds(&asn_DEF_Rseq, &seq));
	seq.a = 900;
	assert(holds(&asn_DEF_Rseq, &seq));
	seq.a = 1000;
	assert(!holds(&asn_DEF_Rseq, &seq));
	seq.a = 0.5;
	assert(!holds(&asn_DEF_Rseq, &seq));
	seq.a = 5;
	{
		double plain = 1E300;
		Rb2_t two = 1001.0f;
		seq.b = &plain;
		assert(holds(&asn_DEF_Rseq, &seq));
		seq.c = &two;	/* A member of a constrained type */
		assert(!holds(&asn_DEF_Rseq, &seq));
		two = 1000.0f;
		assert(holds(&asn_DEF_Rseq, &seq));
		seq.b = 0;
		seq.c = 0;
	}

	/* An element is checked */
	list = (Rlist_t *)calloc(1, sizeof(*list));
	assert(list);
	el = (Rb10_t *)calloc(1, sizeof(*el));
	assert(el);
	*el = 12345678.0;
	assert(ASN_SEQUENCE_ADD(&list->list, el) == 0);
	assert(!holds(&asn_DEF_Rlist, list));
	*el = 1000000.0;
	assert(holds(&asn_DEF_Rlist, list));
	ASN_STRUCT_FREE(asn_DEF_Rlist, list);

	printf("OK\n");
	return 0;
}
