/*
 * Row 514: an ENUMERATED whose first addition has a negative number
 * (X.680 20.4, 20.5, 20.6): the constants, the bytes of DER and OER, UPER and
 * APER where the root and the additions are counted apart, and the round
 * trip through every codec.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <E1.h>
#include <E2.h>
#include <E3.h>
#include <E4.h>
#include <E5.h>
#include <S.h>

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
	IT(E1, a, 0, 1, 0x00, "00"),
	IT(E1, b, -3, 8, 0x80, "81fd"),
	IT(E2, a, -5, 1, 0x00, "81fb"),
	IT(E2, b, -7, 8, 0x80, "81f9"),
	IT(E2, c, 0, 8, 0x81, "00"),
	IT(E2, d, 1, 8, 0x82, "01"),
	IT(E3, a, -5, 3, 0x00, "81fb"),
	IT(E3, b, -1, 3, 0x20, "81ff"),
	IT(E3, c, 0, 3, 0x40, "00"),
	IT(E3, d, -9, 8, 0x80, "81f7"),
	IT(E3, e, -8, 8, 0x81, "81f8"),
	IT(E3, f, 1, 8, 0x82, "01"),
	IT(E3, g, 7, 8, 0x83, "07"),
	IT(E4, a, 0, 1, 0x00, "00"),
	IT(E4, b, -3, 8, 0x80, "81fd"),
	IT(E4, c, -2, 8, 0x81, "81fe"),
	IT(E4, d, 5, 8, 0x82, "05"),
	IT(E5, b, 0, 2, 0x00, "00"),
	IT(E5, a, 2, 2, 0x40, "02"),
	IT(E5, c, -1, 8, 0x80, "81ff"),
	IT(E5, d, 1, 8, 0x81, "01"),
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

	/* The C constants carry the numbers of the clause */
	assert(E1_b == -3 && E2_b == -7 && E2_c == 0 && E2_d == 1);
	assert(E3_d == -9 && E3_f == 1 && E3_g == 7 && E4_d == 5);
	assert(E5_c == -1 && E5_d == 1);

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
