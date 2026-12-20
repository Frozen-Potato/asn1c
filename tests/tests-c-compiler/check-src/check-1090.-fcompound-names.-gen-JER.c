#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <PR.h>
#include <PR0.h>
#include <PQ.h>
#include <PT.h>
#include <PC.h>
#include <PL.h>
#include <PS.h>
#include <PO.h>
#include <PP.h>
#include <PX.h>
#include <PE.h>

static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_BASIC_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

static void
free_buf(void *p) {
	free(p);
}

/* The DER of a value, in a buffer to free */
static unsigned char *
der_of(const asn_TYPE_descriptor_t *td, const void *st, size_t *len) {
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(NULL, ATS_DER, td, st);
	assert(er.result.encoded > 0 && er.buffer);
	*len = (size_t)er.result.encoded;
	return er.buffer;
}

/* Round trip through every codec: decoded values pass the checks and
 * have the same DER */
static void
roundtrip(const char *name, const asn_TYPE_descriptor_t *td, const void *src) {
	size_t i, len0, len1;
	unsigned char *der0 = der_of(td, src, &len0);
	assert(asn_check_constraints(td, src, NULL, NULL) == 0);
	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(NULL, codecs[i], td, src);
		void *dec = NULL;
		asn_dec_rval_t dr;
		unsigned char *der1;
		if(er.result.encoded < 0 || !er.buffer) {
			fprintf(stderr, "%s codec %zu encode failed\n", name, i);
			abort();
		}
		dr = asn_decode(NULL, codecs[i], td, &dec, er.buffer,
				(size_t)er.result.encoded);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s codec %zu decode code=%d\n", name, i, dr.code);
			abort();
		}
		if(asn_check_constraints(td, dec, NULL, NULL) != 0) {
			fprintf(stderr, "%s codec %zu: constraints\n", name, i);
			abort();
		}
		der1 = der_of(td, dec, &len1);
		assert(len1 == len0 && memcmp(der0, der1, len0) == 0);
		free_buf(der1);
		ASN_STRUCT_FREE(*td, dec);
		free_buf(er.buffer);
	}
	free_buf(der0);
}

/*
 * The BER/DER `hex` is a value without the key, whose DER is itself. It is
 * decoded, the key is absent in the structure and is not refused by the
 * checks; the value round trips.
 */
static void
omitted(const char *name, const asn_TYPE_descriptor_t *td, const void *hex,
        size_t len, size_t id_offset, int id_member) {
	void *dec = NULL;
	asn_dec_rval_t dr = ber_decode(NULL, td, &dec, hex, len);
	size_t dlen;
	unsigned char *der;
	if(dr.code != RC_OK || dr.consumed != len) {
		fprintf(stderr, "%s: decode code=%d\n", name, dr.code);
		abort();
	}
	der = der_of(td, dec, &dlen);
	assert(dlen == len && memcmp(der, hex, len) == 0);
	free_buf(der);
	roundtrip(name, td, dec);
	/* the decoder has put the default in: without it (the application did
	 * not set it) the key is NULL, the same value */
	{
		void **idp = (void **)((char *)dec + id_offset);
		assert(*idp != NULL);
		ASN_STRUCT_FREE(*td->elements[id_member].type, *idp);
		*idp = NULL;
	}
	roundtrip(name, td, dec);
	ASN_STRUCT_FREE(*td, dec);
}

/* the same value is not valid as another type when the key is omitted */
static void
refused(const char *name, const asn_TYPE_descriptor_t *td, const void *hex,
        size_t len) {
	void *dec = NULL;
	asn_dec_rval_t dr = ber_decode(NULL, td, &dec, hex, len);
	if(dr.code == RC_OK && asn_check_constraints(td, dec, NULL, NULL) == 0) {
		fprintf(stderr, "%s: accepted\n", name);
		abort();
	}
	ASN_STRUCT_FREE(*td, dec);
}

/* a value in XER: it is as valid as the DER of the same value */
static void
xer_ok(const char *name, const asn_TYPE_descriptor_t *td, const char *xer) {
	void *dec = NULL;
	asn_dec_rval_t dr = asn_decode(NULL, ATS_CANONICAL_XER, td, &dec, xer,
				       strlen(xer));
	if(dr.code != RC_OK) {
		fprintf(stderr, "%s: xer decode code=%d\n", name, dr.code);
		abort();
	}
	roundtrip(name, td, dec);
	ASN_STRUCT_FREE(*td, dec);
}

int
main(void) {
	static const unsigned char int5[] = { 0x30, 0x05, 0xa1, 0x03, 0x02, 0x01, 0x05 };
	static const unsigned char set5[] = { 0x31, 0x05, 0xa1, 0x03, 0x02, 0x01, 0x05 };
	static const unsigned char str0[] = { 0x30, 0x05, 0xa1, 0x03, 0x0c, 0x01, 0x61 };
	static const unsigned char bool1[] = { 0x30, 0x05, 0xa1, 0x03, 0x01, 0x01, 0xff };
	static const unsigned char out5[] = { 0x30, 0x07, 0xa1, 0x05, 0xa0, 0x03, 0x02, 0x01, 0x05 };
	static const unsigned char pth5[] = { 0x30, 0x07, 0xa0, 0x00, 0xa1, 0x03, 0x02, 0x01, 0x05 };

	/* REAL DEFAULT 2.5 and DEFAULT 0 */
	omitted("PR", &asn_DEF_PR, int5, sizeof(int5), offsetof(PR_t, id), 0);
	omitted("PR0", &asn_DEF_PR0, str0, sizeof(str0), offsetof(PR0_t, id), 0);
	refused("PR-bool", &asn_DEF_PR, bool1, sizeof(bool1));
	refused("PR0-int", &asn_DEF_PR0, int5, sizeof(int5));
	{
		PR_t s;
		double id = 1.5;
		memset(&s, 0, sizeof(s));
		s.id = &id;
		s.val.present = PR__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		roundtrip("PR-other", &asn_DEF_PR, &s);
		id = 2.5;
		s.val.present = PR__val_PR_INTEGER;
		s.val.choice.INTEGER = 5;
		roundtrip("PR-dflt", &asn_DEF_PR, &s);
		/* the default given is DER-omitted */
		{
			size_t len;
			unsigned char *der = der_of(&asn_DEF_PR, &s, &len);
			assert(len == sizeof(int5) && memcmp(der, int5, len) == 0);
			free_buf(der);
		}
	}
	/* the constructed types */
	omitted("PQ", &asn_DEF_PQ, int5, sizeof(int5), offsetof(PQ_t, id), 0);
	omitted("PT", &asn_DEF_PT, set5, sizeof(set5), offsetof(PT_t, id), 0);
	omitted("PC", &asn_DEF_PC, int5, sizeof(int5), offsetof(PC_t, id), 0);
	omitted("PL", &asn_DEF_PL, int5, sizeof(int5), offsetof(PL_t, id), 0);
	omitted("PS", &asn_DEF_PS, int5, sizeof(int5), offsetof(PS_t, id), 0);
	refused("PQ-bool", &asn_DEF_PQ, bool1, sizeof(bool1));
	refused("PT-bool", &asn_DEF_PT, bool1, sizeof(bool1));
	refused("PC-bool", &asn_DEF_PC, bool1, sizeof(bool1));
	refused("PL-bool", &asn_DEF_PL, bool1, sizeof(bool1));
	refused("PS-bool", &asn_DEF_PS, bool1, sizeof(bool1));
	/* the default, and another value, written */
	xer_ok("PQ-dflt", &asn_DEF_PQ,
	       "<PQ><id><a>2</a></id><val><INTEGER>5</INTEGER></val></PQ>");
	xer_ok("PQ-other", &asn_DEF_PQ,
	       "<PQ><id><a>1</a></id><val><BOOLEAN><true/></BOOLEAN></val></PQ>");
	xer_ok("PT-dflt", &asn_DEF_PT,
	       "<PT><id><a>2</a><b><false/></b></id><val><INTEGER>5</INTEGER></val></PT>");
	xer_ok("PT-other", &asn_DEF_PT,
	       "<PT><id><a>1</a><b><true/></b></id><val><BOOLEAN><true/></BOOLEAN></val></PT>");
	xer_ok("PC-dflt", &asn_DEF_PC,
	       "<PC><id><y><true/></y></id><val><INTEGER>5</INTEGER></val></PC>");
	xer_ok("PC-other", &asn_DEF_PC,
	       "<PC><id><x>1</x></id><val><BOOLEAN><true/></BOOLEAN></val></PC>");
	xer_ok("PL-dflt", &asn_DEF_PL,
	       "<PL><id><INTEGER>1</INTEGER><INTEGER>2</INTEGER></id>"
	       "<val><INTEGER>5</INTEGER></val></PL>");
	xer_ok("PL-other", &asn_DEF_PL,
	       "<PL><id><INTEGER>1</INTEGER></id><val><BOOLEAN><true/></BOOLEAN></val></PL>");
	xer_ok("PS-dflt", &asn_DEF_PS,
	       "<PS><id><INTEGER>2</INTEGER><INTEGER>1</INTEGER></id>"
	       "<val><INTEGER>5</INTEGER></val></PS>");
	xer_ok("PS-other", &asn_DEF_PS,
	       "<PS><id><INTEGER>1</INTEGER></id><val><BOOLEAN><true/></BOOLEAN></val></PS>");
	/* the key in an outer SEQUENCE, and on a path */
	omitted("PO", &asn_DEF_PO, out5, sizeof(out5), offsetof(PO_t, id), 0);
	{
		void *dec = NULL;
		asn_dec_rval_t dr = ber_decode(NULL, &asn_DEF_PP, &dec, pth5, sizeof(pth5));
		assert(dr.code == RC_OK && dr.consumed == sizeof(pth5));
		assert(asn_check_constraints(&asn_DEF_PP, dec, NULL, NULL) == 0);
		roundtrip("PP", &asn_DEF_PP, dec);
		ASN_STRUCT_FREE(asn_DEF_PP, dec);
	}
	/* an OPTIONAL key that is missing stays absent (X.682 10.18) */
	{
		PX_t s;
		memset(&s, 0, sizeof(s));
		s.val.present = PX__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		assert(asn_check_constraints(&asn_DEF_PX, &s, NULL, NULL) != 0);
	}
	/* a default that selects no object of an extensible set */
	refused("PE", &asn_DEF_PE, int5, sizeof(int5));
	return 0;
}
