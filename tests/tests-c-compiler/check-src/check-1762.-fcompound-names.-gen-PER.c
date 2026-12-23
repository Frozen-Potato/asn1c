/*
 * The index of a character of a permitted alphabet. A NumericString with a
 * FROM of consecutive characters was encoded with the index in the whole
 * NumericString alphabet ("0" as 1, and "7" of FROM ("0".."7") lost its top
 * bit), and unaligned PER decoded an alphabet of one character as NUL.
 * X.691 30.5.4: the value of the character if the largest value fits in "b"
 * bits, otherwise its index in the permitted alphabet in canonical order.
 * See 1762-per-permitted-alphabet-index-OK.asn1.
 * The expected octets are worked from the clauses of X.691 quoted above and
 * in the module; they were not taken from the library.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T-n1.h>
#include <T-n2.h>
#include <T-n3.h>
#include <T-n4.h>
#include <T-n5.h>
#include <T-n6.h>
#include <T-n7.h>
#include <T-n8.h>
#include <T-n9.h>
#include <T-n10.h>
#include <T-nA.h>
#include <T-nB.h>
#include <T-nC.h>
#include <T-p1.h>
#include <T-p2.h>
#include <T-p3.h>
#include <T-p4.h>
#include <T-i1.h>
#include <T-i2.h>
#include <T-i3.h>
#include <T-i4.h>
#include <T-i5.h>
#include <T-i6.h>
#include <T-i7.h>
#include <T-v1.h>
#include <T-v2.h>
#include <T-m1.h>
#include <T-m2.h>
#include <T-m3.h>
#include <T-m4.h>
#include <T-m5.h>
#include <T-u1.h>
#include <T-u2.h>
#include <T-u3.h>
#include <T-u4.h>

struct tc {
	const asn_TYPE_descriptor_t *td;
	const char *der;	/* the value */
	const char *uper;
	const char *aper;
};

static const struct tc cases[] = {
	{ &asn_DEF_T_n1,
	  "30108001ff810830313233343536378201ff",
	  "84029cbbc0", "80080123456780" },
	{ &asn_DEF_T_n1,
	  "30108001ff810837303030303030308201ff",
	  "8470000040", "80087000000080" },
	{ &asn_DEF_T_n2,
	  "30108001ff810830313233343536378201ff",
	  "840091a2b3c0", "80080123456780" },
	{ &asn_DEF_T_n2,
	  "30108001ff810839303030303030308201ff",
	  "844800000040", "80089000000080" },
	{ &asn_DEF_T_n3,
	  "300b8001ff81033535358201ff",
	  "81c0", "800310" },
	{ &asn_DEF_T_n4,
	  "300b8001ff81033133358201ff",
	  "818d", "80031a" },
	{ &asn_DEF_T_n4,
	  "300b8001ff81033531318201ff",
	  "81c1", "800382" },
	{ &asn_DEF_T_n5,
	  "300b8001ff81033039308201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_n5,
	  "300b8001ff81033930308201ff",
	  "81c8", "800390" },
	{ &asn_DEF_T_n6,
	  "300b8001ff81033031328201ff",
	  "8d", "8d" },
	{ &asn_DEF_T_n6,
	  "300b8001ff81033330308201ff",
	  "e1", "e1" },
	{ &asn_DEF_T_n7,
	  "300b8001ff81032020208201ff",
	  "81c0", "800310" },
	{ &asn_DEF_T_n8,
	  "300b8001ff81033839388201ff",
	  "b5", "b5" },
	{ &asn_DEF_T_n8,
	  "300b8001ff81033938388201ff",
	  "b9", "b9" },
	{ &asn_DEF_T_n9,
	  "30108001ff810820303132333435368201ff",
	  "840091a2b3c0", "80080123456780" },
	{ &asn_DEF_T_n9,
	  "30108001ff810839202020202020208201ff",
	  "845000000040", "8008a000000080" },
	{ &asn_DEF_T_n10,
	  "300d8001ff810530313233348201ff",
	  "c05390", "c0012348" },
	{ &asn_DEF_T_n10,
	  "300d8001ff810537303030308201ff",
	  "ce0010", "c0700008" },
	{ &asn_DEF_T_nA,
	  "300b8001ff81032030208201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_nA,
	  "300b8001ff81033020208201ff",
	  "81c8", "800390" },
	{ &asn_DEF_T_nB,
	  "300c8001ff8104333435368201ff",
	  "820dc0", "80041b80" },
	{ &asn_DEF_T_nB,
	  "300c8001ff8104363333338201ff",
	  "826040", "8004c080" },
	{ &asn_DEF_T_nC,
	  "300b8001ff81033132318201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_nC,
	  "300b8001ff81033231318201ff",
	  "81c8", "800390" },
	{ &asn_DEF_T_p1,
	  "30108001ff810861626364656667688201ff",
	  "84029cbbc0", "80080123456780" },
	{ &asn_DEF_T_p1,
	  "30108001ff810868616161616161618201ff",
	  "8470000040", "80087000000080" },
	{ &asn_DEF_T_p2,
	  "300b8001ff8103415a418201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_p2,
	  "300b8001ff81035a41418201ff",
	  "81c8", "800390" },
	{ &asn_DEF_T_p3,
	  "300b8001ff81037a7a7a8201ff",
	  "81c0", "800310" },
	{ &asn_DEF_T_p4,
	  "30108001ff810830313233343536378201ff",
	  "840091a2b3c0", "80080123456780" },
	{ &asn_DEF_T_p4,
	  "30108001ff810839303030303030308201ff",
	  "844800000040", "80089000000080" },
	{ &asn_DEF_T_i1,
	  "30108001ff810861626364656667688201ff",
	  "840091a2b3c0", "80080123456780" },
	{ &asn_DEF_T_i1,
	  "30108001ff810870616161616161618201ff",
	  "847800000040", "8008f000000080" },
	{ &asn_DEF_T_i2,
	  "30108001ff810861626364656667688201ff",
	  "840022190a63c0", "8008616263646566676880" },
	{ &asn_DEF_T_i2,
	  "30108001ff810871616161616161618201ff",
	  "84400000000040", "8008716161616161616180" },
	{ &asn_DEF_T_i3,
	  "300b8001ff81034141418201ff",
	  "81c0", "800310" },
	{ &asn_DEF_T_i4,
	  "300b8001ff81034141418201ff",
	  "c0", "88" },
	{ &asn_DEF_T_i5,
	  "300b8001ff81030001008201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_i5,
	  "300b8001ff81030100008201ff",
	  "81c8", "800390" },
	{ &asn_DEF_T_i6,
	  "300b8001ff8103617a618201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_i6,
	  "300b8001ff81037a61618201ff",
	  "81c8", "800390" },
	{ &asn_DEF_T_i7,
	  "300b8001ff81034141418201ff",
	  "9c", "9880" },
	{ &asn_DEF_T_v1,
	  "300e8001ff81062122232425268201ff",
	  "83029cb0", "800601234580" },
	{ &asn_DEF_T_v1,
	  "300e8001ff81062621212121218201ff",
	  "83500010", "800650000080" },
	{ &asn_DEF_T_v2,
	  "300b8001ff81037e7e7e8201ff",
	  "81c0", "800310" },
	{ &asn_DEF_T_m1,
	  "30188001ff8110006100620063006400650066006700688201ff",
	  "84029cbbc0", "80080123456780" },
	{ &asn_DEF_T_m1,
	  "30188001ff8110006800610061006100610061006100618201ff",
	  "8470000040", "80087000000080" },
	{ &asn_DEF_T_m2,
	  "30188001ff81104e004e014e024e034e044e054e064e078201ff",
	  "840091a2b3c0", "80080123456780" },
	{ &asn_DEF_T_m2,
	  "30188001ff81104e0f4e004e004e004e004e004e004e008201ff",
	  "847800000040", "8008f000000080" },
	{ &asn_DEF_T_m3,
	  "300e8001ff81064e004e004e008201ff",
	  "81c0", "800310" },
	{ &asn_DEF_T_m4,
	  "300e8001ff810600614e00fffd8201ff",
	  "818d", "80031a" },
	{ &asn_DEF_T_m4,
	  "300e8001ff8106fffd006100618201ff",
	  "81c1", "800382" },
	{ &asn_DEF_T_m5,
	  "300e8001ff81060061006200618201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_m5,
	  "300e8001ff81060062006100618201ff",
	  "81c8", "800390" },
	{ &asn_DEF_T_u1,
	  "30288001ff812000000061000000620000006300000064000000650000006600000067000000688201ff",
	  "84029cbbc0", "80080123456780" },
	{ &asn_DEF_T_u1,
	  "30288001ff812000000068000000610000006100000061000000610000006100000061000000618201ff",
	  "8470000040", "80087000000080" },
	{ &asn_DEF_T_u2,
	  "30148001ff810c0000006100010000000000618201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_u2,
	  "30148001ff810c0001000000000061000000618201ff",
	  "81c8", "800390" },
	{ &asn_DEF_T_u3,
	  "30148001ff810c0002000000020000000200008201ff",
	  "81c0", "800310" },
	{ &asn_DEF_T_u4,
	  "30148001ff810c0000007800000079000000788201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_u4,
	  "30148001ff810c0000007900000078000000788201ff",
	  "81c8", "800390" },
};

#define BUFSZ	20000

static size_t
unhex(const char *h, uint8_t *out) {
	size_t n = 0;
	for(; h[0]; h += 2) {
		unsigned int v;
		assert(n < BUFSZ);
		assert(sscanf(h, "%2x", &v) == 1);
		out[n++] = v;
	}
	return n;
}

static void
decode_is(const struct tc *t, enum asn_transfer_syntax syntax,
          const uint8_t *in, size_t len, const char *what) {
	uint8_t want[BUFSZ], got[BUFSZ];
	size_t want_len = unhex(t->der, want);
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, t->td, &st, in, len);
	asn_enc_rval_t er;

	if(rv.code != RC_OK || rv.consumed != len) {
		printf("%s %s: decode code %d, consumed %u of %u\n", t->td->name,
		       what, (int)rv.code, (unsigned)rv.consumed, (unsigned)len);
		assert(!"decode");
	}
	er = asn_encode_to_buffer(0, ATS_DER, t->td, st, got, sizeof(got));
	if(er.encoded != (ssize_t)want_len || memcmp(got, want, want_len)) {
		printf("%s %s: another value decoded\n", t->td->name, what);
		assert(!"value");
	}
	ASN_STRUCT_FREE(*t->td, st);
}

static void
check(const struct tc *t, enum asn_transfer_syntax syntax, const char *hex,
      const char *what) {
	uint8_t der[BUFSZ], want[BUFSZ], got[BUFSZ];
	size_t der_len = unhex(t->der, der);
	size_t want_len = unhex(hex, want);
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_DER, t->td, &st, der, der_len);
	asn_enc_rval_t er;

	assert(rv.code == RC_OK && rv.consumed == der_len);
	er = asn_encode_to_buffer(0, syntax, t->td, st, got, sizeof(got));
	if(er.encoded != (ssize_t)want_len || memcmp(got, want, want_len)) {
		ssize_t i;
		printf("%s %s %s: got ", t->td->name, what, t->der);
		for(i = 0; i < er.encoded && i < 40; i++) printf("%02x", got[i]);
		printf(", expected %s\n", hex);
		assert(!"encode");
	}
	ASN_STRUCT_FREE(*t->td, st);
	decode_is(t, syntax, want, want_len, what);
}

static void
run(const struct tc *t, size_t n) {
	size_t i;
	for(i = 0; i < n; i++) {
		check(&t[i], ATS_UNALIGNED_BASIC_PER, t[i].uper, "UPER");
		check(&t[i], ATS_ALIGNED_BASIC_PER, t[i].aper, "APER");
	}
}

/* A character with the top bit of its first octet set: no int overflow */
static void
high_code(void) {
	static uint8_t ch[4] = { 0x80, 0, 0, 0x61 };
	uint8_t out[16];
	asn_enc_rval_t er;
	T_u1_t st;

	memset(&st, 0, sizeof(st));
	st.v.buf = ch;
	st.v.size = sizeof(ch);
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T_u1,
	                          &st, out, sizeof(out));
	assert(er.encoded == -1);	/* not in ("a".."h") */
}

int
main(void) {
	run(cases, sizeof(cases) / sizeof(cases[0]));
	high_code();
	return 0;
}
