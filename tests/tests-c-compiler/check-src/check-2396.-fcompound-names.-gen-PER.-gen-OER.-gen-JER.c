/*
 * A component relation on a value field which is not UNIQUE (see
 * 2396-relation-on-non-unique-field-OK.asn1).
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
#include <C.h>
#include <L.h>
#include <P.h>
#include <T.h>
#include <U.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int good;
	const char *xer;
	const char *hex[3];	/* DER, UPER, OER */
} cases[] = {
	{ &asn_DEF_P, 1,
	  "<P><k>5</k><n>10</n></P>",
	  { "300680010581010a", "0105010a", "0105010a" } },
	{ &asn_DEF_P, 1,
	  "<P><k>5</k><n>11</n></P>",
	  { "300680010581010b", "0105010b", "0105010b" } },
	{ &asn_DEF_P, 1,
	  "<P><k>6</k><n>12</n></P>",
	  { "300680010681010c", "0106010c", "0106010c" } },
	{ &asn_DEF_P, 0,
	  "<P><k>5</k><n>12</n></P>",
	  { "300680010581010c", "0105010c", "0105010c" } },
	{ &asn_DEF_P, 0,
	  "<P><k>6</k><n>10</n></P>",
	  { "300680010681010a", "0106010a", "0106010a" } },
	{ &asn_DEF_T, 1,
	  "<T><id>2</id><k>5</k><n>11</n></T>",
	  { "300980010281010582010b", "01020105010b", "01020105010b" } },
	{ &asn_DEF_T, 1,
	  "<T><id>1</id><k>5</k><n>10</n></T>",
	  { "300980010181010582010a", "01010105010a", "01010105010a" } },
	{ &asn_DEF_T, 0,
	  "<T><id>1</id><k>5</k><n>11</n></T>",
	  { "300980010181010582010b", "01010105010b", "01010105010b" } },
	{ &asn_DEF_T, 0,
	  "<T><id>3</id><k>6</k><n>10</n></T>",
	  { "300980010381010682010a", "01030106010a", "01030106010a" } },
	{ &asn_DEF_U, 1,
	  "<U><id>2</id><k>5</k><n>11</n></U>",
	  { "300980010281010582010b", "01020105010b", "01020105010b" } },
	{ &asn_DEF_U, 1,
	  "<U><id>1</id><k>5</k><n>10</n></U>",
	  { "300980010181010582010a", "01010105010a", "01010105010a" } },
	{ &asn_DEF_U, 0,
	  "<U><id>1</id><k>5</k><n>11</n></U>",
	  { "300980010181010582010b", "01010105010b", "01010105010b" } },
	{ &asn_DEF_U, 0,
	  "<U><id>3</id><k>6</k><n>10</n></U>",
	  { "300980010381010682010a", "01030106010a", "01030106010a" } },
	{ &asn_DEF_L, 1,
	  "<L><k>5</k><l><INTEGER>10</INTEGER><INTEGER>11</INTEGER><INTEGER>10</INTEGER></l></L>",
	  { "300e800105a10902010a02010b02010a", "010503010a010b010a", "01050103010a010b010a" } },
	{ &asn_DEF_L, 0,
	  "<L><k>5</k><l><INTEGER>10</INTEGER><INTEGER>12</INTEGER></l></L>",
	  { "300b800105a10602010a02010c", "010502010a010c", "01050102010a010c" } },
	{ &asn_DEF_C, 1,
	  "<C><k>5</k><c><a>11</a></c></C>",
	  { "3008800105a10380010b", "0105008580", "010580010b" } },
	{ &asn_DEF_C, 0,
	  "<C><k>5</k><c><a>12</a></c></C>",
	  { "3008800105a10380010c", "0105008600", "010580010c" } },
};

static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_C,
	&asn_DEF_L,
	&asn_DEF_P,
	&asn_DEF_T,
	&asn_DEF_U,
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
