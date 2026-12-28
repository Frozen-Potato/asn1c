/*
 * Components typed by a value set field (see
 * 2421-value-set-field-member-OK.asn1): the values of the value sets of the
 * rows (X.682 10.6 c), with a component relation of the rows selected (10.20).
 * Every syntax decodes what it encodes into an equal value which is checked
 * the same way; PER and OER octets are those of the plain INTEGER (X.691
 * 10.3.4, 10.3.5). Random values pass.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T.h>
#include <U.h>
#include <V.h>
#include <D.h>
#include <E.h>
#include <G.h>
#include <F.h>
#include <H.h>
#include <L.h>
#include <M.h>
#include <N.h>
#include <Pt.h>
#include <Pu.h>

static const struct test_case {
	asn_TYPE_descriptor_t *td;
	int good;
	const char *xer;
} cases[] = {
	{ &asn_DEF_T, 1,
	  "<T><id>1</id><x>1</x></T>" },
	{ &asn_DEF_T, 1,
	  "<T><id>1</id><x>2</x></T>" },
	{ &asn_DEF_T, 0,
	  "<T><id>1</id><x>3</x></T>" },
	{ &asn_DEF_T, 1,
	  "<T><id>2</id><x>3</x></T>" },
	{ &asn_DEF_T, 1,
	  "<T><id>2</id><x>5</x></T>" },
	{ &asn_DEF_T, 0,
	  "<T><id>2</id><x>1</x></T>" },
	{ &asn_DEF_T, 0,
	  "<T><id>2</id><x>6</x></T>" },
	{ &asn_DEF_T, 0,
	  "<T><id>3</id><x>1</x></T>" },
	{ &asn_DEF_T, 1,
	  "<T><id>4</id><x>9</x></T>" },
	{ &asn_DEF_T, 1,
	  "<T><id>4</id><x>20</x></T>" },
	{ &asn_DEF_T, 1,
	  "<T><id>4</id><x>1000000</x></T>" },
	{ &asn_DEF_T, 0,
	  "<T><id>4</id><x>19</x></T>" },
	{ &asn_DEF_T, 0,
	  "<T><id>4</id><x>3</x></T>" },
	{ &asn_DEF_T, 1,
	  "<T><id>3</id></T>" },
	{ &asn_DEF_U, 1,
	  "<U><x>1</x></U>" },
	{ &asn_DEF_U, 1,
	  "<U><x>3</x></U>" },
	{ &asn_DEF_U, 1,
	  "<U><x>9</x></U>" },
	{ &asn_DEF_U, 1,
	  "<U><x>100</x></U>" },
	{ &asn_DEF_U, 0,
	  "<U><x>6</x></U>" },
	{ &asn_DEF_U, 0,
	  "<U><x>0</x></U>" },
	{ &asn_DEF_U, 0,
	  "<U><x>-5</x></U>" },
	{ &asn_DEF_U, 0,
	  "<U><x>19</x></U>" },
	{ &asn_DEF_V, 1,
	  "<V><x>12345</x></V>" },
	{ &asn_DEF_D, 1,
	  "<D><id>1</id><d>7</d></D>" },
	{ &asn_DEF_D, 1,
	  "<D><id>2</id><d>8</d></D>" },
	{ &asn_DEF_D, 0,
	  "<D><id>2</id><d>7</d></D>" },
	{ &asn_DEF_D, 0,
	  "<D><id>1</id><d>8</d></D>" },
	{ &asn_DEF_E, 1,
	  "<E><id>1</id><x>1</x></E>" },
	{ &asn_DEF_E, 0,
	  "<E><id>1</id><x>3</x></E>" },
	{ &asn_DEF_E, 1,
	  "<E><id>2</id><x>3</x></E>" },
	{ &asn_DEF_E, 0,
	  "<E><id>2</id><x>1</x></E>" },
	{ &asn_DEF_E, 1,
	  "<E><id>9</id><x>77</x></E>" },
	{ &asn_DEF_G, 1,
	  "<G><id>1</id><x>1</x></G>" },
	{ &asn_DEF_G, 1,
	  "<G><id>1</id><x>77</x></G>" },
	{ &asn_DEF_G, 1,
	  "<G><id>2</id><x>3</x></G>" },
	{ &asn_DEF_G, 0,
	  "<G><id>2</id><x>1</x></G>" },
	{ &asn_DEF_F, 1,
	  "<F><k>1</k><x>10</x></F>" },
	{ &asn_DEF_F, 1,
	  "<F><k>1</k><x>11</x></F>" },
	{ &asn_DEF_F, 0,
	  "<F><k>1</k><x>12</x></F>" },
	{ &asn_DEF_F, 1,
	  "<F><k>2</k><x>12</x></F>" },
	{ &asn_DEF_F, 0,
	  "<F><k>2</k><x>10</x></F>" },
	{ &asn_DEF_H, 1,
	  "<H><id>1</id><c><a>2</a></c></H>" },
	{ &asn_DEF_H, 0,
	  "<H><id>1</id><c><a>3</a></c></H>" },
	{ &asn_DEF_H, 0,
	  "<H><id>3</id><c><a>3</a></c></H>" },
	{ &asn_DEF_H, 1,
	  "<H><id>3</id><c><b><true/></b></c></H>" },
	{ &asn_DEF_L, 1,
	  "<L><id>2</id><l><INTEGER>3</INTEGER><INTEGER>4</INTEGER></l></L>" },
	{ &asn_DEF_L, 0,
	  "<L><id>2</id><l><INTEGER>3</INTEGER><INTEGER>1</INTEGER></l></L>" },
	{ &asn_DEF_L, 1,
	  "<L><id>3</id><l></l></L>" },
	{ &asn_DEF_M, 1,
	  "<M><id>1</id><x>2</x></M>" },
	{ &asn_DEF_M, 0,
	  "<M><id>2</id><x>2</x></M>" },
	{ &asn_DEF_M, 1,
	  "<M><id>1</id></M>" },
	{ &asn_DEF_N, 1,
	  "<N><x>2</x></N>" },
	{ &asn_DEF_N, 1,
	  "<N><x>3</x></N>" },
	{ &asn_DEF_N, 0,
	  "<N><x>1</x></N>" },
	{ &asn_DEF_N, 0,
	  "<N><x>6</x></N>" },
};

/* (not U, D... see below) */
static asn_TYPE_descriptor_t *types[] = {
	&asn_DEF_T,
	&asn_DEF_U,
	&asn_DEF_V,
	&asn_DEF_D,
	&asn_DEF_E,
	&asn_DEF_G,
	&asn_DEF_F,
	&asn_DEF_H,
	&asn_DEF_L,
	&asn_DEF_M,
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

/* The octets of the type and of its plain twin, from the same XER */
static int
plain_octets(const asn_TYPE_descriptor_t *td, const asn_TYPE_descriptor_t *plain,
	     const char *body) {
	static const enum asn_transfer_syntax syns[] = {
		ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
		ATS_BASIC_OER
	};
	const asn_TYPE_descriptor_t *t[2];
	asn_encode_to_new_buffer_result_t r[2];
	char xer[200];
	void *st[2] = { 0, 0 };
	size_t i, k;
	int failed = 0;
	t[0] = td;
	t[1] = plain;
	for(k = 0; k < 2; k++) {
		snprintf(xer, sizeof(xer), "<%s>%s</%s>", t[k]->xml_tag, body,
			 t[k]->xml_tag);
		assert(asn_decode(0, ATS_BASIC_XER, t[k], &st[k], xer,
				  strlen(xer)).code == RC_OK);
	}
	for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
		for(k = 0; k < 2; k++) {
			r[k] = asn_encode_to_new_buffer(0, syns[i], t[k], st[k]);
			assert(r[k].buffer && r[k].result.encoded >= 0);
		}
		if(r[0].result.encoded != r[1].result.encoded
		   || memcmp(r[0].buffer, r[1].buffer,
			     (size_t)r[0].result.encoded)) {
			fprintf(stderr, "%s: syntax %d: octets differ: %s\n",
				td->name, (int)syns[i], body);
			failed++;
		}
		free(r[0].buffer);
		free(r[1].buffer);
	}
	ASN_STRUCT_FREE(*td, st[0]);
	ASN_STRUCT_FREE(*plain, st[1]);
	return failed;
}

int
main(void) {
	int failed = 0;
	size_t i;
	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		failed += check(&cases[i]);
	failed += plain_octets(&asn_DEF_T, &asn_DEF_Pt, "<id>1</id><x>2</x>");
	failed += plain_octets(&asn_DEF_T, &asn_DEF_Pt, "<id>4</id><x>70000</x>");
	failed += plain_octets(&asn_DEF_U, &asn_DEF_Pu, "<x>3</x>");
	for(i = 0; i < sizeof(types) / sizeof(types[0]); i++)
		failed += fill(types[i]) != 0;
	if(failed)
		fprintf(stderr, "%d failures\n", failed);
	assert(!failed);
	return 0;
}
