/*
 * An empty OCTET STRING, BIT STRING or character string whose length is a
 * constrained whole number was padded to an octet boundary by the aligned PER
 * encoder and decoder. X.691 11.9.3.3: 'If "n" is zero there shall be no
 * further addition to the field-list'; NOTE 2: padding does not occur then.
 * Every value stands between two BOOLEANs, so a padding shows. See
 * 1760-per-empty-value-no-padding-OK.asn1.
 * The expected octets are worked from the clauses of X.691 quoted above and
 * in the module; they were not taken from the library.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T-O10.h>
#include <T-O254.h>
#include <T-O255.h>
#include <T-O256.h>
#include <T-O257.h>
#include <T-O65535.h>
#include <T-O65536.h>
#include <T-Ou.h>
#include <T-O3.h>
#include <T-O1.h>
#include <T-B40.h>
#include <T-B16.h>
#include <T-B1.h>
#include <T-B255.h>
#include <T-B256.h>
#include <T-Bu.h>
#include <T-I10.h>
#include <T-I1.h>
#include <T-I2.h>
#include <T-I255.h>
#include <T-I300.h>
#include <T-P10.h>
#include <T-N3.h>
#include <T-N4.h>
#include <T-V2.h>
#include <T-V1.h>
#include <T-BM10.h>
#include <T-U10.h>
#include <T-IOA.h>
#include <T-OE.h>
#include <T-IE.h>
#include <T-BE.h>
#include <T-F0.h>
#include <T-BF0.h>
#include <T-IF0.h>
#include <T-F1.h>
#include <T-F3.h>
#include <T-L10.h>
#include <T-S10.h>
#include <T-UT.h>
#include <T-UT10.h>

struct tc {
	const asn_TYPE_descriptor_t *td;
	const char *der;	/* the value */
	const char *uper;
	const char *aper;
};

static const struct tc cases[] = {
	{ &asn_DEF_T_O10,
	  "30088001ff81008201ff",
	  "84", "84" },
	{ &asn_DEF_T_O254,
	  "30088001ff81008201ff",
	  "8040", "8040" },
	{ &asn_DEF_T_O255,
	  "30088001ff81008201ff",
	  "8040", "800080" },
	{ &asn_DEF_T_O256,
	  "30088001ff81008201ff",
	  "8020", "80000080" },
	{ &asn_DEF_T_O257,
	  "30088001ff81008201ff",
	  "8020", "80000080" },
	{ &asn_DEF_T_O65535,
	  "30088001ff81008201ff",
	  "800040", "80000080" },
	{ &asn_DEF_T_O65536,
	  "30088001ff81008201ff",
	  "8040", "800080" },
	{ &asn_DEF_T_Ou,
	  "30088001ff81008201ff",
	  "8040", "800080" },
	{ &asn_DEF_T_O3,
	  "30088001ff81008201ff",
	  "90", "90" },
	{ &asn_DEF_T_O1,
	  "30088001ff81008201ff",
	  "a0", "a0" },
	{ &asn_DEF_T_O10,
	  "30098001ff81013c8201ff",
	  "89e4", "883c80" },
	{ &asn_DEF_T_O10,
	  "300b8001ff81033c3d3e8201ff",
	  "99e1e9f4", "983c3d3e80" },
	{ &asn_DEF_T_O254,
	  "300a8001ff81023c3d8201ff",
	  "811e1ec0", "81003c3d80" },
	{ &asn_DEF_T_B40,
	  "30098001ff8101008201ff",
	  "81", "81" },
	{ &asn_DEF_T_B16,
	  "30098001ff8101008201ff",
	  "82", "82" },
	{ &asn_DEF_T_B1,
	  "30098001ff8101008201ff",
	  "a0", "a0" },
	{ &asn_DEF_T_B255,
	  "30098001ff8101008201ff",
	  "8040", "800080" },
	{ &asn_DEF_T_B256,
	  "30098001ff8101008201ff",
	  "8020", "80000080" },
	{ &asn_DEF_T_B40,
	  "300b8001ff810307a5808201ff",
	  "934b80", "92a5c0" },
	{ &asn_DEF_T_Bu,
	  "30098001ff8101008201ff",
	  "8040", "800080" },
	{ &asn_DEF_T_I10,
	  "30088001ff81008201ff",
	  "84", "84" },
	{ &asn_DEF_T_I1,
	  "30088001ff81008201ff",
	  "a0", "a0" },
	{ &asn_DEF_T_I2,
	  "30088001ff81008201ff",
	  "90", "90" },
	{ &asn_DEF_T_I255,
	  "30088001ff81008201ff",
	  "8040", "800080" },
	{ &asn_DEF_T_I300,
	  "30088001ff81008201ff",
	  "8020", "80000080" },
	{ &asn_DEF_T_I10,
	  "300a8001ff810261628201ff",
	  "961c50", "90616280" },
	{ &asn_DEF_T_P10,
	  "30088001ff81008201ff",
	  "84", "84" },
	{ &asn_DEF_T_P10,
	  "300a8001ff810261628201ff",
	  "961c50", "90616280" },
	{ &asn_DEF_T_N3,
	  "30088001ff81008201ff",
	  "90", "90" },
	{ &asn_DEF_T_N3,
	  "300a8001ff810230318201ff",
	  "c250", "c250" },
	{ &asn_DEF_T_N4,
	  "30088001ff81008201ff",
	  "88", "88" },
	{ &asn_DEF_T_V2,
	  "30088001ff81008201ff",
	  "90", "90" },
	{ &asn_DEF_T_V1,
	  "30088001ff81008201ff",
	  "a0", "a0" },
	{ &asn_DEF_T_BM10,
	  "30088001ff81008201ff",
	  "84", "84" },
	{ &asn_DEF_T_U10,
	  "30088001ff81008201ff",
	  "84", "84" },
	{ &asn_DEF_T_IOA,
	  "30088001ff81008201ff",
	  "84", "84" },
	{ &asn_DEF_T_IOA,
	  "300a8001ff810261628201ff",
	  "90c0", "9018" },
	{ &asn_DEF_T_OE,
	  "30088001ff81008201ff",
	  "c020", "c00080" },
	{ &asn_DEF_T_OE,
	  "300b8001ff81033c3d3e8201ff",
	  "93c3d3e8", "903c3d3e80" },
	{ &asn_DEF_T_IE,
	  "30088001ff81008201ff",
	  "c020", "c00080" },
	{ &asn_DEF_T_BE,
	  "300a8001ff810205a08201ff",
	  "9b", "90b0" },
	{ &asn_DEF_T_F0,
	  "30088001ff81008201ff",
	  "c0", "c0" },
	{ &asn_DEF_T_BF0,
	  "30098001ff8101008201ff",
	  "c0", "c0" },
	{ &asn_DEF_T_IF0,
	  "30088001ff81008201ff",
	  "c0", "c0" },
	{ &asn_DEF_T_F1,
	  "30098001ff81013c8201ff",
	  "9e40", "9e40" },
	{ &asn_DEF_T_F3,
	  "300b8001ff81033c3d3e8201ff",
	  "9e1e9f40", "803c3d3e80" },
	{ &asn_DEF_T_L10,
	  "30088001ffa1008201ff",
	  "84", "84" },
	{ &asn_DEF_T_L10,
	  "300e8001ffa1060101000101ff8201ff",
	  "93", "93" },
	{ &asn_DEF_T_S10,
	  "30088001ffa1008201ff",
	  "84", "84" },
	{ &asn_DEF_T_UT,
	  "30088001ff81008201ff",
	  "8040", "800080" },
	{ &asn_DEF_T_UT10,
	  "30088001ff81008201ff",
	  "8040", "800080" },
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

int
main(void) {
	run(cases, sizeof(cases) / sizeof(cases[0]));
	return 0;
}
