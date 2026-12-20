/*
 * Row 506: more shapes of the numbering (X.680 20.3, 20.6): negative and
 * gapped numbers, the marker with nothing after it, values near 2^31 and
 * 2^63: the constants, the bytes of DER and OER, UPER where the items sit in
 * the order of their values, and the round trip through every codec.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <M1.h>
#include <M2.h>
#include <M3.h>
#include <M4.h>
#include <M5.h>
#include <M6.h>
#include <M7.h>
#include <M8.h>
#include <M9.h>
#include <M10.h>
#include <S.h>
#include <I1.h>

struct item {
	const asn_TYPE_descriptor_t *td;
	const char *item;
	asn_int_t value;
	int uper_bits;		/* 0: the item is not checked in PER */
	unsigned uper_byte;
	const char *oer;	/* hex */
};

#define	IT(T, I, V, B, U, O)	{ &asn_DEF_##T, #I, T##_##I, B, U, O }

static const struct item items[] = {
	IT(M1, a, -5, 2, 0x00, "81fb"),
	IT(M1, b, -1, 2, 0x40, "81ff"),
	IT(M1, c, 0, 2, 0x80, "00"),
	IT(M1, d, 1, 2, 0xC0, "01"),
	IT(M2, a, 1, 3, 0x20, "01"),
	IT(M2, b, 0, 3, 0x00, "00"),
	IT(M2, c, 2, 3, 0x40, "02"),
	IT(M2, d, 3, 3, 0x60, "03"),
	IT(M2, e, 4, 3, 0x80, "04"),
	IT(M3, a, 0, 2, 0x00, "00"),
	IT(M3, b, 1, 2, 0x40, "01"),
	IT(M4, a, 2, 2, 0x40, "02"),
	IT(M4, b, 0, 2, 0x00, "00"),
	IT(M5, a, 2147483647, 2, 0x80, "847fffffff"),
	IT(M5, b, 0, 2, 0x00, "00"),
	IT(M5, c, 1, 2, 0x40, "01"),
	IT(M8, a, 0, 2, 0x00, "00"),
	IT(M8, b, 1, 2, 0x40, "01"),
	IT(M8, c, 5, 8, 0x80, "05"),
	IT(M8, d, 6, 8, 0x81, "06"),
	IT(M8, e, 7, 8, 0x82, "07"),
	IT(M8, f, 8, 8, 0x83, "08"),
	/* M9 {a(1), b(2), ..., c(0), d(3)}: a 0 0, b 0 1, c 1 0000000, d 1 0000001 */
	IT(M9, a, 1, 2, 0x00, "01"),
	IT(M9, b, 2, 2, 0x40, "02"),
	IT(M9, c, 0, 8, 0x80, "00"),
	IT(M9, d, 3, 8, 0x81, "03"),
	IT(M10, a, 0, 3, 0x00, "00"),
	IT(M10, b, 1, 3, 0x20, "01"),
	IT(M10, c, 2, 3, 0x40, "02"),
	IT(M10, d, 3, 3, 0x60, "03"),
	IT(M10, e, 4, 8, 0x80, "04"),
	IT(M10, f, 5, 8, 0x81, "05"),
};

static void
hex(char *out, const uint8_t *b, size_t n) {
	size_t i;
	for(i = 0; i < n; i++)
		sprintf(out + 2 * i, "%02x", b[i]);
	out[2 * n] = 0;
}

int
main(void) {
	static const enum asn_transfer_syntax codecs[] = {
		ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
		ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
	};
	size_t i, c;

	/* The C constants carry the numbers of the clause (M6 and M7 are an
	 * ENUMERATED_t: the constants only) */
	assert(M1_c == 0 && M1_d == 1 && M2_c == 2 && M2_e == 4);
	assert(M4_b == 0 && M5_b == 0 && M5_c == 1 && M6_b == 0 && M6_c == 1);
	assert(M7_a == 0 && M7_c == 1 && M8_d == 6 && M8_f == 8);
	assert(M9_c == 0 && M9_d == 3);
	assert(M10_e == 4 && M10_f == 5);

	for(i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
		const struct item *it = &items[i];
		asn_int_t v = it->value;
		uint8_t buf[24];
		char h[64];
		asn_enc_rval_t er;

		/* DER: tag 0x0a, the length, the number in two's complement */
		er = asn_encode_to_buffer(0, ATS_DER, it->td, &v, buf, sizeof(buf));
		assert(er.encoded > 0);
		assert(buf[0] == 0x0a);
		assert(buf[1] >= 1 && buf[1] <= 8);
		{
			asn_int_t dv = (buf[2] & 0x80) ? -1 : 0;
			int n;
			for(n = 0; n < buf[1]; n++)
				dv = (asn_int_t)(((uint64_t)dv << 8) | buf[2 + n]);
			assert(dv == v);
		}

		er = asn_encode_to_buffer(0, ATS_BASIC_OER, it->td, &v, buf,
					  sizeof(buf));
		assert(er.encoded > 0);
		hex(h, buf, er.encoded);
		if(strcmp(h, it->oer)) {
			fprintf(stderr, "%s %s: OER %s, want %s\n",
				it->td->name, it->item, h, it->oer);
			abort();
		}

		if(it->uper_bits) {
			ssize_t bits;
			er = uper_encode_to_buffer(it->td, 0, &v, buf,
						   sizeof(buf));
			bits = er.encoded;
			if(bits != it->uper_bits
			   || buf[0] != it->uper_byte) {
				fprintf(stderr, "%s %s: UPER %d bits %02x, "
					"want %d bits %02x\n", it->td->name,
					it->item, (int)bits, buf[0],
					it->uper_bits, it->uper_byte);
				abort();
			}
		}

		if(it->uper_bits) {
			er = aper_encode_to_buffer(it->td, 0, &v, buf,
						   sizeof(buf));
			if(er.encoded != it->uper_bits
			   || buf[0] != it->uper_byte) {
				fprintf(stderr, "%s %s: APER %d bits %02x, "
					"want %d bits %02x\n", it->td->name,
					it->item, (int)er.encoded, buf[0],
					it->uper_bits, it->uper_byte);
				abort();
			}
		}

		for(c = 0; c < sizeof(codecs) / sizeof(codecs[0]); c++) {
			void *dec = 0;
			asn_dec_rval_t dr;
			uint8_t b2[64] = {0};
			if(!it->uper_bits
			   && (codecs[c] == ATS_UNALIGNED_BASIC_PER
			       || codecs[c] == ATS_ALIGNED_BASIC_PER))
				continue;
			er = asn_encode_to_buffer(0, codecs[c], it->td, &v, b2,
						  sizeof(b2));
			assert(er.encoded > 0);
			dr = asn_decode(0, codecs[c], it->td, &dec, b2,
					(size_t)er.encoded);
			assert(dr.code == RC_OK);
			assert(dec && *(asn_int_t *)dec == v);
			ASN_STRUCT_FREE(*it->td, dec);
		}
	}
	return 0;
}
