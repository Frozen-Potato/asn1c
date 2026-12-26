/*
 * KNOWN-ISSUES row 746 (X.680 22.6, 22.7): a DEFAULT taken by a name keeps
 * the trailing 0 bits of a BIT STRING without a NamedBitList; with one they
 * are no part of the value.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>

static const enum asn_transfer_syntax rules[] = {
	ATS_DER, ATS_BER, ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_OER,
	ATS_CANONICAL_OER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER
};

static size_t
encode(enum asn_transfer_syntax ats, const T_t *t, unsigned char *buf,
	   size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, &asn_DEF_T, t, buf, size);
	assert(er.encoded >= 0 && (size_t)er.encoded < size);
	return er.encoded;
}

static T_t *
decode(enum asn_transfer_syntax ats, const void *buf, size_t size) {
	T_t *t = 0;
	asn_dec_rval_t rv = asn_decode(0, ats, &asn_DEF_T, (void **)&t, buf, size);
	if(rv.code != RC_OK) printf("decoding %d failed: %d\n", (int)ats, rv.code);
	assert(rv.code == RC_OK);
	return t;
}

static int
bits(const BIT_STRING_t *st) {
	return (int)st->size * 8 - st->bits_unused;
}

/* every rule reads back what it writes */
static void
round_trip(const T_t *t, const unsigned char *der, size_t der_len) {
	unsigned char buf[1024], again[1024];
	size_t i, n;
	for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
		T_t *back;
		n = encode(rules[i], t, buf, sizeof(buf));
		back = decode(rules[i], buf, n);
		n = encode(ATS_DER, back, again, sizeof(again));
		assert(n == der_len && !memcmp(again, der, n));
		ASN_STRUCT_FREE(asn_DEF_T, back);
	}
}

int
main(void) {
	static const unsigned char absent[] = { 0x30, 0x02, 0x85, 0x00 };
	/* a = ''B, which is not '00'B (X.690 8.6) */
	static const unsigned char a_empty[] = {
		0x30, 0x05, 0x80, 0x01, 0x00, 0x85, 0x00 };
	/* b = '1'B, which is not '100'B */
	static const unsigned char b_short[] = {
		0x30, 0x06, 0x81, 0x02, 0x07, 0x80, 0x85, 0x00 };
	/* a = '00'B, b = '100'B, d = { first }: all equal, sent */
	static const unsigned char sent[] = { 0x30, 0x0e,
		0x80, 0x02, 0x06, 0x00, 0x81, 0x02, 0x05, 0x80,
		0x83, 0x02, 0x04, 0x80, 0x85, 0x00 };
	unsigned char buf[1024];
	T_t *t;
	size_t n;

	t = decode(ATS_BER, absent, sizeof(absent));
	assert(t->a && bits(t->a) == 2);
	assert(t->b && bits(t->b) == 3 && (t->b->buf[0] & 0xe0) == 0x80);
	assert(t->c && bits(t->c) == 0);
	assert(t->d && bits(t->d) == 1);
	assert(t->e && bits(&t->e->p) == 3 && bits(&t->e->q) == 1
		&& bits(&t->e->r) == 1);
	n = encode(ATS_DER, t, buf, sizeof(buf));
	assert(n == sizeof(absent) && !memcmp(buf, absent, n));
	round_trip(t, absent, sizeof(absent));
	ASN_STRUCT_FREE(asn_DEF_T, t);

	t = decode(ATS_BER, sent, sizeof(sent));
	n = encode(ATS_DER, t, buf, sizeof(buf));
	assert(n == sizeof(absent) && !memcmp(buf, absent, n));
	ASN_STRUCT_FREE(asn_DEF_T, t);

	t = decode(ATS_BER, a_empty, sizeof(a_empty));
	n = encode(ATS_DER, t, buf, sizeof(buf));
	assert(n == sizeof(a_empty) && !memcmp(buf, a_empty, n));
	round_trip(t, a_empty, sizeof(a_empty));
	ASN_STRUCT_FREE(asn_DEF_T, t);

	t = decode(ATS_BER, b_short, sizeof(b_short));
	n = encode(ATS_DER, t, buf, sizeof(buf));
	assert(n == sizeof(b_short) && !memcmp(buf, b_short, n));
	round_trip(t, b_short, sizeof(b_short));
	ASN_STRUCT_FREE(asn_DEF_T, t);

	return 0;
}
