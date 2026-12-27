/*
 * Several simple table constraints written one after another (see
 * 2393-several-simple-tables-OK.asn1).
 * A good value passes the check, a bad one does not; the octets (DER, UPER,
 * OER) do not depend on that, and every syntax decodes what it encodes into
 * an equal value which is checked the same way. Random values pass.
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
#include <F.h>
#include <G.h>
#include <H.h>
#include <I.h>
#include <X.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int good;
	const char *xer;
	const char *hex[3];	/* DER, UPER, OER */
} cases[] = {
	{ &asn_DEF_A, 1,
	  "<A><n>20</n></A>",
	  { "3003800114", "0114", "0114" } },
	{ &asn_DEF_A, 0,
	  "<A><n>10</n></A>",
	  { "300380010a", "010a", "010a" } },
	{ &asn_DEF_A, 0,
	  "<A><n>30</n></A>",
	  { "300380011e", "011e", "011e" } },
	{ &asn_DEF_B, 1,
	  "<B><id>2</id></B>",
	  { "3003800102", "0102", "0102" } },
	{ &asn_DEF_B, 0,
	  "<B><id>1</id></B>",
	  { "3003800101", "0101", "0101" } },
	{ &asn_DEF_B, 0,
	  "<B><id>3</id></B>",
	  { "3003800103", "0103", "0103" } },
	{ &asn_DEF_F, 1,
	  "<F>20</F>",
	  { "020114", "0114", "0114" } },
	{ &asn_DEF_F, 0,
	  "<F>10</F>",
	  { "02010a", "010a", "010a" } },
	{ &asn_DEF_F, 0,
	  "<F>30</F>",
	  { "02011e", "011e", "011e" } },
	{ &asn_DEF_G, 1,
	  "<G><INTEGER>20</INTEGER></G>",
	  { "3003020114", "010114", "01010114" } },
	{ &asn_DEF_G, 1,
	  "<G></G>",
	  { "3000", "00", "0100" } },
	{ &asn_DEF_G, 0,
	  "<G><INTEGER>20</INTEGER><INTEGER>10</INTEGER></G>",
	  { "300602011402010a", "020114010a", "01020114010a" } },
	{ &asn_DEF_G, 0,
	  "<G><INTEGER>30</INTEGER></G>",
	  { "300302011e", "01011e", "0101011e" } },
	{ &asn_DEF_H, 1,
	  "<H><a>20</a></H>",
	  { "800114", "008a00", "800114" } },
	{ &asn_DEF_H, 1,
	  "<H><b><true/></b></H>",
	  { "8101ff", "c0", "81ff" } },
	{ &asn_DEF_H, 0,
	  "<H><a>10</a></H>",
	  { "80010a", "008500", "80010a" } },
	{ &asn_DEF_H, 0,
	  "<H><a>30</a></H>",
	  { "80011e", "008f00", "80011e" } },
	{ &asn_DEF_X, 1,
	  "<X><n>20</n></X>",
	  { "3003800114", "0114", "0114" } },
	{ &asn_DEF_X, 1,
	  "<X><n>30</n></X>",
	  { "300380011e", "011e", "011e" } },
	{ &asn_DEF_X, 0,
	  "<X><n>10</n></X>",
	  { "300380010a", "010a", "010a" } },
	{ &asn_DEF_X, 0,
	  "<X><n>90</n></X>",
	  { "300380015a", "015a", "015a" } },
	{ &asn_DEF_I, 1,
	  "<I><x><type-id>1.2.2</type-id><value><INTEGER>5</INTEGER></value></x></I>",
	  { "300ba00906022a02a003020105", "022a02020105", "022a02020105" } },
	{ &asn_DEF_I, 0,
	  "<I><x><type-id>1.2.1</type-id><value><BOOLEAN><true/></BOOLEAN></value></x></I>",
	  { "300ba00906022a01a0030101ff", "022a010180", "022a0101ff" } },
};

static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_A,
	&asn_DEF_B,
	&asn_DEF_F,
	&asn_DEF_G,
	&asn_DEF_H,
	&asn_DEF_I,
	&asn_DEF_X,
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
	size_t i, j;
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
		assert(r.buffer && r.result.encoded >= 0);
		if(i < 3) {
			char hex[512] = "";
			for(j = 0; j < (size_t)r.result.encoded; j++)
				sprintf(hex + 2 * j, "%02x",
					((unsigned char *)r.buffer)[j]);
			if(strcmp(hex, c->hex[i])) {
				fprintf(stderr, "syntax %d: %s, expected %s: "
					"%s\n", (int)syns[i], hex, c->hex[i],
					c->xer);
				failed++;
			}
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

int
main(void) {
	int failed = 0;
	size_t i;
	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		failed += check(&cases[i]);
	for(i = 0; i < sizeof(types) / sizeof(types[0]); i++)
		failed += fill(types[i]) != 0;
	if(failed)
		fprintf(stderr, "%d failures\n", failed);
	assert(!failed);
	return 0;
}
