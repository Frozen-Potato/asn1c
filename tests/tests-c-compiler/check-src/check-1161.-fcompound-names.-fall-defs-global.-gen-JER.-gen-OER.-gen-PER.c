#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <U1.h>
#include <U2.h>
#include <N1.h>
#include <N2.h>
#include <V1.h>
#include <V2.h>
#include <W1.h>
#include <W2.h>
#include <W3.h>

/*
 * The types define their inline descriptors as global symbols
 * (-fall-defs-global): the program links only if the names differ, and each
 * type refers to its own.
 */

static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

static void *
from_xer(const char *name, const asn_TYPE_descriptor_t *td, const char *xer) {
	void *dec = NULL;
	asn_dec_rval_t dr = asn_decode(NULL, ATS_BASIC_XER, td, &dec, xer,
				       strlen(xer));
	if(dr.code != RC_OK) {
		fprintf(stderr, "%s: xer decode code=%d\n", name, dr.code);
		abort();
	}
	return dec;
}

/* The value is valid and round trips through every codec */
static void
valid(const char *name, const asn_TYPE_descriptor_t *td, const char *xer) {
	void *src = from_xer(name, td, xer);
	size_t i;
	if(asn_check_constraints(td, src, NULL, NULL) != 0) {
		fprintf(stderr, "%s: constraints\n", name);
		abort();
	}
	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(NULL, codecs[i], td, src);
		void *dec = NULL;
		asn_dec_rval_t dr;
		if(er.result.encoded < 0 || !er.buffer) {
			fprintf(stderr, "%s codec %zu encode failed\n", name, i);
			abort();
		}
		dr = asn_decode(NULL, codecs[i], td, &dec, er.buffer,
				(size_t)er.result.encoded);
		if(dr.code != RC_OK
		   || asn_check_constraints(td, dec, NULL, NULL) != 0) {
			fprintf(stderr, "%s codec %zu decode code=%d\n", name, i, dr.code);
			abort();
		}
		ASN_STRUCT_FREE(*td, dec);
		free(er.buffer);
	}
	ASN_STRUCT_FREE(*td, src);
}

/* The value is not a value of the object set: refused by the decoder or
 * by the constraint check */
static void
invalid(const char *name, const asn_TYPE_descriptor_t *td, const char *xer) {
	void *dec = NULL;
	asn_dec_rval_t dr = asn_decode(NULL, ATS_BASIC_XER, td, &dec, xer,
				       strlen(xer));
	if(dr.code == RC_OK && asn_check_constraints(td, dec, NULL, NULL) == 0) {
		fprintf(stderr, "%s: accepted\n", name);
		abort();
	}
	ASN_STRUCT_FREE(*td, dec);
}

int
main(void) {
	valid("T1", &asn_DEF_T1,
	      "<T1><id><a>1</a></id><val><BOOLEAN><true/></BOOLEAN></val></T1>");
	valid("T1-2", &asn_DEF_T1,
	      "<T1><id><a>2</a></id><val><INTEGER>5</INTEGER></val></T1>");
	valid("T2", &asn_DEF_T2,
	      "<T2><id><a>1</a></id><val><BOOLEAN><true/></BOOLEAN></val></T2>");
	valid("T3", &asn_DEF_T3,
	      "<T3><id><a>2</a><b><false/></b></id><val><INTEGER>5</INTEGER></val></T3>");
	valid("T4", &asn_DEF_T4,
	      "<T4><id><a>2</a></id><val><INTEGER>5</INTEGER></val></T4>");
	valid("U1", &asn_DEF_U1,
	      "<U1><id>1</id><val><BOOLEAN><true/></BOOLEAN></val></U1>");
	valid("U2", &asn_DEF_U2,
	      "<U2><id>2</id><val><INTEGER>5</INTEGER></val></U2>");
	valid("N1", &asn_DEF_N1, "<N1><id><a>3</a></id><e><q/></e></N1>");
	valid("N2", &asn_DEF_N2, "<N2><id><a>4</a></id><e><p/></e></N2>");
	valid("V1", &asn_DEF_V1,
	      "<V1><id><a>1</a></id><val><BOOLEAN><true/></BOOLEAN></val></V1>");
	valid("V2", &asn_DEF_V2,
	      "<V2><id><a>2</a></id><val><INTEGER>5</INTEGER></val></V2>");

	valid("W1", &asn_DEF_W1,
	      "<W1><id><a><x>1</x></a><b><p/></b></id>"
	      "<val><BOOLEAN><true/></BOOLEAN></val></W1>");
	valid("W2", &asn_DEF_W2,
	      "<W2><id><a><x>1</x></a><b><p/></b></id>"
	      "<val><BOOLEAN><false/></BOOLEAN></val></W2>");
	valid("W3", &asn_DEF_W3,
	      "<W3><id><a><x>2</x></a><b><q/></b></id>"
	      "<val><INTEGER>4</INTEGER></val></W3>");

	/* a key outside the object set (not extensible) is refused */
	invalid("T1-bad", &asn_DEF_T1,
	        "<T1><id><a>7</a></id><val><BOOLEAN><true/></BOOLEAN></val></T1>");
	invalid("T3-bad", &asn_DEF_T3,
	        "<T3><id><a>7</a><b><true/></b></id><val><BOOLEAN><true/></BOOLEAN></val></T3>");
	invalid("V2-bad", &asn_DEF_V2,
	        "<V2><id><a>9</a></id><val><BOOLEAN><true/></BOOLEAN></val></V2>");

	/* the members of two types are two descriptors, one each */
	assert(asn_DEF_T1.elements[0].type != asn_DEF_T2.elements[0].type);
	assert(asn_DEF_T1.elements[0].type != asn_DEF_T3.elements[0].type);
	assert(asn_DEF_T1.elements[0].type != asn_DEF_T4.elements[0].type);
	assert(asn_DEF_T1.elements[0].type != asn_DEF_V1.elements[0].type);
	assert(asn_DEF_V1.elements[0].type != asn_DEF_V2.elements[0].type);
	assert(asn_DEF_T1.elements[1].type != asn_DEF_T2.elements[1].type);
	assert(asn_DEF_U1.elements[1].type != asn_DEF_U2.elements[1].type);
	assert(asn_DEF_W1.elements[0].type != asn_DEF_W2.elements[0].type);
	assert(asn_DEF_W1.elements[0].type != asn_DEF_W3.elements[0].type);
	assert(asn_DEF_W2.elements[0].type != asn_DEF_W3.elements[0].type);
	assert(asn_DEF_W1.elements[0].type->elements[0].type
	       != asn_DEF_W2.elements[0].type->elements[0].type);
	assert(asn_DEF_N1.elements[0].type != asn_DEF_N2.elements[0].type);
	assert(asn_DEF_N1.elements[1].type != asn_DEF_N2.elements[1].type);

	printf("OK\n");
	return 0;
}
