#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <AnyInst.h>
#include <Box.h>

/*
 * INSTANCE OF without a table constraint (KNOWN-ISSUES row 558), BER/DER, XER
 * and JER: the value is held as its undecoded DER bytes, as an ordinary
 * (ANY has no canonical XER)
 * CL.&Type member.
 */

enum codec { DER, XER, JER, NCODECS };
static const enum asn_transfer_syntax syntax[NCODECS] = {
	ATS_DER, ATS_BASIC_XER, ATS_JER_MINIFIED
};

static uint8_t out[4096];

static size_t
encode(enum codec c, asn_TYPE_descriptor_t *td, const void *st) {
	asn_enc_rval_t er = asn_encode_to_buffer(NULL, syntax[c], td, st,
						 out, sizeof(out));
	assert(er.encoded >= 0 && (size_t)er.encoded <= sizeof(out));
	return er.encoded;
}

static size_t
unhex(const char *h, uint8_t *b) {
	size_t i, n = strlen(h) / 2;
	for(i = 0; i < n; i++) {
		unsigned v;
		assert(sscanf(h + 2 * i, "%2x", &v) == 1);
		b[i] = v;
	}
	return n;
}

/* The value of the DER bytes, in every codec and back */
static void
vector(asn_TYPE_descriptor_t *td, const char *der) {
	static uint8_t derb[256], first[4096];
	size_t derlen = unhex(der, derb);
	void *st = NULL;
	asn_dec_rval_t rv = ber_decode(NULL, td, &st, derb, derlen);
	int c;

	assert(rv.code == RC_OK && rv.consumed == derlen);
	assert(asn_check_constraints(td, st, NULL, NULL) == 0);
	assert(encode(DER, td, st) == derlen && !memcmp(out, derb, derlen));
	for(c = DER; c < NCODECS; c++) {
		void *st2 = NULL;
		size_t n = encode(c, td, st);
		memcpy(first, out, n);
		rv = asn_decode(NULL, syntax[c], td, &st2, first, n);
		/* BASIC-XER ends with a newline, which the decoder leaves */
		assert(rv.code == RC_OK && rv.consumed + 1 >= n);
		assert(encode(DER, td, st2) == derlen
		       && !memcmp(out, derb, derlen));
		ASN_STRUCT_FREE(*td, st2);
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	/* [UNIVERSAL 8] IMPLICIT SEQUENCE { type-id, value [0] EXPLICIT } */
	vector(&asn_DEF_AnyInst, "280906022a03a003020105");
	vector(&asn_DEF_Box,
	       "3026"
	       "a00906022a03a003020105"
	       "a116280906022a03a003020105280906022a03a003020105"
	       "820107");
	return 0;
}
