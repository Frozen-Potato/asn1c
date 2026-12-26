/*
 * DER writes, and BER reads, a type with any number of tags (X.690 8.14;
 * KNOWN-ISSUES row 734). The expected octets are made by hand.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Three.h>
#include <Four.h>
#include <Nine.h>
#include <Imp.h>
#include <Over.h>
#include <RealN.h>
#include <Octets.h>
#include <Bits.h>
#include <Seq.h>
#include <Set.h>
#include <List.h>
#include <Pick.h>

static void
check(const asn_TYPE_descriptor_t *td, const char *xer, const void *want_v,
      size_t len) {
	const uint8_t *want = want_v;
	uint8_t out[256];
	void *p = 0, *q = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	size_t k, have, off;

	rv = asn_decode(0, ATS_BASIC_XER, td, &p, xer, strlen(xer));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_DER, td, p, out, sizeof(out));
	if(er.encoded != (ssize_t)len || memcmp(out, want, len)) {
		fprintf(stderr, "%s: %zd octets:", td->name, er.encoded);
		for(k = 0; er.encoded > 0 && k < (size_t)er.encoded; k++)
			fprintf(stderr, " %02x", out[k]);
		fprintf(stderr, "\n");
		assert(!"encoding");
	}
	/* The length alone */
	er = der_encode(td, p, 0, 0);
	assert(er.encoded == (ssize_t)len);

	rv = asn_decode(0, ATS_BER, td, &q, want, len);
	assert(rv.code == RC_OK && rv.consumed == len);
	assert(td->op->compare_struct(td, p, q) == 0);
	ASN_STRUCT_FREE(*td, q);

	for(k = 0; k < len; k++) {	/* every truncation */
		q = 0;
		rv = ber_decode(0, td, &q, want, k);
		assert(rv.code == RC_WMORE);
		ASN_STRUCT_FREE(*td, q);
	}
	/* one octet more at a time */
	q = 0;
	off = 0;
	for(have = 1; have <= len; have++) {
		rv = ber_decode(0, td, &q, want + off, have - off);
		off += rv.consumed;
		assert(rv.code == (have == len ? RC_OK : RC_WMORE));
	}
	assert(off == len);
	assert(td->op->compare_struct(td, p, q) == 0);
	ASN_STRUCT_FREE(*td, q);
	ASN_STRUCT_FREE(*td, p);
}

#define	CHECK(T, xer, lit)	check(&asn_DEF_##T, xer, lit, sizeof(lit) - 1)

int
main(void) {
	CHECK(Three, "<Three>5</Three>",
		"\xa2\x07\xa3\x05\xa4\x03\x02\x01\x05");
	CHECK(Four, "<Four>5</Four>",
		"\xa2\x09\xa3\x07\xa4\x05\xa5\x03\x02\x01\x05");
	CHECK(Nine, "<Nine>5</Nine>",
		"\xa1\x13\xa2\x11\xa3\x0f\xa4\x0d\xa5\x0b\xa6\x09\xa7\x07"
		"\xa8\x05\xa9\x03\x02\x01\x05");
	CHECK(Imp, "<Imp>5</Imp>",
		"\xb4\x13\xa2\x11\xa3\x0f\xa4\x0d\xa5\x0b\xa6\x09\xa7\x07"
		"\xa8\x05\xa9\x03\x02\x01\x05");
	CHECK(Over, "<Over>5</Over>",
		"\xb5\x0b\xa2\x09\xa3\x07\xa4\x05\xa5\x03\x02\x01\x05");
	CHECK(RealN, "<RealN>0</RealN>",
		"\xa2\x08\xa3\x06\xa4\x04\xa5\x02\x09\x00");
	CHECK(Octets, "<Octets>AB</Octets>",
		"\xa2\x09\xa3\x07\xa4\x05\xa5\x03\x04\x01\xab");
	CHECK(Bits, "<Bits>1</Bits>",
		"\xa2\x0a\xa3\x08\xa4\x06\xa5\x04\x03\x02\x07\x80");
	/* a: [10] EXPLICIT around four tags; b: [11] in place of [2] */
	CHECK(Seq, "<Seq><a>5</a><b>6</b></Seq>",
		"\xa2\x20\xa3\x1e\xa4\x1c\xa5\x1a\x30\x18"
		"\xaa\x0b\xa2\x09\xa3\x07\xa4\x05\xa5\x03\x02\x01\x05"
		"\xab\x09\xa3\x07\xa4\x05\xa5\x03\x02\x01\x06");
	CHECK(Set, "<Set><a><true/></a></Set>",
		"\xa2\x0d\xa3\x0b\xa4\x09\xa5\x07\x31\x05\xaa\x03\x01\x01\xff");
	CHECK(List, "<List><Four>5</Four></List>",
		"\xa2\x13\xa3\x11\xa4\x0f\xa5\x0d\x30\x0b"
		"\xa2\x09\xa3\x07\xa4\x05\xa5\x03\x02\x01\x05");
	CHECK(Pick, "<Pick><x>5</x></Pick>",
		"\xa2\x15\xa3\x13\xa4\x11\xa5\x0f\xa6\x0d"
		"\xa0\x0b\xa2\x09\xa3\x07\xa4\x05\xa5\x03\x02\x01\x05");
	CHECK(Pick, "<Pick><y><true/></y></Pick>",
		"\xa2\x0d\xa3\x0b\xa4\x09\xa5\x07\xa6\x05\xa1\x03\x01\x01\xff");

	return 0;
}
