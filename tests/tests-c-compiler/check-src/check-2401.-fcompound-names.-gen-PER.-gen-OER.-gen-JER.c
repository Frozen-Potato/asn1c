/*
 * A component relation with several "@" (see
 * 2401-relation-on-several-components-OK.asn1).
 * The row is one with the value of every referenced component: its type
 * decodes, else nothing does; a value field has to have the value of such a
 * row; every syntax decodes what it encodes into an equal value. Random
 * values pass.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Three.h>
#include <Levels.h>
#include <After.h>
#include <Opt.h>
#include <List.h>
#include <Unordered.h>
#include <Values.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int how;	/* 1: good, 0: refused by the check, -1: not decoded */
	const char *xer;
	const char *hex[3];	/* DER, UPER, OER */
} cases[] = {
	{ &asn_DEF_Three, 1,
	  "<Three><a>1</a><b><x/></b><c>AA</c><n>10</n><v><BOOLEAN><true/></BOOLEAN></v></Three>",
	  { "30118001018101008201aa83010aa4030101ff", "8080806a8042806000", "8001010001aa010a01ff" } },
	{ &asn_DEF_Three, 1,
	  "<Three><a>1</a><b><x/></b><c>BB</c><n>20</n><v><INTEGER>5</INTEGER></v></Three>",
	  { "30118001018101008201bb830114a403020105", "8080806ec04500804140", "8001010001bb0114020105" } },
	{ &asn_DEF_Three, 1,
	  "<Three><a>1</a><b><y/></b><c>AA</c><n>30</n><v><NULL/></v></Three>",
	  { "30108001018101018201aa83011ea4020500", "8080c06a8047804000", "8001010101aa011e00" } },
	{ &asn_DEF_Three, 1,
	  "<Three><a>2</a><b><x/></b><c>AA</c><n>40</n><v><IA5String>hi</IA5String></v></Three>",
	  { "30128001028101008201aa830128a40416026869", "8081006a804a00c0b46900", "8001020001aa012803026869" } },
	{ &asn_DEF_Three, 1,
	  "<Three><a>2</a><b><y/></b><c>BB</c><v><INTEGER>5</INTEGER></v></Three>",
	  { "300e8001028101018201bba403020105", "0081406ec0804140", "0001020101bb020105" } },
	/* no field is UNIQUE and the set is extensible: n is not an error
	 * (X.681 12.9, E.2) */
	{ &asn_DEF_Three, 1,
	  "<Three><a>1</a><b><x/></b><c>BB</c><n>10</n><v><INTEGER>5</INTEGER></v></Three>",
	  { "30118001018101008201bb83010aa403020105", "8080806ec04280804140", "8001010001bb010a020105" } },
	{ &asn_DEF_Three, -1,
	  "<Three><a>1</a><b><x/></b><c>BB</c><v><BOOLEAN><true/></BOOLEAN></v></Three>",
	  { 0, 0, 0 } },
	{ &asn_DEF_Three, -1,
	  "<Three><a>2</a><b><x/></b><c>BB</c><v><BOOLEAN><true/></BOOLEAN></v></Three>",
	  { 0, 0, 0 } },
	{ &asn_DEF_Three, -1,
	  "<Three><a>2</a><b><y/></b><c>AA</c><v><INTEGER>5</INTEGER></v></Three>",
	  { 0, 0, 0 } },
	{ &asn_DEF_Levels, 1,
	  "<Levels><a>1</a><in><b><y/></b><d><c>AA</c><v><NULL/></v></d></in></Levels>",
	  { "3011800101a10c800101a1078001aaa1020500", "010180d5008000", "01010101aa00" } },
	{ &asn_DEF_Levels, -1,
	  "<Levels><a>2</a><in><b><y/></b><d><c>AA</c><v><NULL/></v></d></in></Levels>",
	  { 0, 0, 0 } },
	{ &asn_DEF_After, 1,
	  "<After><v><INTEGER>5</INTEGER></v><a>1</a><b><x/></b><c>BB</c></After>",
	  { "300ea0030201058101018201008301bb", "020105010100dd80", "02010501010001bb" } },
	{ &asn_DEF_After, -1,
	  "<After><v><INTEGER>5</INTEGER></v><a>1</a><b><y/></b><c>BB</c></After>",
	  { 0, 0, 0 } },
	{ &asn_DEF_Opt, 1,
	  "<Opt><a>1</a><v><BOOLEAN><true/></BOOLEAN></v></Opt>",
	  { "3008800101a3030101ff", "9010101800", "90010101ff" } },
	{ &asn_DEF_Opt, 1,
	  "<Opt><a>1</a><b><y/></b><v><NULL/></v></Opt>",
	  { "300a800101810101a3020500", "d010180800", "d001010100" } },
	{ &asn_DEF_Opt, 1,
	  "<Opt><a>1</a></Opt>",
	  { "3003800101", "801010", "800101" } },
	{ &asn_DEF_Opt, 1,
	  "<Opt></Opt>",
	  { "3000", "00", "00" } },
	{ &asn_DEF_Opt, -1,
	  "<Opt><v><BOOLEAN><true/></BOOLEAN></v></Opt>",
	  { 0, 0, 0 } },
	{ &asn_DEF_Opt, -1,
	  "<Opt><a>1</a><v><INTEGER>5</INTEGER></v></Opt>",
	  { 0, 0, 0 } },
	{ &asn_DEF_List, 1,
	  "<List><a>1</a><b><x/></b><c>BB</c><l><OPEN_TYPE><INTEGER>5</INTEGER></OPEN_TYPE><OPEN_TYPE><INTEGER>5</INTEGER></OPEN_TYPE></l></List>",
	  { "30118001018101008201bba306020105020105", "010100dd8101008281008280", "01010001bb0102020105020105" } },
	{ &asn_DEF_List, -1,
	  "<List><a>1</a><b><x/></b><c>BB</c><l><OPEN_TYPE><BOOLEAN><true/></BOOLEAN></OPEN_TYPE></l></List>",
	  { 0, 0, 0 } },
	{ &asn_DEF_Unordered, 1,
	  "<Unordered><a>2</a><b><x/></b><c>AA</c><v><IA5String>hi</IA5String></v></Unordered>",
	  { "310f8001028101008201aaa30416026869", "010200d5018168d200", "01020001aa03026869" } },
	{ &asn_DEF_Unordered, -1,
	  "<Unordered><a>2</a><b><x/></b><c>AA</c><v><INTEGER>5</INTEGER></v></Unordered>",
	  { 0, 0, 0 } },
	{ &asn_DEF_Values, 1,
	  "<Values><a>1</a><b><x/></b><c>AA</c><n>10</n><v><BOOLEAN><true/></BOOLEAN></v></Values>",
	  { "30118001018101008201aa83010aa4030101ff", "010100d5008500c000", "01010001aa010a01ff" } },
	{ &asn_DEF_Values, 1,
	  "<Values><a>1</a><b><x/></b><c>AA</c><n>11</n><v><BOOLEAN><true/></BOOLEAN></v></Values>",
	  { "30118001018101008201aa83010ba4030101ff", "010100d5008580c000", "01010001aa010b01ff" } },
	{ &asn_DEF_Values, 0,
	  "<Values><a>1</a><b><x/></b><c>AA</c><n>20</n><v><BOOLEAN><true/></BOOLEAN></v></Values>",
	  { "30118001018101008201aa830114a4030101ff", "010100d5008a00c000", "01010001aa011401ff" } },
	{ &asn_DEF_Values, 1,
	  "<Values><a>1</a><b><x/></b><c>BB</c><n>20</n><v><INTEGER>5</INTEGER></v></Values>",
	  { "30118001018101008201bb830114a403020105", "010100dd808a01008280", "01010001bb0114020105" } },
	{ &asn_DEF_Values, 0,
	  "<Values><a>1</a><b><x/></b><c>BB</c><n>10</n><v><INTEGER>5</INTEGER></v></Values>",
	  { "30118001018101008201bb83010aa403020105", "010100dd808501008280", "01010001bb010a020105" } },
};

static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_Three,
	&asn_DEF_Levels,
	&asn_DEF_After,
	&asn_DEF_Opt,
	&asn_DEF_List,
	&asn_DEF_Unordered,
	&asn_DEF_Values,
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
	if((rv.code == RC_OK) != (c->how >= 0)) {
		fprintf(stderr, "%s: %s\n",
			c->how >= 0 ? "not decoded" : "decoded", c->xer);
		ASN_STRUCT_FREE(*c->td, st);
		return 1;
	}
	if(c->how < 0) {
		ASN_STRUCT_FREE(*c->td, st);
		return 0;
	}
	if(passes(c->td, st) != c->how) {
		fprintf(stderr, "%s: %s\n", c->how ? "refused" : "accepted",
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
			if(!c->hex[i] || strcmp(hex, c->hex[i])) {
				fprintf(stderr, "syntax %d: \"%s\": %s\n",
					(int)syns[i], hex, c->xer);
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

/*
 * The octets of a good value with one of the three keys changed to name no
 * row are not decoded.
 */
static int
decode_other_key(void) {
	static const uint8_t good[] = { 0x30, 0x11, 0x80, 0x01, 0x01, 0x81,
		0x01, 0x00, 0x82, 0x01, 0xaa, 0x83, 0x01, 0x0a, 0xa4, 0x03,
		0x01, 0x01, 0xff };
	static const int at[] = { 4, 7, 10 };	/* a, b, c */
	int k, failed = 0;

	for(k = -1; k < 3; k++) {
		uint8_t buf[sizeof(good)];
		void *st = 0;
		asn_dec_rval_t rv;
		memcpy(buf, good, sizeof(good));
		if(k >= 0) buf[at[k]] ^= k == 1 ? 0x01 : 0x03;
		rv = asn_decode(0, ATS_DER, &asn_DEF_Three, &st, buf,
				sizeof(buf));
		if((rv.code == RC_OK) != (k < 0)) {
			fprintf(stderr, "key %d changed: %d\n", k,
				(int)rv.code);
			failed++;
		}
		ASN_STRUCT_FREE(asn_DEF_Three, st);
	}
	return failed;
}

/* returns the number of random values which are not made or do not pass */
static int
fill(const asn_TYPE_descriptor_t *td) {
	int k, failed = 0;

	for(k = 0; k < 500; k++) {
		void *st = 0;
		if(asn_random_fill(td, &st, 300) != 0 || !passes(td, st))
			failed++;
		ASN_STRUCT_FREE(*td, st);
	}
	if(failed)
		fprintf(stderr, "%s: %d random values\n", td->name, failed);
	return failed;
}

int
main(void) {
	size_t i;
	int failed = 0;

	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		failed += check(&cases[i]);
	failed += decode_other_key();
	for(i = 0; i < sizeof(types) / sizeof(types[0]); i++)
		failed += fill(types[i]);
	if(failed) fprintf(stderr, "%d failures\n", failed);
	return failed != 0;
}
