/*
 * DER, CANONICAL-OER and CANONICAL-XER of a BIT STRING with a NamedBitList
 * have no trailing 0 bits (X.690 11.2.2, X.696 31.6, X.693 9.3.2), not
 * below the lower bound of a size constraint; a BIT STRING without named
 * bits and a fixed size in OER are written as given; decoders accept the
 * untrimmed forms (see 208-bit-named-trim-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Nb.h>
#include <Nr.h>
#include <Nf.h>
#include <Pl.h>
#include <Pr.h>

/* Make a value of nbits bits from the hex-less list of octets */
static void *
mk(size_t sz, const uint8_t *oct, size_t nbits) {
	BIT_STRING_t *b = (BIT_STRING_t *)calloc(1, sizeof(*b));
	assert(b);
	b->buf = (uint8_t *)calloc(1, sz + 1);
	assert(b->buf);
	if(sz) memcpy(b->buf, oct, sz);
	b->size = sz;
	b->bits_unused = (int)(8 * sz - nbits);
	return b;
}

static int
collect(const void *data, size_t size, void *key) {
	uint8_t *buf = (uint8_t *)key;
	/* buf[0] holds the length so far */
	assert(buf[0] + size < 200);
	memcpy(buf + 1 + buf[0], data, size);
	buf[0] = (uint8_t)(buf[0] + size);
	return 0;
}

/* Callback and size-only (NULL callback) DER encodings agree and are want */
static void
check_der(const asn_TYPE_descriptor_t *td, const void *st, const uint8_t *want,
          size_t n) {
	uint8_t acc[200];
	asn_enc_rval_t er;
	acc[0] = 0;
	er = der_encode(td, st, collect, acc);
	assert(er.encoded == (ssize_t)n);
	assert(acc[0] == n && memcmp(acc + 1, want, n) == 0);
	er = der_encode(td, st, 0, 0);
	assert(er.encoded == (ssize_t)n);
	er = der_encode_to_buffer(td, st, acc, sizeof(acc));
	assert(er.encoded == (ssize_t)n && memcmp(acc, want, n) == 0);
}

static void
check_oer(const asn_TYPE_descriptor_t *td, const void *st, const uint8_t *want,
          size_t n) {
	uint8_t acc[200];
	asn_enc_rval_t er;
	acc[0] = 0;
	er = oer_encode(td, st, collect, acc);
	assert(er.encoded == (ssize_t)n);
	assert(acc[0] == n && memcmp(acc + 1, want, n) == 0);
	er = oer_encode_to_buffer(td, 0, st, acc, sizeof(acc));
	assert(er.encoded == (ssize_t)n && memcmp(acc, want, n) == 0);
}

static void
check_per(const asn_TYPE_descriptor_t *td, const void *st, const uint8_t *want,
          size_t n) {
	uint8_t acc[200];
	asn_enc_rval_t er = uper_encode_to_buffer(td, 0, st, acc, sizeof(acc));
	assert(er.encoded >= 0 && (size_t)(er.encoded + 7) / 8 == n);
	assert(memcmp(acc, want, n) == 0);
}

static void
check_xer(const asn_TYPE_descriptor_t *td, const void *st, enum xer_encoder_flags_e f,
          const char *want) {
	char acc[200];
	asn_enc_rval_t er;
	acc[0] = 0;
	/* collect() keeps the count in the first byte: reuse it as text */
	{
		uint8_t b[200];
		b[0] = 0;
		er = xer_encode(td, (void *)st, f, collect, b);
		assert(er.encoded >= 0);
		memcpy(acc, b + 1, b[0]);
		acc[b[0]] = 0;
	}
	if(strcmp(acc, want) != 0) {
		fprintf(stderr, "xer: got [%s], want [%s]\n", acc, want);
		assert(!"xer text");
	}
}

/* The structure is not changed by encoding */
static void
check_same(const BIT_STRING_t *b, const uint8_t *oct, size_t sz, int unused) {
	assert(b->size == sz && b->bits_unused == unused);
	assert(sz == 0 || memcmp(b->buf, oct, sz) == 0);
}

int
main() {
	/* 11010000000: bits 0, 1 and 3 set (a, b, c), 11 bits */
	{
		static const uint8_t oct[] = {0xd0, 0x00};
		static const uint8_t der[] = {0x03, 0x02, 0x04, 0xd0};
		static const uint8_t oer[] = {0x02, 0x04, 0xd0};
		static const uint8_t per[] = {0x04, 0xd0};
		BIT_STRING_t *b = (BIT_STRING_t *)mk(2, oct, 11);
		check_der(&asn_DEF_Nb, b, der, sizeof(der));
		check_oer(&asn_DEF_Nb, b, oer, sizeof(oer));
		check_per(&asn_DEF_Nb, b, per, sizeof(per));
		check_xer(&asn_DEF_Nb, b, XER_F_CANONICAL, "<Nb>1101</Nb>");
		check_xer(&asn_DEF_Nb, b, XER_F_BASIC,
		          "<Nb>\n    11010000000\n</Nb>\n");
		check_same(b, oct, 2, 5);
		ASN_STRUCT_FREE(asn_DEF_Nb, b);
	}

	/* the same 11 bits with garbage in the 5 unused bits of the last octet */
	{
		static const uint8_t oct[] = {0xd0, 0x1f};
		static const uint8_t der[] = {0x03, 0x02, 0x04, 0xd0};
		BIT_STRING_t *b = (BIT_STRING_t *)mk(2, oct, 11);
		check_der(&asn_DEF_Nb, b, der, sizeof(der));
		check_xer(&asn_DEF_Nb, b, XER_F_CANONICAL, "<Nb>1101</Nb>");
		check_same(b, oct, 2, 5);
		ASN_STRUCT_FREE(asn_DEF_Nb, b);
	}

	/* a value with no trailing 0 bit is unchanged; a long one too */
	{
		static const uint8_t oct[] = {0xd0, 0x20};
		static const uint8_t der[] = {0x03, 0x03, 0x05, 0xd0, 0x20};
		static const uint8_t oer[] = {0x03, 0x05, 0xd0, 0x20};
		BIT_STRING_t *b = (BIT_STRING_t *)mk(2, oct, 11);
		check_der(&asn_DEF_Nb, b, der, sizeof(der));
		check_oer(&asn_DEF_Nb, b, oer, sizeof(oer));
		check_xer(&asn_DEF_Nb, b, XER_F_CANONICAL, "<Nb>11010000001</Nb>");
		ASN_STRUCT_FREE(asn_DEF_Nb, b);
	}

	/* all 0: length 1, one octet 00 (X.690 11.2.2 NOTE 2); size 0 is the same */
	{
		static const uint8_t oct[] = {0x00, 0x00};
		static const uint8_t der[] = {0x03, 0x01, 0x00};
		static const uint8_t oer[] = {0x01, 0x00};
		static const uint8_t per[] = {0x00};
		BIT_STRING_t *b = (BIT_STRING_t *)mk(2, oct, 11);
		BIT_STRING_t *e = (BIT_STRING_t *)mk(0, oct, 0);
		check_der(&asn_DEF_Nb, b, der, sizeof(der));
		check_oer(&asn_DEF_Nb, b, oer, sizeof(oer));
		check_per(&asn_DEF_Nb, b, per, sizeof(per));
		check_xer(&asn_DEF_Nb, b, XER_F_CANONICAL, "<Nb></Nb>");
		check_same(b, oct, 2, 5);
		check_der(&asn_DEF_Nb, e, der, sizeof(der));
		check_oer(&asn_DEF_Nb, e, oer, sizeof(oer));
		ASN_STRUCT_FREE(asn_DEF_Nb, b);
		ASN_STRUCT_FREE(asn_DEF_Nb, e);
	}

	/*
	 * SIZE(4..12), 1010000: DER and canonical XER remove all the trailing
	 * 0 bits (101, X.690 11.2.2, X.693 9.3.2), OER and PER stop at the
	 * lower bound (1010, X.696 31.6, X.691 16.3)
	 */
	{
		static const uint8_t oct[] = {0xa0};
		static const uint8_t der[] = {0x03, 0x02, 0x05, 0xa0};
		static const uint8_t oer[] = {0x02, 0x04, 0xa0};
		BIT_STRING_t *b = (BIT_STRING_t *)mk(1, oct, 7);
		check_der(&asn_DEF_Nr, b, der, sizeof(der));
		check_oer(&asn_DEF_Nr, b, oer, sizeof(oer));
		check_xer(&asn_DEF_Nr, b, XER_F_CANONICAL, "<Nr>101</Nr>");
		check_same(b, oct, 1, 1);
		ASN_STRUCT_FREE(asn_DEF_Nr, b);
	}
	/* SIZE(4..12), all 0 over 9 bits: DER 03 01 00, OER 4 zero bits */
	{
		static const uint8_t oct[] = {0x00, 0x00};
		static const uint8_t der[] = {0x03, 0x01, 0x00};
		static const uint8_t oer[] = {0x02, 0x04, 0x00};
		BIT_STRING_t *b = (BIT_STRING_t *)mk(2, oct, 9);
		check_der(&asn_DEF_Nr, b, der, sizeof(der));
		check_oer(&asn_DEF_Nr, b, oer, sizeof(oer));
		check_xer(&asn_DEF_Nr, b, XER_F_CANONICAL, "<Nr></Nr>");
		ASN_STRUCT_FREE(asn_DEF_Nr, b);
	}

	/* SIZE(8) fixed: OER has no length and no trimming; DER trims to 1 bit */
	{
		static const uint8_t oct[] = {0x80};
		static const uint8_t der[] = {0x03, 0x02, 0x07, 0x80};
		static const uint8_t oer[] = {0x80};
		BIT_STRING_t *b = (BIT_STRING_t *)mk(1, oct, 8);
		check_der(&asn_DEF_Nf, b, der, sizeof(der));
		check_oer(&asn_DEF_Nf, b, oer, sizeof(oer));
		check_xer(&asn_DEF_Nf, b, XER_F_CANONICAL, "<Nf>1</Nf>");
		ASN_STRUCT_FREE(asn_DEF_Nf, b);
	}

	/* No named bits: the trailing 0 bits are part of the value */
	{
		static const uint8_t oct[] = {0xd0, 0x00};
		static const uint8_t der[] = {0x03, 0x03, 0x05, 0xd0, 0x00};
		static const uint8_t oer[] = {0x03, 0x05, 0xd0, 0x00};
		static const uint8_t oct2[] = {0xa0};
		static const uint8_t der2[] = {0x03, 0x02, 0x01, 0xa0};
		BIT_STRING_t *b = (BIT_STRING_t *)mk(2, oct, 11);
		BIT_STRING_t *c = (BIT_STRING_t *)mk(1, oct2, 7);
		check_der(&asn_DEF_Pl, b, der, sizeof(der));
		check_oer(&asn_DEF_Pl, b, oer, sizeof(oer));
		check_xer(&asn_DEF_Pl, b, XER_F_CANONICAL, "<Pl>11010000000</Pl>");
		check_same(b, oct, 2, 5);
		check_der(&asn_DEF_Pr, c, der2, sizeof(der2));
		check_xer(&asn_DEF_Pr, c, XER_F_CANONICAL, "<Pr>1010000</Pr>");
		ASN_STRUCT_FREE(asn_DEF_Pl, b);
		ASN_STRUCT_FREE(asn_DEF_Pr, c);
	}

	/* Decoders accept the untrimmed forms and keep the bits */
	{
		static const uint8_t der[] = {0x03, 0x03, 0x05, 0xd0, 0x00};
		static const uint8_t oer[] = {0x03, 0x05, 0xd0, 0x00};
		static const char xer[] = "<Nb>11010000000</Nb>";
		static const uint8_t want[] = {0x03, 0x02, 0x04, 0xd0};
		Nb_t *d = 0;
		asn_dec_rval_t rv;

		rv = ber_decode(0, &asn_DEF_Nb, (void **)&d, der, sizeof(der));
		assert(rv.code == RC_OK && rv.consumed == sizeof(der));
		check_same(d, (const uint8_t *)"\xd0\x00", 2, 5);
		check_der(&asn_DEF_Nb, d, want, sizeof(want));
		ASN_STRUCT_FREE(asn_DEF_Nb, d);
		d = 0;

		rv = oer_decode(0, &asn_DEF_Nb, (void **)&d, oer, sizeof(oer));
		assert(rv.code == RC_OK && rv.consumed == sizeof(oer));
		check_same(d, (const uint8_t *)"\xd0\x00", 2, 5);
		ASN_STRUCT_FREE(asn_DEF_Nb, d);
		d = 0;

		rv = xer_decode(0, &asn_DEF_Nb, (void **)&d, xer, strlen(xer));
		assert(rv.code == RC_OK);
		check_same(d, (const uint8_t *)"\xd0\x00", 2, 5);
		ASN_STRUCT_FREE(asn_DEF_Nb, d);
	}

	/*
	 * X.690 11.2.2 NOTE 1: DER 03 02 05 a0 is 101 (3 bits) on the wire; the
	 * value delivered for SIZE(4..12) must satisfy the constraint (1010).
	 */
	{
		static const uint8_t der[] = {0x03, 0x02, 0x05, 0xa0};
		static const char xer[] = "<Nr>101</Nr>";
		char err[128];
		size_t errlen;
		Nr_t *d = 0;
		asn_dec_rval_t rv;

		rv = ber_decode(0, &asn_DEF_Nr, (void **)&d, der, sizeof(der));
		assert(rv.code == RC_OK && rv.consumed == sizeof(der));
		errlen = sizeof(err);
		assert(asn_check_constraints(&asn_DEF_Nr, d, err, &errlen) == 0);
		check_same(d, (const uint8_t *)"\xa0", 1, 4);
		check_der(&asn_DEF_Nr, d, der, sizeof(der));
		ASN_STRUCT_FREE(asn_DEF_Nr, d);
		d = 0;

		rv = xer_decode(0, &asn_DEF_Nr, (void **)&d, xer, strlen(xer));
		assert(rv.code == RC_OK);
		errlen = sizeof(err);
		assert(asn_check_constraints(&asn_DEF_Nr, d, err, &errlen) == 0);
		check_same(d, (const uint8_t *)"\xa0", 1, 4);
		ASN_STRUCT_FREE(asn_DEF_Nr, d);
	}

	return 0;
}
