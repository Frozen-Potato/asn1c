/*
 * The unaligned PER encoder added 0 bits to a BIT STRING shorter than the
 * lower bound of its SIZE and sent it as inside the root, so the receiver got
 * another value. X.691 16.6: the extension bit is "set to 1 if the length of
 * this encoding is not within the range of the extension root", and the
 * length then is a semi-constrained whole number. Only a type with a
 * NamedBitList has 0 bits added (16.3). Without an extension marker such a
 * value is refused, as the aligned encoder does.
 * See 1831-per-bit-string-below-root-OK.asn1. The expected octets are worked
 * from these clauses, not taken from the library.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <BIT_STRING.h>
#include <OCTET_STRING.h>
#include <BOOLEAN.h>
#include <constr_SEQUENCE.h>
#include <T-E25.h>
#include <T-E3.h>
#include <T-E20.h>
#include <T-R25.h>
#include <T-R3.h>
#include <T-R20.h>
#include <T-N25.h>
#include <T-M25.h>

/*
 * A value of v: "bits" bits in "hex" (for an OCTET STRING or a character
 * string 8 bits per octet). "uper" and "aper" are the complete encodings of
 * SEQUENCE { b TRUE, v, c TRUE }, NULL where the value is not of the type and
 * the encoder refuses it. "dbits" and "dhex" are what the decoder gives back.
 */
struct tc {
	asn_TYPE_descriptor_t *td;
	unsigned bits;
	const char *hex;
	const char *uper;
	const char *aper;
	unsigned dbits;
	const char *dhex;
};

static const struct tc cases[] = {
	{ &asn_DEF_T_E25, 0, "",
	  "c020", "c00080", 0, "" },
	{ &asn_DEF_T_E25, 1, "80",
	  "c070", "c001c0", 1, "80" },
	{ &asn_DEF_T_E25, 2, "80",
	  "8a", "80a0", 2, "80" },
	{ &asn_DEF_T_E3, 0, "",
	  "c020", "c00080", 0, "" },
	{ &asn_DEF_T_E3, 2, "40",
	  "c098", "c00260", 2, "40" },
	{ &asn_DEF_T_E3, 3, "40",
	  "94", "94", 3, "40" },
	{ &asn_DEF_T_E20, 2, "40",
	  "c098", "c00260", 2, "40" },
	{ &asn_DEF_T_R25, 0, "",
	  NULL, NULL, 0, "" },
	{ &asn_DEF_T_R25, 1, "80",
	  NULL, NULL, 0, "" },
	{ &asn_DEF_T_R25, 2, "80",
	  "94", "80a0", 2, "80" },
	{ &asn_DEF_T_R3, 2, "40",
	  NULL, NULL, 0, "" },
	{ &asn_DEF_T_R20, 2, "40",
	  NULL, NULL, 0, "" },
	{ &asn_DEF_T_N25, 0, "",
	  "82", "8020", 2, "00" },
	{ &asn_DEF_T_N25, 1, "80",
	  "8a", "80a0", 2, "80" },
	{ &asn_DEF_T_M25, 0, "",
	  "84", "8020", 2, "00" },
	{ &asn_DEF_T_M25, 1, "80",
	  "94", "80a0", 2, "80" },
};

static size_t
unhex(uint8_t *out, size_t max, const char *h) {
	size_t n = 0;
	for(; h[0] && h[1]; h += 2) {
		unsigned x;
		assert(n < max);
		assert(sscanf(h, "%2x", &x) == 1);
		out[n++] = (uint8_t)x;
	}
	return n;
}

static void *
member(const asn_TYPE_descriptor_t *td, void *st, int i) {
	return (char *)st + td->elements[i].memb_offset;
}

static void
check(const struct tc *t, enum asn_transfer_syntax syntax, const char *hex) {
	asn_TYPE_descriptor_t *td = t->td;
	const asn_SEQUENCE_specifics_t *sq =
		(const asn_SEQUENCE_specifics_t *)td->specifics;
	int isbit = td->elements[1].type->op == &asn_OP_BIT_STRING;
	uint8_t val[64], want[64], out[128];
	size_t nval = unhex(val, sizeof(val), t->hex);
	size_t nwant, size;
	const uint8_t *buf;
	unsigned bits;
	void *st, *v;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	st = CALLOC(1, sq->struct_size);
	assert(st);
	*(BOOLEAN_t *)member(td, st, 0) = 1;
	*(BOOLEAN_t *)member(td, st, 2) = 1;
	v = member(td, st, 1);
	if(isbit) {
		BIT_STRING_t *bs = (BIT_STRING_t *)v;
		bs->buf = (uint8_t *)CALLOC(1, nval + 1);
		assert(bs->buf);
		memcpy(bs->buf, val, nval);
		bs->size = nval;
		bs->bits_unused = (int)(8 * nval - t->bits);
	} else {
		assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)v,
			(const char *)val, (int)nval) == 0);
	}
	er = asn_encode_to_buffer(0, syntax, td, st, out, sizeof(out));
	ASN_STRUCT_FREE(*td, st);
	if(!hex) {
		assert(er.encoded == -1);
		return;
	}
	nwant = unhex(want, sizeof(want), hex);
	if(er.encoded != (ssize_t)nwant || memcmp(out, want, nwant)) {
		ssize_t i;
		fprintf(stderr, "%s, %u bits: wanted %s, got ", td->name, t->bits, hex);
		for(i = 0; i < er.encoded; i++) fprintf(stderr, "%02x", out[i]);
		fprintf(stderr, " (%d)\n", (int)er.encoded);
		assert(!"encode");
	}

	st = 0;
	rv = asn_decode(0, syntax, td, &st, want, nwant);
	if(rv.code != RC_OK || rv.consumed != nwant) {
		fprintf(stderr, "%s: %s not decoded (%d)\n", td->name, hex, (int)rv.code);
		assert(!"decode");
	}
	assert(*(BOOLEAN_t *)member(td, st, 0));
	assert(*(BOOLEAN_t *)member(td, st, 2));
	v = member(td, st, 1);
	if(isbit) {
		const BIT_STRING_t *bs = (const BIT_STRING_t *)v;
		buf = bs->buf;
		size = bs->size;
		bits = (unsigned)(8 * size) - bs->bits_unused;
	} else {
		const OCTET_STRING_t *os = (const OCTET_STRING_t *)v;
		buf = os->buf;
		size = os->size;
		bits = (unsigned)(8 * size);
	}
	nval = unhex(val, sizeof(val), t->dhex);
	if(bits != t->dbits || size != nval || (size && memcmp(buf, val, size))) {
		fprintf(stderr, "%s: %s decoded as %u bits\n", td->name, hex, bits);
		assert(!"value");
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	unsigned i;
	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		check(&cases[i], ATS_UNALIGNED_BASIC_PER, cases[i].uper);
		check(&cases[i], ATS_ALIGNED_BASIC_PER, cases[i].aper);
		fprintf(stderr, "%s, %u bits: OK\n", cases[i].td->name, cases[i].bits);
	}
	return 0;
}
