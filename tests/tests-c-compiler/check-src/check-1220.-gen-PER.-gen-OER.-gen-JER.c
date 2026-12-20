/*
 * Row 506: the numbers of the ENUMERATED items without a number (X.680
 * 20.3, 20.6): the constants, the bytes of DER and OER, UPER and APER
 * (X.691 14.1, also for an addition with a value below a root value), and the
 * round trip of every item through every codec.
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
#include <E6.h>
#include <E7.h>
#include <E8.h>
#include <E9.h>
#include <E10.h>
#include <E11.h>
#include <E12.h>
#include <E13.h>

/*
 * UPER of the items, by hand (X.691 14.1: the root items sorted by value get
 * the index 0, 1, ...; the additions get their own index from 0, a bit says
 * which one; X.691 14.3 and 10.6: an addition is a normally small number):
 * E4 {a(0), z(25), ..., d(1)}: a 0 0, z 0 1, d 1 0000000 = 0x80
 * E5 {a(0), b(3), ..., c(1)}: the same bits
 * E13 root a(0) c(1) b(4) = 0 1 2 (0 and two bits), additions d(2) e(3) f(5)
 *     g(7) h(8) = 0 .. 4 (1 and 0000000, 0000001, ...)
 */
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
	IT(E1, a, 0, 2, 0x00, "00"),
	IT(E1, b, 1, 2, 0x40, "01"),
	IT(E1, c, 2, 8, 0x80, "02"),
	IT(E2, a, 1, 3, 0x20, "01"),
	IT(E2, b, 2, 3, 0x40, "02"),
	IT(E2, c, 0, 3, 0x00, "00"),
	IT(E2, d, 3, 8, 0x80, "03"),
	IT(E3, a, 0, 2, 0x00, "00"),
	IT(E3, b, 1, 2, 0x40, "01"),
	IT(E3, c, 3, 8, 0x80, "03"),
	IT(E3, d, 4, 8, 0x81, "04"),
	IT(E4, a, 0, 2, 0x00, "00"),
	IT(E4, z, 25, 2, 0x40, "19"),
	IT(E4, d, 1, 8, 0x80, "01"),
	IT(E5, a, 0, 2, 0x00, "00"),
	IT(E5, b, 3, 2, 0x40, "03"),
	IT(E5, c, 1, 8, 0x80, "01"),
	IT(E6, a, 0, 2, 0x00, "00"),
	IT(E6, b, 1, 2, 0x40, "01"),
	IT(E6, c, 2, 8, 0x80, "02"),
	IT(E7, a, 5, 2, 0x80, "05"),
	IT(E7, b, 0, 2, 0x00, "00"),
	IT(E7, c, 2, 2, 0x40, "02"),
	IT(E8, a, 0, 2, 0x00, "00"),
	IT(E8, b, 2, 2, 0x80, "02"),
	IT(E8, c, 1, 2, 0x40, "01"),
	IT(E8, d, 3, 2, 0xC0, "03"),
	IT(E9, a, 1, 1, 0x80, "01"),
	IT(E9, b, 0, 1, 0x00, "00"),
	IT(E10, a, -1, 1, 0x00, "81ff"),
	IT(E10, b, 0, 1, 0x80, "00"),
	IT(E11, a, 0, 2, 0x00, "00"),
	IT(E11, b, 1, 2, 0x40, "01"),
	IT(E11, c, 2, 2, 0x80, "02"),
	IT(E12, a, 3, 2, 0x80, "03"),
	IT(E12, b, 1, 2, 0x00, "01"),
	IT(E12, c, 2, 2, 0x40, "02"),
	IT(E13, a, 0, 3, 0x00, "00"),
	IT(E13, b, 4, 3, 0x40, "04"),
	IT(E13, c, 1, 3, 0x20, "01"),
	IT(E13, d, 2, 8, 0x80, "02"),
	IT(E13, e, 3, 8, 0x81, "03"),
	IT(E13, f, 5, 8, 0x82, "05"),
	IT(E13, g, 7, 8, 0x83, "07"),
	IT(E13, h, 8, 8, 0x84, "08"),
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
	assert(E1_c == 2 && E2_a == 1 && E2_b == 2 && E2_c == 0 && E2_d == 3);
	assert(E3_d == 4 && E4_d == 1 && E5_c == 1 && E6_c == 2);
	assert(E7_b == 0 && E8_c == 1 && E8_d == 3 && E9_a == 1 && E10_b == 0);
	assert(E13_c == 1 && E13_e == 3 && E13_f == 5 && E13_h == 8);

	for(i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
		const struct item *it = &items[i];
		asn_int_t v = it->value;
		uint8_t buf[16];
		char h[64];
		asn_enc_rval_t er;

		/* DER: tag 0x0a, length 1, the number */
		er = asn_encode_to_buffer(0, ATS_DER, it->td, &v, buf, sizeof(buf));
		assert(er.encoded > 0);
		assert(buf[0] == 0x0a);
		assert(buf[1] == 1);
		assert((int8_t)buf[2] == (int8_t)v);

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
			/* the same bits in APER: no alignment below 256 items */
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
