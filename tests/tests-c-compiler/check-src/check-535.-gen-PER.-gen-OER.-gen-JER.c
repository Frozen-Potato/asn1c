/*
 * A defined type made directly from a closed object set (Top ::= CL.&id ({S}))
 * has the PER encoding of the class field type: a table constraint is not
 * PER-visible (X.691 10.3.4), and UTCTime / GeneralizedTime are encoded as
 * VisibleString (X.691 10.6.5, 30.5) with 7 bits per character unaligned.
 * The reference to such a type, a tagged reference and the extensible set
 * always did; the type itself wrote 8 bits per character and, for
 * IA5String, VisibleString and NumericString, an unconstrained alphabet.
 * See 535-per-table-id-top-types-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <OCTET_STRING.h>
#include <TopU.h>
#include <TopUx.h>
#include <RefU.h>
#include <TagU.h>
#include <TopG.h>
#include <TopI.h>
#include <TopV.h>
#include <TopN.h>
#include <TopI1.h>
#include <PlainU.h>
#include <PlainG.h>
#include <PlainI.h>
#include <PlainV.h>
#include <PlainN.h>

static size_t
unhex(const char *hex, uint8_t *out) {
	size_t n = 0;
	for(; hex[0]; hex += 2) {
		unsigned int v = 0;
		char two[3];
		two[0] = hex[0];
		two[1] = hex[1];
		two[2] = 0;
		assert(hex[1]);
		assert(sscanf(two, "%x", &v) == 1);
		out[n++] = (uint8_t)v;
	}
	return n;
}

static asn_encode_to_new_buffer_result_t
encode(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
       const char *text) {
	OCTET_STRING_t value;
	asn_encode_to_new_buffer_result_t r;
	memset(&value, 0, sizeof(value));
	assert(OCTET_STRING_fromBuf(&value, text, -1) == 0);
	r = asn_encode_to_new_buffer(0, syn, td, &value);
	assert(r.buffer);
	assert(r.result.encoded > 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &value);
	return r;
}

/*
 * td encodes text as the bytes `hex` (when given), as `plain` does, decodes
 * them back to text and the value passes the constraint check.
 */
static void
check(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
      const asn_TYPE_descriptor_t *plain, const char *text, const char *hex) {
	asn_encode_to_new_buffer_result_t r = encode(syn, td, text);
	asn_encode_to_new_buffer_result_t p;
	OCTET_STRING_t *back = 0;
	size_t size = (size_t)r.result.encoded;
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	asn_dec_rval_t rv;

	if(hex) {
		uint8_t want[64];
		assert(unhex(hex, want) == size);
		assert(memcmp(r.buffer, want, size) == 0);
	}
	if(plain) {
		p = encode(syn, plain, text);
		assert(size == (size_t)p.result.encoded);
		assert(memcmp(r.buffer, p.buffer, size) == 0);
		free(p.buffer);
	}

	rv = asn_decode(0, syn, td, (void **)&back, r.buffer, size);
	assert(rv.code == RC_OK);
	assert(back);
	assert(back->size == strlen(text));
	assert(memcmp(back->buf, text, back->size) == 0);
	assert(asn_check_constraints(td, back, errbuf, &errlen) == 0);
	ASN_STRUCT_FREE(*td, back);
	free(r.buffer);
}

static void
both(const asn_TYPE_descriptor_t *td, const asn_TYPE_descriptor_t *plain,
     const char *text, const char *uper, const char *aper, const char *oer) {
	check(ATS_UNALIGNED_BASIC_PER, td, plain, text, uper);
	check(ATS_ALIGNED_BASIC_PER, td, plain, text, aper);
	check(ATS_BASIC_OER, td, plain, text, oer);
	check(ATS_CANONICAL_OER, td, plain, text, oer);
	/* other tags and no PER: only the value must come back */
	check(ATS_DER, td, 0, text, 0);
	check(ATS_JER, td, 0, text, 0);
}

int
main(void) {
	const char *u = "200101000000Z";
	const char *u_uper = "0d64c183160c583060c1830b40";
	const char *u_aper = "0d3230303130313030303030305a";
	const char *abc_uper = "03c38b18";
	const char *abc_aper = "03616263";

	/* the same value, the same bytes: the type, a reference to it */
	both(&asn_DEF_TopU, &asn_DEF_PlainU, u, u_uper, u_aper, u_aper);
	both(&asn_DEF_RefU, &asn_DEF_PlainU, u, u_uper, u_aper, u_aper);
	both(&asn_DEF_TagU, &asn_DEF_PlainU, u, u_uper, u_aper, u_aper);
	both(&asn_DEF_TopUx, &asn_DEF_PlainU, u, u_uper, u_aper, u_aper);

	both(&asn_DEF_TopG, &asn_DEF_PlainG, "20200101000000Z",
	     "0f64c193060c583160c183060c2d00",
	     "0f32303230303130313030303030305a",
	     "0f32303230303130313030303030305a");

	both(&asn_DEF_TopI, &asn_DEF_PlainI, "abc", abc_uper, abc_aper, abc_aper);
	both(&asn_DEF_TopI1, &asn_DEF_PlainI, "abc", abc_uper, abc_aper, abc_aper);
	both(&asn_DEF_TopV, &asn_DEF_PlainV, "abc", abc_uper, abc_aper, abc_aper);
	both(&asn_DEF_TopN, &asn_DEF_PlainN, "123", "032340", "032340", "03313233");

	/* the old 8 bit layout of the time id is not read as the value */
	{
		uint8_t old[64];
		size_t n = unhex("0d3230303130313030303030305a", old);
		OCTET_STRING_t *back = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER,
		                               &asn_DEF_TopU, (void **)&back,
		                               old, n);
		assert(rv.code != RC_OK || !back || back->size != strlen(u)
		       || memcmp(back->buf, u, back->size) != 0);
		ASN_STRUCT_FREE(asn_DEF_TopU, back);
	}

	printf("PASS: table id types made directly from a closed set encode as "
	       "their field type\n");
	return 0;
}
