/*
 * BMPString and UniversalString hold whole characters of 2 and 4 octets
 * (X.690 8.23.8, 8.23.7: "the 2-octet BMP form", "the 4-octet canonical
 * form"; X.696 27.4 c, d; X.691 30: the length counts characters). A value
 * whose size is not a multiple of 2 (BMPString) or 4 (UniversalString):
 * - makes asn_check_constraints() report an error;
 * - is refused by every encoder (BER, DER, BASIC-XER, CANONICAL-XER, JER,
 *   BASIC-OER, CANONICAL-OER, unaligned and aligned PER) and by the print
 *   function; the binary encoders write nothing;
 * - a BER or OER encoding whose contents have such a length is refused by
 *   the decoder (definite and indefinite, primitive and constructed forms);
 * - valid values still encode and decode back as before.
 * PER, XER and JER decoders count characters or read UTF-8 text, so they
 * can only produce whole characters.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Bmp.h>
#include <Uni.h>
#include <BmpFix.h>
#include <UniFix.h>

struct sink { size_t n; };

static int
sink_cb(const void *b, size_t n, void *key) {
	(void)b;
	((struct sink *)key)->n += n;
	return 0;
}

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_JER_MINIFIED, ATS_BASIC_OER, ATS_CANONICAL_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER
};
#define	NSYNTAXES	(sizeof(syntaxes) / sizeof(syntaxes[0]))

/* A value of the given size: characters 0x0042 (unit 2) or 0x42 (unit 4). */
static OCTET_STRING_t *
mkval(size_t size, size_t unit) {
	OCTET_STRING_t *st = (OCTET_STRING_t *)calloc(1, sizeof(*st));
	size_t i;
	assert(st);
	st->buf = (uint8_t *)calloc(1, size + 1);
	assert(st->buf);
	for(i = 0; i < size; i++) st->buf[i] = (uint8_t)(i % unit == unit - 1 ? 'B' : 0);
	st->size = size;
	return st;
}

static void
freeval(const asn_TYPE_descriptor_t *td, OCTET_STRING_t *st) {
	ASN_STRUCT_FREE(*td, st);
}

static int
check_ok(const asn_TYPE_descriptor_t *td, const void *sptr) {
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, sptr, errbuf, &errlen) == 0;
}

static int
printed(const asn_TYPE_descriptor_t *td, const void *sptr) {
	struct sink s = {0};
	return td->op->print_struct(td, sptr, 0, sink_cb, &s);
}

/* Odd sizes: everything refuses, nothing is written. */
static void
refuse_odd(const asn_TYPE_descriptor_t *td, size_t unit, size_t size) {
	OCTET_STRING_t *st = mkval(size, unit);
	size_t i;

	assert(size % unit != 0);
	assert(!check_ok(td, st));
	assert(printed(td, st) != 0);
	for(i = 0; i < NSYNTAXES; i++) {
		struct sink s = {0};
		asn_enc_rval_t er = asn_encode(0, syntaxes[i], td, st,
			sink_cb, &s);
		/* XER and JER write the start tag before the contents. */
		int text = syntaxes[i] == ATS_BASIC_XER
			|| syntaxes[i] == ATS_CANONICAL_XER
			|| syntaxes[i] == ATS_JER
			|| syntaxes[i] == ATS_JER_MINIFIED;
		if(er.encoded != -1 || (s.n != 0 && !text)) {
			fprintf(stderr, "%s size %u syntax %d: encoded %d, "
				"wrote %u\n", td->name, (unsigned)size,
				(int)syntaxes[i], (int)er.encoded,
				(unsigned)s.n);
			exit(EXIT_FAILURE);
		}
		/* The size estimate (no callback) refuses it too. */
		er = asn_encode_to_buffer(0, syntaxes[i], td, st, 0, 0);
		assert(er.encoded == -1);
	}
	freeval(td, st);
}

/* A valid value: encodes in every syntax and decodes back identical. */
static void
accept_valid(const asn_TYPE_descriptor_t *td, size_t unit, size_t size) {
	OCTET_STRING_t *st = mkval(size, unit);
	size_t i;

	assert(check_ok(td, st));
	assert(printed(td, st) == 0);
	for(i = 0; i < NSYNTAXES; i++) {
		uint8_t buf[256];
		void *back = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], td, st,
			buf, sizeof(buf));
		asn_dec_rval_t dr;
		if(er.encoded < 0) {
			fprintf(stderr, "%s size %u syntax %d refused\n",
				td->name, (unsigned)size, (int)syntaxes[i]);
			exit(EXIT_FAILURE);
		}
		dr = asn_decode(0, syntaxes[i], td, &back, buf, er.encoded);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s size %u syntax %d: no decode\n",
				td->name, (unsigned)size, (int)syntaxes[i]);
			exit(EXIT_FAILURE);
		}
		assert(((OCTET_STRING_t *)back)->size == size);
		assert(memcmp(((OCTET_STRING_t *)back)->buf, st->buf, size) == 0);
		freeval(td, back);
	}
	freeval(td, st);
}

static void
decode_refused(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
		const char *what, const uint8_t *in, size_t n) {
	void *back = 0;
	asn_dec_rval_t dr = asn_decode(0, ats, td, &back, in, n);
	if(dr.code == RC_OK) {
		fprintf(stderr, "%s accepted by %s\n", what, td->name);
		exit(EXIT_FAILURE);
	}
	freeval(td, back);
}

static void
decode_accepted(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
		const char *what, const uint8_t *in, size_t n, size_t size) {
	void *back = 0;
	asn_dec_rval_t dr = asn_decode(0, ats, td, &back, in, n);
	if(dr.code != RC_OK || ((OCTET_STRING_t *)back)->size != size) {
		fprintf(stderr, "%s refused by %s\n", what, td->name);
		exit(EXIT_FAILURE);
	}
	freeval(td, back);
}

#define	DEC(td, ats, what, ...)	do {					\
	static const uint8_t in[] = { __VA_ARGS__ };			\
	decode_refused(&asn_DEF_##td, ats, what, in, sizeof(in));	\
} while(0)
#define	ACC(td, ats, what, size, ...)	do {				\
	static const uint8_t in[] = { __VA_ARGS__ };			\
	decode_accepted(&asn_DEF_##td, ats, what, in, sizeof(in), size);\
} while(0)

int
main(void) {
	size_t n;

	/* Encoders, constraint check, print: odd sizes. */
	for(n = 1; n <= 7; n += 2) refuse_odd(&asn_DEF_Bmp, 2, n);
	for(n = 1; n <= 7; n++)
		if(n % 4) refuse_odd(&asn_DEF_Uni, 4, n);
	refuse_odd(&asn_DEF_BmpFix, 2, 1);
	refuse_odd(&asn_DEF_BmpFix, 2, 3);
	refuse_odd(&asn_DEF_UniFix, 4, 3);
	refuse_odd(&asn_DEF_UniFix, 4, 6);

	/* Valid values are unchanged. */
	accept_valid(&asn_DEF_Bmp, 2, 0);
	accept_valid(&asn_DEF_Bmp, 2, 2);
	accept_valid(&asn_DEF_Bmp, 2, 6);
	accept_valid(&asn_DEF_Uni, 4, 0);
	accept_valid(&asn_DEF_Uni, 4, 4);
	accept_valid(&asn_DEF_Uni, 4, 8);
	accept_valid(&asn_DEF_BmpFix, 2, 4);
	accept_valid(&asn_DEF_UniFix, 4, 8);

	/* BER: primitive, definite length (X.690 8.23.7, 8.23.8). */
	DEC(Bmp, ATS_BER, "BER BMP 1", 0x1e, 0x01, 0x00);
	DEC(Bmp, ATS_BER, "BER BMP 3", 0x1e, 0x03, 0x00, 0x41, 0x00);
	DEC(Uni, ATS_BER, "BER Uni 1", 0x1c, 0x01, 0x00);
	DEC(Uni, ATS_BER, "BER Uni 2", 0x1c, 0x02, 0x00, 0x41);
	DEC(Uni, ATS_BER, "BER Uni 3", 0x1c, 0x03, 0x00, 0x00, 0x41);
	DEC(Uni, ATS_BER, "BER Uni 5", 0x1c, 0x05, 0x00, 0x00, 0x00, 0x41, 0x42);
	ACC(Bmp, ATS_BER, "BER BMP 2", 2, 0x1e, 0x02, 0x00, 0x41);
	ACC(Uni, ATS_BER, "BER Uni 4", 4, 0x1c, 0x04, 0x00, 0x00, 0x00, 0x41);
	/* Constructed, indefinite: the segments make 3 and 5 octets. */
	DEC(Bmp, ATS_BER, "BER BMP cons 3", 0x3e, 0x80, 0x04, 0x01, 0x00,
		0x04, 0x02, 0x41, 0x00, 0x00, 0x00);
	DEC(Uni, ATS_BER, "BER Uni cons 5", 0x3c, 0x80, 0x04, 0x02, 0x00, 0x00,
		0x04, 0x03, 0x00, 0x41, 0x42, 0x00, 0x00);
	/* Segments need not hold whole characters: 1 + 1 = 2 octets. */
	ACC(Bmp, ATS_BER, "BER BMP cons 1+1", 2, 0x3e, 0x80, 0x04, 0x01, 0x00,
		0x04, 0x01, 0x41, 0x00, 0x00);
	ACC(Uni, ATS_BER, "BER Uni cons 1+3", 4, 0x3c, 0x80, 0x04, 0x01, 0x00,
		0x04, 0x03, 0x00, 0x00, 0x41, 0x00, 0x00);

	/* OER: the length determinant counts octets (X.696 27.3). */
	DEC(Bmp, ATS_BASIC_OER, "OER BMP 1", 0x01, 0x00);
	DEC(Bmp, ATS_BASIC_OER, "OER BMP 3", 0x03, 0x00, 0x41, 0x00);
	DEC(Uni, ATS_BASIC_OER, "OER Uni 2", 0x02, 0x00, 0x41);
	DEC(Uni, ATS_BASIC_OER, "OER Uni 5", 0x05, 0x00, 0x00, 0x00, 0x41, 0x42);
	DEC(Bmp, ATS_CANONICAL_OER, "COER BMP 1", 0x01, 0x00);
	DEC(Uni, ATS_CANONICAL_OER, "COER Uni 3", 0x03, 0x00, 0x00, 0x41);
	ACC(Bmp, ATS_BASIC_OER, "OER BMP 2", 2, 0x02, 0x00, 0x41);
	ACC(Uni, ATS_BASIC_OER, "OER Uni 4", 4, 0x04, 0x00, 0x00, 0x00, 0x41);

	printf("check-235: OK\n");
	return 0;
}
