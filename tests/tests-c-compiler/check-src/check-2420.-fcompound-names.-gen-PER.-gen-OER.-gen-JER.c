/*
 * A row selected by a table constraint or a component relation which has no
 * setting for the field of the constrained component permits no value of it
 * (see 2420-relation-row-without-value-OK.asn1, X.682 10.6 NOTE, 10.20).
 * Every syntax decodes what it encodes into an equal value which is checked
 * the same way. Random values pass.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>
#include <F.h>
#include <G.h>
#include <H.h>
#include <L.h>
#include <M.h>
#include <N.h>
#include <Z.h>
#include <M2.h>
#include <Zm.h>
#include <Zx.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int good;
	const char *xer;
} cases[] = {
	{ &asn_DEF_A, 1,
	  "<A><id>1</id><n>10</n></A>" },
	{ &asn_DEF_A, 0,
	  "<A><id>1</id><n>11</n></A>" },
	{ &asn_DEF_A, 0,
	  "<A><id>2</id><n>10</n></A>" },
	{ &asn_DEF_A, 0,
	  "<A><id>2</id><n>99</n></A>" },
	{ &asn_DEF_A, 1,
	  "<A><id>2</id></A>" },
	{ &asn_DEF_A, 1,
	  "<A><id>2</id><v><INTEGER>5</INTEGER></v></A>" },
	{ &asn_DEF_A, 1,
	  "<A><id>3</id><n>30</n></A>" },
	{ &asn_DEF_B, 1,
	  "<B><id>1</id><n>10</n></B>" },
	{ &asn_DEF_B, 0,
	  "<B><id>2</id><n>10</n></B>" },
	{ &asn_DEF_C, 1,
	  "<C><n>10</n></C>" },
	{ &asn_DEF_C, 1,
	  "<C><n>30</n></C>" },
	{ &asn_DEF_C, 0,
	  "<C><n>7</n></C>" },
	{ &asn_DEF_D, 1,
	  "<D><id>2</id><d>7</d></D>" },
	{ &asn_DEF_D, 0,
	  "<D><id>2</id><d>8</d></D>" },
	{ &asn_DEF_D, 1,
	  "<D><id>3</id><d>8</d></D>" },
	{ &asn_DEF_E, 1,
	  "<E><id>1</id><n>10</n></E>" },
	{ &asn_DEF_E, 0,
	  "<E><id>2</id><n>10</n></E>" },
	{ &asn_DEF_E, 1,
	  "<E><id>2</id></E>" },
	{ &asn_DEF_E, 1,
	  "<E><id>9</id><n>10</n></E>" },
	{ &asn_DEF_F, 1,
	  "<F><k>1</k><n>5</n></F>" },
	{ &asn_DEF_F, 0,
	  "<F><k>1</k><n>6</n></F>" },
	{ &asn_DEF_F, 0,
	  "<F><k>2</k><n>5</n></F>" },
	{ &asn_DEF_F, 1,
	  "<F><k>2</k></F>" },
	{ &asn_DEF_F, 1,
	  "<F><k>3</k><n>6</n></F>" },
	{ &asn_DEF_G, 1,
	  "<G><id>1</id><n>10</n></G>" },
	{ &asn_DEF_G, 0,
	  "<G><id>2</id><n>10</n></G>" },
	{ &asn_DEF_G, 1,
	  "<G><id>2</id></G>" },
	{ &asn_DEF_H, 1,
	  "<H><id>1</id><c><a>10</a></c></H>" },
	{ &asn_DEF_H, 0,
	  "<H><id>2</id><c><a>10</a></c></H>" },
	{ &asn_DEF_H, 1,
	  "<H><id>2</id><c><b><true/></b></c></H>" },
	{ &asn_DEF_L, 1,
	  "<L><id>1</id><l><INTEGER>10</INTEGER></l></L>" },
	{ &asn_DEF_L, 0,
	  "<L><id>2</id><l><INTEGER>10</INTEGER></l></L>" },
	{ &asn_DEF_L, 1,
	  "<L><id>2</id><l></l></L>" },
	{ &asn_DEF_M, 1,
	  "<M><n>10</n></M>" },
	{ &asn_DEF_M, 0,
	  "<M><n>30</n></M>" },
	{ &asn_DEF_N, 1,
	  "<N><id>1</id><n>10</n></N>" },
	{ &asn_DEF_N, 0,
	  "<N><id>2</id><n>20</n></N>" },
	{ &asn_DEF_N, 1,
	  "<N><id>2</id></N>" },
	{ &asn_DEF_M2, 1,
	  "<M2><n>10</n></M2>" },
	{ &asn_DEF_M2, 0,
	  "<M2><n>20</n></M2>" },
	{ &asn_DEF_Zm, 0,
	  "<Zm><n>10</n></Zm>" },
	{ &asn_DEF_Zx, 1,
	  "<Zx><n>10</n></Zx>" },
	{ &asn_DEF_Z, 1,
	  "<Z></Z>" },
	{ &asn_DEF_Z, 0,
	  "<Z><n>1</n></Z>" },
};

/* (not Zm: no object has the field, so it has no value) */
static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_A,
	&asn_DEF_B,
	&asn_DEF_C,
	&asn_DEF_D,
	&asn_DEF_E,
	&asn_DEF_F,
	&asn_DEF_G,
	&asn_DEF_H,
	&asn_DEF_L,
	&asn_DEF_M,
	&asn_DEF_N,
	&asn_DEF_M2,
	&asn_DEF_Z,
	&asn_DEF_Zx,
};

static int
passes(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen) == 0;
}

/* returns the number of failures */
static int
check(const struct test_case *c) {
	static const enum asn_transfer_syntax syns[] = {
		ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_BASIC_OER,
		ATS_BER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
		ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_BASIC_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER
	};
	void *st = 0;
	size_t i;
	int failed = 0;
	asn_dec_rval_t rv;

	rv = asn_decode(0, ATS_BASIC_XER, c->td, &st, c->xer, strlen(c->xer));
	if(rv.code != RC_OK) {
		fprintf(stderr, "cannot decode %s\n", c->xer);
		ASN_STRUCT_FREE(*c->td, st);
		return 1;
	}
	if(passes(c->td, st) != c->good) {
		fprintf(stderr, "%s: %s\n", c->good ? "refused" : "accepted",
			c->xer);
		failed++;
	}
	for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syns[i], c->td, st);
		void *back = 0;
		if(!r.buffer || r.result.encoded < 0) {
			fprintf(stderr, "syntax %d: not encoded: %s\n",
				(int)syns[i], c->xer);
			failed++;
			continue;
		}
		rv = asn_decode(0, syns[i], c->td, &back, r.buffer,
				(size_t)r.result.encoded);
		if(rv.code != RC_OK
		   || c->td->op->compare_struct(c->td, st, back) != 0
		   || passes(c->td, back) != passes(c->td, st)) {
			fprintf(stderr, "syntax %d: round trip: %s\n",
				(int)syns[i], c->xer);
			failed++;
		}
		ASN_STRUCT_FREE(*c->td, back);
		free(r.buffer);
	}
	ASN_STRUCT_FREE(*c->td, st);
	return failed;
}

/* returns the number of random values which are not made or do not pass */
static int
fill(const asn_TYPE_descriptor_t *td) {
	int k, failed = 0;
	for(k = 0; k < 300; k++) {
		void *st = 0;
		srand((unsigned)(1000 + k));	/* a fixed range of seeds */
		if(asn_random_fill(td, &st, 64) != 0 || !passes(td, st))
			failed++;
		ASN_STRUCT_FREE(*td, st);
	}
	if(failed)
		fprintf(stderr, "%s: %d of 300 random values failed\n",
			td->name, failed);
	return failed;
}

/* The object of id 3 has no &Type: the open type permits no value */
static int
open_type_without_type(void) {
	const char *xer = "<A><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></A>";
	void *st = 0;
	A_t *a;
	int failed;
	asn_dec_rval_t rv =
		asn_decode(0, ATS_BASIC_XER, &asn_DEF_A, &st, xer, strlen(xer));
	assert(rv.code == RC_OK);
	a = st;
	failed = !passes(&asn_DEF_A, st);
	a->id = 3;
	failed += passes(&asn_DEF_A, st);
	a->id = 4;	/* no row: refused at the id, the set is not extensible */
	failed += passes(&asn_DEF_A, st);
	if(failed) fprintf(stderr, "open type of a row without a type\n");
	ASN_STRUCT_FREE(asn_DEF_A, st);
	return failed;
}

int
main(void) {
	int failed = 0;
	size_t i;
	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		failed += check(&cases[i]);
	failed += open_type_without_type();
	{
		void *st = 0;
		/* no value of Zm can be made */
		failed += asn_random_fill(&asn_DEF_Zm, &st, 64) == 0;
		ASN_STRUCT_FREE(asn_DEF_Zm, st);
	}
	for(i = 0; i < sizeof(types) / sizeof(types[0]); i++)
		failed += fill(types[i]) != 0;
	if(failed)
		fprintf(stderr, "%d failures\n", failed);
	assert(!failed);
	return 0;
}
