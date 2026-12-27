/*
 * A component relation on a value field which is the element of a list or an
 * alternative of a CHOICE (see 2394-relation-in-list-and-choice-OK.asn1).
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
#include <D.h>
#include <E.h>
#include <H.h>
#include <L.h>
#include <M.h>
#include <N.h>
#include <O.h>
#include <P.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int good;
	const char *xer;
	const char *hex[3];	/* DER, UPER, OER */
} cases[] = {
	{ &asn_DEF_L, 1,
	  "<L><id>1</id><l><INTEGER>10</INTEGER></l></L>",
	  { "3008800101a10302010a", "010101010a", "01010101010a" } },
	{ &asn_DEF_L, 1,
	  "<L><id>2</id><l><INTEGER>20</INTEGER><INTEGER>20</INTEGER></l></L>",
	  { "300b800102a106020114020114", "01020201140114", "0102010201140114" } },
	{ &asn_DEF_L, 1,
	  "<L><id>1</id><l></l></L>",
	  { "3005800101a100", "010100", "01010100" } },
	{ &asn_DEF_L, 0,
	  "<L><id>1</id><l><INTEGER>20</INTEGER></l></L>",
	  { "3008800101a103020114", "0101010114", "010101010114" } },
	{ &asn_DEF_L, 0,
	  "<L><id>1</id><l><INTEGER>10</INTEGER><INTEGER>20</INTEGER></l></L>",
	  { "300b800101a10602010a020114", "010102010a0114", "01010102010a0114" } },
	{ &asn_DEF_L, 0,
	  "<L><id>1</id><l><INTEGER>30</INTEGER></l></L>",
	  { "3008800101a10302011e", "010101011e", "01010101011e" } },
	{ &asn_DEF_M, 1,
	  "<M><id>1</id><l><INTEGER>10</INTEGER></l></M>",
	  { "3008800101a10302010a", "010101010a", "01010101010a" } },
	{ &asn_DEF_M, 1,
	  "<M><id>2</id><l><INTEGER>20</INTEGER><INTEGER>20</INTEGER></l></M>",
	  { "300b800102a106020114020114", "01020201140114", "0102010201140114" } },
	{ &asn_DEF_M, 1,
	  "<M><id>1</id><l></l></M>",
	  { "3005800101a100", "010100", "01010100" } },
	{ &asn_DEF_M, 0,
	  "<M><id>1</id><l><INTEGER>20</INTEGER></l></M>",
	  { "3008800101a103020114", "0101010114", "010101010114" } },
	{ &asn_DEF_M, 0,
	  "<M><id>1</id><l><INTEGER>10</INTEGER><INTEGER>20</INTEGER></l></M>",
	  { "300b800101a10602010a020114", "010102010a0114", "01010102010a0114" } },
	{ &asn_DEF_M, 0,
	  "<M><id>1</id><l><INTEGER>30</INTEGER></l></M>",
	  { "3008800101a10302011e", "010101011e", "01010101011e" } },
	{ &asn_DEF_D, 1,
	  "<D><id>1</id><l><Np>10</Np></l></D>",
	  { "3008800101a10302010a", "010101010a", "01010101010a" } },
	{ &asn_DEF_D, 1,
	  "<D><id>2</id><l><Np>20</Np><Np>20</Np></l></D>",
	  { "300b800102a106020114020114", "01020201140114", "0102010201140114" } },
	{ &asn_DEF_D, 1,
	  "<D><id>1</id><l></l></D>",
	  { "3005800101a100", "010100", "01010100" } },
	{ &asn_DEF_D, 0,
	  "<D><id>1</id><l><Np>20</Np></l></D>",
	  { "3008800101a103020114", "0101010114", "010101010114" } },
	{ &asn_DEF_D, 0,
	  "<D><id>1</id><l><Np>10</Np><Np>20</Np></l></D>",
	  { "300b800101a10602010a020114", "010102010a0114", "01010102010a0114" } },
	{ &asn_DEF_D, 0,
	  "<D><id>1</id><l><Np>30</Np></l></D>",
	  { "3008800101a10302011e", "010101011e", "01010101011e" } },
	{ &asn_DEF_N, 1,
	  "<N><id>1</id><l><Nv>10</Nv></l></N>",
	  { "3008800101a10302010a", "010101010a", "01010101010a" } },
	{ &asn_DEF_N, 1,
	  "<N><id>2</id><l><Nv>20</Nv><Nv>20</Nv></l></N>",
	  { "300b800102a106020114020114", "01020201140114", "0102010201140114" } },
	{ &asn_DEF_N, 1,
	  "<N><id>1</id><l></l></N>",
	  { "3005800101a100", "010100", "01010100" } },
	{ &asn_DEF_N, 0,
	  "<N><id>1</id><l><Nv>20</Nv></l></N>",
	  { "3008800101a103020114", "0101010114", "010101010114" } },
	{ &asn_DEF_N, 0,
	  "<N><id>1</id><l><Nv>10</Nv><Nv>20</Nv></l></N>",
	  { "300b800101a10602010a020114", "010102010a0114", "01010102010a0114" } },
	{ &asn_DEF_N, 0,
	  "<N><id>1</id><l><Nv>30</Nv></l></N>",
	  { "3008800101a10302011e", "010101011e", "01010101011e" } },
	{ &asn_DEF_C, 1,
	  "<C><id>1</id><c><a>10</a></c></C>",
	  { "3008800101a10380010a", "0101008500", "010180010a" } },
	{ &asn_DEF_C, 1,
	  "<C><id>2</id><c><a>20</a></c></C>",
	  { "3008800102a103800114", "0102008a00", "0102800114" } },
	{ &asn_DEF_C, 1,
	  "<C><id>1</id><c><b><true/></b></c></C>",
	  { "3008800101a1038101ff", "0101c0", "010181ff" } },
	{ &asn_DEF_C, 0,
	  "<C><id>1</id><c><a>20</a></c></C>",
	  { "3008800101a103800114", "0101008a00", "0101800114" } },
	{ &asn_DEF_C, 0,
	  "<C><id>1</id><c><a>30</a></c></C>",
	  { "3008800101a10380011e", "0101008f00", "010180011e" } },
	{ &asn_DEF_H, 1,
	  "<H><id>1</id><c><l><INTEGER>10</INTEGER></l></c></H>",
	  { "300a800101a105a00302010a", "010100808500", "0101800101010a" } },
	{ &asn_DEF_H, 1,
	  "<H><id>1</id><c><b><true/></b></c></H>",
	  { "3008800101a1038101ff", "0101c0", "010181ff" } },
	{ &asn_DEF_H, 0,
	  "<H><id>1</id><c><l><INTEGER>20</INTEGER></l></c></H>",
	  { "300a800101a105a003020114", "010100808a00", "01018001010114" } },
	{ &asn_DEF_O, 1,
	  "<O><l></l></O>",
	  { "3002a100", "0000", "000100" } },
	{ &asn_DEF_O, 1,
	  "<O><id>1</id><l><INTEGER>10</INTEGER></l></O>",
	  { "3008800101a10302010a", "808080808500", "8001010101010a" } },
	{ &asn_DEF_O, 0,
	  "<O><l><INTEGER>10</INTEGER></l></O>",
	  { "3005a10302010a", "00808500", "000101010a" } },
	{ &asn_DEF_P, 0,
	  "<P><c><a>10</a></c></P>",
	  { "3005a10380010a", "004280", "0080010a" } },
	{ &asn_DEF_P, 1,
	  "<P><c><b><true/></b></c></P>",
	  { "3005a1038101ff", "60", "0081ff" } },
	{ &asn_DEF_P, 1,
	  "<P><id>2</id><c><a>20</a></c></P>",
	  { "3008800102a103800114", "8081004500", "800102800114" } },
	{ &asn_DEF_E, 1,
	  "<E><id>9</id><l><INTEGER>10</INTEGER></l></E>",
	  { "3008800109a10302010a", "010901010a", "01090101010a" } },
	{ &asn_DEF_E, 1,
	  "<E><id>1</id><l><INTEGER>10</INTEGER></l></E>",
	  { "3008800101a10302010a", "010101010a", "01010101010a" } },
	{ &asn_DEF_E, 0,
	  "<E><id>1</id><l><INTEGER>20</INTEGER></l></E>",
	  { "3008800101a103020114", "0101010114", "010101010114" } },
};

static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_C,
	&asn_DEF_D,
	&asn_DEF_E,
	&asn_DEF_H,
	&asn_DEF_L,
	&asn_DEF_M,
	&asn_DEF_N,
	&asn_DEF_O,
	&asn_DEF_P,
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
