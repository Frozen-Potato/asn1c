/*
 * A table constraint of a defined type and a component relation on its use
 * over another set (see 2392-table-of-type-with-relation-OK.asn1).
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
#include <C.h>
#include <E.h>
#include <L.h>
#include <N.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int good;
	const char *xer;
	const char *hex[3];	/* DER, UPER, OER */
} cases[] = {
	{ &asn_DEF_A, 1,
	  "<A><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></A>",
	  { "3008800101a1030101ff", "01010180", "010101ff" } },
	{ &asn_DEF_A, 1,
	  "<A><id>2</id><v><INTEGER>5</INTEGER></v></A>",
	  { "3008800102a103830105", "0102010a", "01020105" } },
	{ &asn_DEF_A, 0,
	  "<A><id>3</id><v><UTF8String>a</UTF8String></v></A>",
	  { "3008800103a1030c0161", "0103020161", "0103020161" } },
	{ &asn_DEF_B, 1,
	  "<B><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></B>",
	  { "3008800101a1030101ff", "01010180", "010101ff" } },
	{ &asn_DEF_B, 1,
	  "<B><id>2</id><v><INTEGER>5</INTEGER></v></B>",
	  { "3008800102a103830105", "0102010a", "01020105" } },
	{ &asn_DEF_B, 0,
	  "<B><id>3</id><v><UTF8String>a</UTF8String></v></B>",
	  { "3008800103a1030c0161", "0103020161", "0103020161" } },
	{ &asn_DEF_C, 1,
	  "<C><v><BOOLEAN><true/></BOOLEAN></v><id>1</id></C>",
	  { "3008a0030101ff810101", "80c0008080", "8001ff0101" } },
	{ &asn_DEF_C, 1,
	  "<C><v><INTEGER>5</INTEGER></v><id>2</id></C>",
	  { "3008a003830105810102", "8085008100", "8001050102" } },
	{ &asn_DEF_C, 0,
	  "<C><v><UTF8String>a</UTF8String></v><id>3</id></C>",
	  { "3008a0030c0161810103", "8100b0808180", "800201610103" } },
	{ &asn_DEF_C, 1,
	  "<C><id>3</id></C>",
	  { "3003810103", "008180", "000103" } },
	{ &asn_DEF_E, 1,
	  "<E><id>3</id><v><UTF8String>a</UTF8String></v></E>",
	  { "3008800103a1030c0161", "0103020161", "0103020161" } },
	{ &asn_DEF_E, 1,
	  "<E><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></E>",
	  { "3008800101a1030101ff", "01010180", "010101ff" } },
	{ &asn_DEF_E, 1,
	  "<E><id>2</id><v><INTEGER>5</INTEGER></v></E>",
	  { "3008800102a103830105", "0102010a", "01020105" } },
	{ &asn_DEF_L, 1,
	  "<L><id>2</id><l><OPEN_TYPE><INTEGER>5</INTEGER></OPEN_TYPE><OPEN_TYPE><INTEGER>6</INTEGER></OPEN_TYPE></l></L>",
	  { "300b800102a106830105830106", "010202010a010c", "0102010201050106" } },
	{ &asn_DEF_L, 1,
	  "<L><id>1</id><l><OPEN_TYPE><BOOLEAN><true/></BOOLEAN></OPEN_TYPE></l></L>",
	  { "3008800101a1030101ff", "0101010180", "0101010101ff" } },
	{ &asn_DEF_L, 1,
	  "<L><id>3</id><l></l></L>",
	  { "3005800103a100", "010300", "01030100" } },
	{ &asn_DEF_L, 0,
	  "<L><id>3</id><l><OPEN_TYPE><UTF8String>a</UTF8String></OPEN_TYPE></l></L>",
	  { "3008800103a1030c0161", "010301020161", "01030101020161" } },
	{ &asn_DEF_L, 0,
	  "<L><id>3</id><l><OPEN_TYPE><UTF8String>a</UTF8String></OPEN_TYPE><OPEN_TYPE><UTF8String>b</UTF8String></OPEN_TYPE></l></L>",
	  { "300b800103a1060c01610c0162", "010302020161020162", "01030102020161020162" } },
	{ &asn_DEF_N, 1,
	  "<N><id>2</id><n>20</n></N>",
	  { "3006800102810114", "01020114", "01020114" } },
	{ &asn_DEF_N, 1,
	  "<N><id>1</id><n>10</n></N>",
	  { "300680010181010a", "0101010a", "0101010a" } },
	{ &asn_DEF_N, 0,
	  "<N><id>2</id><n>30</n></N>",
	  { "300680010281011e", "0102011e", "0102011e" } },
	{ &asn_DEF_N, 0,
	  "<N><id>3</id><n>30</n></N>",
	  { "300680010381011e", "0103011e", "0103011e" } },
	{ &asn_DEF_N, 0,
	  "<N><id>1</id><n>20</n></N>",
	  { "3006800101810114", "01010114", "01010114" } },
};

static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_A,
	&asn_DEF_B,
	&asn_DEF_C,
	&asn_DEF_E,
	&asn_DEF_L,
	&asn_DEF_N,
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
