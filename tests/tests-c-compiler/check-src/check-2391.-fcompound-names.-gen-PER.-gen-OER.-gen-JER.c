/*
 * Several component relations on one component (see
 * 2391-several-component-relations-OK.asn1).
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
#include <L.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int good;
	const char *xer;
	const char *hex[3];	/* DER, UPER, OER */
} cases[] = {
	{ &asn_DEF_A, 1,
	  "<A><id>2</id><id2>2</id2><v><INTEGER>5</INTEGER></v></A>",
	  { "300b800102810102a203020105", "01020102020105", "01020102020105" } },
	{ &asn_DEF_A, 0,
	  "<A><id>1</id><id2>2</id2><v><BOOLEAN><true/></BOOLEAN></v></A>",
	  { "300b800101810102a2030101ff", "010101020180", "0101010201ff" } },
	{ &asn_DEF_A, 0,
	  "<A><id>2</id><id2>3</id2><v><INTEGER>5</INTEGER></v></A>",
	  { "300b800102810103a203020105", "01020103020105", "01020103020105" } },
	{ &asn_DEF_B, 1,
	  "<B><id>2</id><id2>2</id2><n>20</n></B>",
	  { "3009800102810102820114", "010201020114", "010201020114" } },
	{ &asn_DEF_B, 0,
	  "<B><id>1</id><id2>2</id2><n>10</n></B>",
	  { "300980010181010282010a", "01010102010a", "01010102010a" } },
	{ &asn_DEF_B, 0,
	  "<B><id>1</id><id2>2</id2><n>20</n></B>",
	  { "3009800101810102820114", "010101020114", "010101020114" } },
	{ &asn_DEF_B, 0,
	  "<B><id>2</id><id2>3</id2><n>20</n></B>",
	  { "3009800102810103820114", "010201030114", "010201030114" } },
	{ &asn_DEF_C, 1,
	  "<C><id>1</id><id2>1</id2><v><BOOLEAN><true/></BOOLEAN></v></C>",
	  { "300b800101810101a2030101ff", "010101010180", "0101010101ff" } },
	{ &asn_DEF_C, 1,
	  "<C><id>2</id><id2>2</id2><v><INTEGER>5</INTEGER></v></C>",
	  { "300b800102810102a203020105", "01020102020105", "01020102020105" } },
	{ &asn_DEF_C, 0,
	  "<C><id>1</id><id2>2</id2><v><BOOLEAN><true/></BOOLEAN></v></C>",
	  { "300b800101810102a2030101ff", "010101020180", "0101010201ff" } },
	{ &asn_DEF_C, 0,
	  "<C><id>2</id><id2>1</id2><v><INTEGER>5</INTEGER></v></C>",
	  { "300b800102810101a203020105", "01020101020105", "01020101020105" } },
	{ &asn_DEF_D, 1,
	  "<D><id>1</id></D>",
	  { "3003810101", "004040", "000101" } },
	{ &asn_DEF_D, 1,
	  "<D><v><INTEGER>5</INTEGER></v><id>2</id><id2>2</id2></D>",
	  { "300ba003020105810102820102", "c080414040804080", "c002010501020102" } },
	{ &asn_DEF_D, 0,
	  "<D><v><INTEGER>5</INTEGER></v><id>2</id></D>",
	  { "3008a003020105810102", "808041404080", "800201050102" } },
	{ &asn_DEF_D, 0,
	  "<D><v><BOOLEAN><true/></BOOLEAN></v><id>1</id><id2>2</id2></D>",
	  { "300ba0030101ff810101820102", "c0600040404080", "c001ff01010102" } },
	{ &asn_DEF_E, 1,
	  "<E><id>2</id><id2>4</id2><v><INTEGER>5</INTEGER></v></E>",
	  { "300b800102810104a203020105", "01020104020105", "01020104020105" } },
	{ &asn_DEF_E, 1,
	  "<E><id>2</id><id2>9</id2><v><INTEGER>5</INTEGER></v></E>",
	  { "300b800102810109a203020105", "01020109020105", "01020109020105" } },
	{ &asn_DEF_E, 1,
	  "<E><id>1</id><id2>9</id2><v><BOOLEAN><true/></BOOLEAN></v></E>",
	  { "300b800101810109a2030101ff", "010101090180", "0101010901ff" } },
	{ &asn_DEF_E, 0,
	  "<E><id>2</id><id2>3</id2><v><INTEGER>5</INTEGER></v></E>",
	  { "300b800102810103a203020105", "01020103020105", "01020103020105" } },
	{ &asn_DEF_E, 0,
	  "<E><id>1</id><id2>4</id2><v><BOOLEAN><true/></BOOLEAN></v></E>",
	  { "300b800101810104a2030101ff", "010101040180", "0101010401ff" } },
	{ &asn_DEF_F, 1,
	  "<F><id>1</id><id2>1</id2><v><INTEGER>5</INTEGER></v></F>",
	  { "300b800101810101a203020105", "010101010150", "010101010105" } },
	{ &asn_DEF_F, 1,
	  "<F><id>2</id><id2>2</id2><v><Sq1><a>7</a></Sq1></v></F>",
	  { "300d800102810102a2053003800107", "01020102020107", "01020102020107" } },
	{ &asn_DEF_F, 1,
	  "<F><id>3</id><id2>3</id2><v><BOOLEAN><false/></BOOLEAN></v></F>",
	  { "300b800103810103a203010100", "010301030100", "010301030100" } },
	{ &asn_DEF_F, 0,
	  "<F><id>1</id><id2>3</id2><v><INTEGER>5</INTEGER></v></F>",
	  { "300b800101810103a203020105", "010101030150", "010101030105" } },
	{ &asn_DEF_F, 0,
	  "<F><id>3</id><id2>2</id2><v><BOOLEAN><false/></BOOLEAN></v></F>",
	  { "300b800103810102a203010100", "010301020100", "010301020100" } },
	{ &asn_DEF_F, 0,
	  "<F><id>2</id><id2>1</id2><v><Sq1><a>7</a></Sq1></v></F>",
	  { "300d800102810101a2053003800107", "01020101020107", "01020101020107" } },
	{ &asn_DEF_L, 1,
	  "<L><id>2</id><id2>2</id2><l><OPEN_TYPE><INTEGER>5</INTEGER></OPEN_TYPE><OPEN_TYPE><INTEGER>6</INTEGER></OPEN_TYPE></l></L>",
	  { "300e800102810102a206020105020106", "0102010202020105020106", "010201020102020105020106" } },
	{ &asn_DEF_L, 1,
	  "<L><id>1</id><id2>3</id2><l></l></L>",
	  { "3008800101810103a200", "0101010300", "010101030100" } },
	{ &asn_DEF_L, 0,
	  "<L><id>1</id><id2>2</id2><l><OPEN_TYPE><BOOLEAN><true/></BOOLEAN></OPEN_TYPE></l></L>",
	  { "300b800101810102a2030101ff", "01010102010180", "01010102010101ff" } },
	{ &asn_DEF_L, 0,
	  "<L><id>2</id><id2>3</id2><l><OPEN_TYPE><INTEGER>5</INTEGER></OPEN_TYPE></l></L>",
	  { "300b800102810103a203020105", "0102010301020105", "010201030101020105" } },
};

static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_A,
	&asn_DEF_B,
	&asn_DEF_C,
	&asn_DEF_D,
	&asn_DEF_E,
	&asn_DEF_F,
	&asn_DEF_L,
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
