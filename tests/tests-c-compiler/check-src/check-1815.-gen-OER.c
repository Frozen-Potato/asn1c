/*
 * The OER encoder of a BIT STRING of fixed size looped forever for a value of
 * fewer octets than the size needs. X.696 13.2.4: a type with a NamedBitList
 * gets 0 bits added; a shorter value of any other type is not a value of the
 * type (13.2.2), and the encoder fails.
 * The limit on the callback ends the test if the encoder does not.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <B1.h>
#include <B16.h>
#include <B200.h>
#include <BBig.h>
#include <N16.h>
#include <N200.h>
#include <S.h>

static uint8_t out[16384];
static size_t out_len;
static int calls;

static int
collect(const void *buf, size_t size, void *key) {
	(void)key;
	if(++calls > 2000 || size > sizeof(out) - out_len) return -1;
	if(size) memcpy(out + out_len, buf, size);
	out_len += size;
	return 0;
}

/* The encoding, or -1 if the encoder failed; the limit was not reached. */
static ssize_t
encode(const asn_TYPE_descriptor_t *td, const void *st) {
	asn_enc_rval_t er;
	out_len = 0;
	calls = 0;
	er = asn_encode(0, ATS_CANONICAL_OER, td, st, collect, 0);
	printf("%s: %d after %d calls\n", td->name, (int)er.encoded, calls);
	fflush(stdout);
	assert(calls <= 2000);
	if(er.encoded < 0) return -1;
	assert((size_t)er.encoded == out_len);
	return er.encoded;
}

static BIT_STRING_t
value(uint8_t *buf, size_t size, int unused) {
	BIT_STRING_t st;
	memset(&st, 0, sizeof(st));
	st.buf = buf;
	st.size = size;
	st.bits_unused = unused;
	return st;
}

/* size octets: the first octet of the value, then 0 bits */
static void
padded(const asn_TYPE_descriptor_t *td, uint8_t *buf, size_t len,
       size_t size) {
	BIT_STRING_t st = value(buf, len, 0);
	size_t i;
	assert(encode(td, &st) == (ssize_t)size);
	for(i = 0; i < size; i++) assert(out[i] == (i < len ? buf[i] : 0));
}

static void
refused(const asn_TYPE_descriptor_t *td, uint8_t *buf, size_t len,
        int unused) {
	BIT_STRING_t st = value(buf, len, unused);
	assert(asn_check_constraints(td, &st, 0, 0) != 0);
	assert(encode(td, &st) == -1);
}

int
main(void) {
	static uint8_t bits[2] = {0x80, 0x01};
	static const uint8_t ber_empty[] = {0x03, 0x01, 0x00};
	static const uint8_t s_oer[] = {0xaa, 0x55, 0x80, 0, 0};
	BIT_STRING_t full;
	void *st = 0;
	asn_dec_rval_t rv;
	S_t s;

	refused(&asn_DEF_B1, 0, 0, 0);
	refused(&asn_DEF_B16, 0, 0, 0);
	refused(&asn_DEF_B16, bits, 1, 0);
	refused(&asn_DEF_B16, bits, 1, 7);
	refused(&asn_DEF_B200, bits, 2, 0);
	refused(&asn_DEF_BBig, 0, 0, 0);
	refused(&asn_DEF_BBig, bits, 1, 7);

	/* from received data */
	rv = ber_decode(0, &asn_DEF_B16, &st, ber_empty, sizeof(ber_empty));
	assert(rv.code == RC_OK);
	assert(encode(&asn_DEF_B16, st) == -1);
	ASN_STRUCT_FREE(asn_DEF_B16, st);

	/* a value of enough octets is written as before */
	full = value(bits, 2, 0);
	assert(encode(&asn_DEF_B16, &full) == 2);
	assert(out[0] == 0x80 && out[1] == 0x01);

	/* NamedBitList: 0 bits added */
	padded(&asn_DEF_N16, 0, 0, 2);
	padded(&asn_DEF_N16, bits, 1, 2);
	padded(&asn_DEF_N16, bits, 2, 2);
	padded(&asn_DEF_N200, 0, 0, 25);
	padded(&asn_DEF_N200, bits, 1, 25);

	/* members */
	memset(&s, 0, sizeof(s));
	{
		static uint8_t m[2] = {0xaa, 0x55};
		s.m = value(m, 2, 0);
		s.n = value(bits, 1, 7);
		assert(encode(&asn_DEF_S, &s) == sizeof(s_oer));
		assert(memcmp(out, s_oer, sizeof(s_oer)) == 0);
		s.m = value(m, 1, 0);
		assert(encode(&asn_DEF_S, &s) == -1);
	}

	printf("OK\n");
	return 0;
}
