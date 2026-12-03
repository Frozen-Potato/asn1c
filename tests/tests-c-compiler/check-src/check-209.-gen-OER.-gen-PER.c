/*
 * An information object set keyed by an OBJECT IDENTIFIER field: the key
 * of each object is written as the content octets of the OID (X.690 8.19),
 * which is what a decoded key is compared with. Keys written in braces, by
 * reference to an OBJECT IDENTIFIER value, and relative to such a value are
 * found; two keys that share a prefix are told apart; an unknown key is
 * refused as an unknown INTEGER key is (see 209-ioc-oid-key-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <F.h>
#include <G.h>

#define	OID_BASE	0x2b, 0x06, 0x01, 0x04, 0x01, 0x86, 0x8d, 0x1f

/* key { 1 3 6 1 4 1 99999 1 }, BOOLEAN TRUE */
static const uint8_t der_bool[] = {
	0x30, 0x10, 0x80, 0x09, OID_BASE, 0x01, 0xa1, 0x03, 0x01, 0x01, 0xff,
};
/* key id-two (by reference), INTEGER 7 */
static const uint8_t der_int[] = {
	0x30, 0x10, 0x80, 0x09, OID_BASE, 0x02, 0xa1, 0x03, 0x02, 0x01, 0x07,
};
/* key { id-base 10 }, OCTET STRING "hi": the arc 10 follows the arc 1 */
static const uint8_t der_oct[] = {
	0x30, 0x11, 0x80, 0x09, OID_BASE, 0x0a, 0xa1, 0x04, 0x04, 0x02, 0x68,
	0x69,
};
/* key { id-base 300 } (two octets for the arc), UTF8String "ab" */
static const uint8_t der_utf[] = {
	0x30, 0x12, 0x80, 0x0a, OID_BASE, 0x82, 0x2c, 0xa1, 0x04, 0x0c, 0x02,
	0x61, 0x62,
};
/* key { id-base 3 }: no object has it */
static const uint8_t der_unknown[] = {
	0x30, 0x10, 0x80, 0x09, OID_BASE, 0x03, 0xa1, 0x03, 0x01, 0x01, 0xff,
};
/* key { id-base 1 } of a set that has only that object, with the body */
static const uint8_t der_g[] = {
	0x30, 0x10, 0x80, 0x09, OID_BASE, 0x01, 0xa1, 0x03, 0x01, 0x01, 0xff,
};
/* OER and APER (no preamble: the set has no extension bit in the SEQUENCE):
 * the length of the key, the content octets, the length of the open type,
 * its value (BOOLEAN TRUE is 0xff in OER and the bit 1 padded in PER) */
static const uint8_t oer_bool[] = {
	0x09, OID_BASE, 0x01, 0x01, 0xff,
};
static const uint8_t aper_bool[] = {
	0x09, OID_BASE, 0x01, 0x01, 0x80,
};

static F_t *
dec(enum asn_transfer_syntax ats, const uint8_t *b, size_t n, int expect_ok) {
	F_t *f = 0;
	asn_dec_rval_t rv = asn_decode(0, ats, &asn_DEF_F, (void **)&f, b, n);
	if(expect_ok) {
		if(rv.code != RC_OK || rv.consumed != n) {
			fprintf(stderr, "decode rc=%d consumed=%zu of %zu\n",
				(int)rv.code, rv.consumed, n);
			assert(0);
		}
	} else {
		assert(rv.code != RC_OK);
	}
	return f;
}

static void
roundtrip(const F_t *f, enum asn_transfer_syntax ats, const uint8_t *want,
          size_t wn) {
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(0, ats, &asn_DEF_F, f);
	assert(er.buffer);
	if(want) {
		assert(er.result.encoded == (ssize_t)wn);
		assert(memcmp(er.buffer, want, wn) == 0);
	}
	{
		F_t *g = dec(ats == ATS_DER ? ATS_BER
			: ats == ATS_CANONICAL_OER ? ATS_CANONICAL_OER
			: ATS_ALIGNED_BASIC_PER,
			er.buffer, (size_t)er.result.encoded, 1);
		assert(g->body.present == f->body.present);
		assert(OBJECT_IDENTIFIER_compare(&asn_DEF_OBJECT_IDENTIFIER,
			&f->key, &g->key) == 0);
		ASN_STRUCT_FREE(asn_DEF_F, g);
	}
	free(er.buffer);
}

int
main(void) {
	F_t *f;
	G_t *g = 0;
	asn_dec_rval_t rv;
	size_t i;

	/* Braces, by value */
	f = dec(ATS_BER, der_bool, sizeof(der_bool), 1);
	assert(f->body.present == body_PR_BOOLEAN);
	assert(f->body.choice.BOOLEAN != 0);
	roundtrip(f, ATS_DER, der_bool, sizeof(der_bool));
	roundtrip(f, ATS_CANONICAL_OER, oer_bool, sizeof(oer_bool));
	roundtrip(f, ATS_ALIGNED_CANONICAL_PER, aper_bool, sizeof(aper_bool));
	ASN_STRUCT_FREE(asn_DEF_F, f);
	f = dec(ATS_CANONICAL_OER, oer_bool, sizeof(oer_bool), 1);
	assert(f->body.present == body_PR_BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_F, f);
	f = dec(ATS_ALIGNED_BASIC_PER, aper_bool, sizeof(aper_bool), 1);
	assert(f->body.present == body_PR_BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_F, f);

	/* By reference to an OBJECT IDENTIFIER value */
	f = dec(ATS_BER, der_int, sizeof(der_int), 1);
	assert(f->body.present == body_PR_INTEGER_0_255_);
	assert(f->body.choice.INTEGER_0_255_ == 7);
	roundtrip(f, ATS_DER, der_int, sizeof(der_int));
	roundtrip(f, ATS_CANONICAL_OER, 0, 0);
	roundtrip(f, ATS_ALIGNED_CANONICAL_PER, 0, 0);
	ASN_STRUCT_FREE(asn_DEF_F, f);

	/* Relative to a value, sharing the prefix with the key of the first */
	f = dec(ATS_BER, der_oct, sizeof(der_oct), 1);
	assert(f->body.present == body_PR_OCTET_STRING_SIZE_1_4_);
	assert(f->body.choice.OCTET_STRING_SIZE_1_4_.size == 2);
	assert(memcmp(f->body.choice.OCTET_STRING_SIZE_1_4_.buf, "hi", 2) == 0);
	roundtrip(f, ATS_DER, der_oct, sizeof(der_oct));
	roundtrip(f, ATS_CANONICAL_OER, 0, 0);
	roundtrip(f, ATS_ALIGNED_CANONICAL_PER, 0, 0);
	ASN_STRUCT_FREE(asn_DEF_F, f);

	/* An arc of two octets */
	f = dec(ATS_BER, der_utf, sizeof(der_utf), 1);
	assert(f->body.present == body_PR_UTF8String_SIZE_1_8_);
	assert(f->body.choice.UTF8String_SIZE_1_8_.size == 2);
	roundtrip(f, ATS_DER, der_utf, sizeof(der_utf));
	roundtrip(f, ATS_CANONICAL_OER, 0, 0);
	roundtrip(f, ATS_ALIGNED_CANONICAL_PER, 0, 0);
	ASN_STRUCT_FREE(asn_DEF_F, f);

	/* An unknown key fails, as an unknown INTEGER key does */
	f = dec(ATS_BER, der_unknown, sizeof(der_unknown), 0);
	ASN_STRUCT_FREE(asn_DEF_F, f);

	/* Every proper prefix of a key is refused too */
	for(i = 1; i < sizeof(der_bool); i++) {
		/* the truncation never decodes as a complete value */
		asn_dec_rval_t r;
		F_t *p = 0;
		r = asn_decode(0, ATS_BER, &asn_DEF_F, (void **)&p, der_bool, i);
		assert(r.code != RC_OK);
		ASN_STRUCT_FREE(asn_DEF_F, p);
	}

	/* A closed set with the one object */
	rv = asn_decode(0, ATS_BER, &asn_DEF_G, (void **)&g, der_g,
		sizeof(der_g));
	assert(rv.code == RC_OK && rv.consumed == sizeof(der_g));
	ASN_STRUCT_FREE(asn_DEF_G, g);
	g = 0;
	rv = asn_decode(0, ATS_BER, &asn_DEF_G, (void **)&g, der_int,
		sizeof(der_int));
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_G, g);

	return 0;
}
