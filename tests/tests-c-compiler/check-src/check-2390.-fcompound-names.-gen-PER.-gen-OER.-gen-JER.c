/*
 * A component relation on a defined type of a value field which has a table
 * constraint of its own (see 2390-relation-on-defined-value-field-OK.asn1).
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
#include <D.h>
#include <E.h>
#include <F.h>
#include <G.h>
#include <H.h>
#include <Nv.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int good;
	const char *xer;
	const char *hex[3];	/* DER, UPER, OER */
} cases[] = {
	{ &asn_DEF_A, 1,
	  "<A><id>1</id><n>10</n></A>",
	  { "300680010181010a", "0101010a", "0101010a" } },
	{ &asn_DEF_A, 1,
	  "<A><id>2</id><n>20</n></A>",
	  { "3006800102810114", "01020114", "01020114" } },
	{ &asn_DEF_A, 0,
	  "<A><id>1</id><n>20</n></A>",
	  { "3006800101810114", "01010114", "01010114" } },
	{ &asn_DEF_A, 0,
	  "<A><id>2</id><n>10</n></A>",
	  { "300680010281010a", "0102010a", "0102010a" } },
	{ &asn_DEF_A, 0,
	  "<A><id>1</id><n>30</n></A>",
	  { "300680010181011e", "0101011e", "0101011e" } },
	{ &asn_DEF_A, 0,
	  "<A><id>3</id><n>30</n></A>",
	  { "300680010381011e", "0103011e", "0103011e" } },
	{ &asn_DEF_B, 1,
	  "<B><id>1</id><n>10</n></B>",
	  { "300680010181010a", "0101010a", "0101010a" } },
	{ &asn_DEF_B, 1,
	  "<B><id>2</id><n>20</n></B>",
	  { "3006800102810114", "01020114", "01020114" } },
	{ &asn_DEF_B, 0,
	  "<B><id>1</id><n>20</n></B>",
	  { "3006800101810114", "01010114", "01010114" } },
	{ &asn_DEF_B, 0,
	  "<B><id>2</id><n>10</n></B>",
	  { "300680010281010a", "0102010a", "0102010a" } },
	{ &asn_DEF_B, 0,
	  "<B><id>1</id><n>30</n></B>",
	  { "300680010181011e", "0101011e", "0101011e" } },
	{ &asn_DEF_B, 0,
	  "<B><id>3</id><n>30</n></B>",
	  { "300680010381011e", "0103011e", "0103011e" } },
	{ &asn_DEF_F, 1,
	  "<F><id>1</id><n>10</n></F>",
	  { "300680010181010a", "80808081008500", "80010102078002010a" } },
	{ &asn_DEF_F, 1,
	  "<F><id>2</id><n>20</n></F>",
	  { "3006800102810114", "80810081008a00", "800102020780020114" } },
	{ &asn_DEF_F, 0,
	  "<F><id>1</id><n>20</n></F>",
	  { "3006800101810114", "80808081008a00", "800101020780020114" } },
	{ &asn_DEF_F, 0,
	  "<F><id>2</id><n>10</n></F>",
	  { "300680010281010a", "80810081008500", "80010202078002010a" } },
	{ &asn_DEF_F, 0,
	  "<F><id>1</id><n>30</n></F>",
	  { "300680010181011e", "80808081008f00", "80010102078002011e" } },
	{ &asn_DEF_F, 0,
	  "<F><id>3</id><n>30</n></F>",
	  { "300680010381011e", "80818081008f00", "80010302078002011e" } },
	{ &asn_DEF_F, 1,
	  "<F><id>1</id></F>",
	  { "3003800101", "008080", "000101" } },
	{ &asn_DEF_C, 1,
	  "<C><n>10</n><id>1</id></C>",
	  { "300680010a810101", "8085008080", "80010a0101" } },
	{ &asn_DEF_C, 1,
	  "<C><id>2</id></C>",
	  { "3003810102", "008100", "000102" } },
	{ &asn_DEF_C, 0,
	  "<C><n>20</n><id>1</id></C>",
	  { "3006800114810101", "808a008080", "8001140101" } },
	{ &asn_DEF_C, 0,
	  "<C><n>10</n><id>2</id></C>",
	  { "300680010a810102", "8085008100", "80010a0102" } },
	{ &asn_DEF_D, 1,
	  "<D><id>1</id><s>a</s></D>",
	  { "3006800101810161", "010101c2", "01010161" } },
	{ &asn_DEF_D, 1,
	  "<D><id>2</id><s>b</s></D>",
	  { "3006800102810162", "010201c4", "01020162" } },
	{ &asn_DEF_D, 0,
	  "<D><id>1</id><s>b</s></D>",
	  { "3006800101810162", "010101c4", "01010162" } },
	{ &asn_DEF_D, 0,
	  "<D><id>1</id><s>c</s></D>",
	  { "3006800101810163", "010101c6", "01010163" } },
	{ &asn_DEF_E, 1,
	  "<E><id>1</id><n>10</n></E>",
	  { "300680010181010a", "0101010a", "0101010a" } },
	{ &asn_DEF_E, 1,
	  "<E><id>9</id><n>10</n></E>",
	  { "300680010981010a", "0109010a", "0109010a" } },
	{ &asn_DEF_E, 1,
	  "<E><id>9</id><n>99</n></E>",
	  { "3006800109810163", "01090163", "01090163" } },
	{ &asn_DEF_E, 0,
	  "<E><id>1</id><n>20</n></E>",
	  { "3006800101810114", "01010114", "01010114" } },
	{ &asn_DEF_E, 0,
	  "<E><id>1</id><n>99</n></E>",
	  { "3006800101810163", "01010163", "01010163" } },
	{ &asn_DEF_E, 0,
	  "<E><id>2</id><n>10</n></E>",
	  { "300680010281010a", "0102010a", "0102010a" } },
	{ &asn_DEF_G, 1,
	  "<G><id>1</id><n>10</n></G>",
	  { "310602010185010a", "0101010a", "0101010a" } },
	{ &asn_DEF_G, 0,
	  "<G><id>1</id><n>20</n></G>",
	  { "3106020101850114", "01010114", "01010114" } },
	{ &asn_DEF_G, 0,
	  "<G><id>2</id><n>10</n></G>",
	  { "310602010285010a", "0102010a", "0102010a" } },
	{ &asn_DEF_H, 1,
	  "<H></H>",
	  { "3000", "00", "00" } },
	{ &asn_DEF_H, 1,
	  "<H><id>1</id></H>",
	  { "3003800101", "804040", "800101" } },
	{ &asn_DEF_H, 1,
	  "<H><id>1</id><n>10</n></H>",
	  { "300680010181010a", "c040404280", "c00101010a" } },
	{ &asn_DEF_H, 0,
	  "<H><id>1</id><n>20</n></H>",
	  { "3006800101810114", "c040404500", "c001010114" } },
	{ &asn_DEF_H, 0,
	  "<H><n>10</n></H>",
	  { "300381010a", "404280", "40010a" } },
	{ &asn_DEF_Nv, 1,
	  "<Nv>10</Nv>",
	  { "02010a", "010a", "010a" } },
	{ &asn_DEF_Nv, 0,
	  "<Nv>30</Nv>",
	  { "02011e", "011e", "011e" } },
};

static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_A,
	&asn_DEF_B,
	&asn_DEF_C,
	&asn_DEF_D,
	&asn_DEF_E,
	&asn_DEF_F,
	&asn_DEF_G,
	&asn_DEF_H,
	&asn_DEF_Nv,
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
