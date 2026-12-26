/*
 * The octets of a fixed-size BIT STRING hold the bits of the value (X.696
 * 13.2.2): without a NamedBitList a shorter value, by octets or by bits, is
 * not a value of the type and is not padded (KNOWN-ISSUES row 730). With
 * one, 0 bits are added (13.2.4).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <B12.h>
#include <B16.h>
#include <N12.h>
#include <E12.h>
#include <V20.h>
#include <Holder.h>

static void
check(const asn_TYPE_descriptor_t *td, int bits, const char *want,
      int want_len) {
	uint8_t octets[3] = {0xff, 0xff, 0xff};
	uint8_t out[16];
	BIT_STRING_t st;
	asn_enc_rval_t er;

	memset(&st, 0, sizeof(st));
	st.buf = octets;
	st.size = (bits + 7) / 8;
	st.bits_unused = 8 * st.size - bits;
	er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, td, &st, out,
	                          sizeof(out));
	if(er.encoded != want_len
	   || (want_len > 0 && memcmp(out, want, want_len))) {
		fprintf(stderr, "%s, %d bits: %zd\n", td->name, bits,
		        er.encoded);
		assert(!"encoding");
	}
	if(want_len > 0) {
		void *p = 0;
		asn_dec_rval_t rv =
			asn_decode(0, ATS_CANONICAL_OER, td, &p, out, want_len);
		assert(rv.code == RC_OK && rv.consumed == (size_t)want_len);
		ASN_STRUCT_FREE(*td, p);
	}
}

int
main(void) {
	int bits;

	for(bits = 0; bits < 12; bits++) check(&asn_DEF_B12, bits, "", -1);
	check(&asn_DEF_B12, 12, "\xff\xf0", 2);

	for(bits = 0; bits < 16; bits++) check(&asn_DEF_B16, bits, "", -1);
	check(&asn_DEF_B16, 16, "\xff\xff", 2);

	/* NamedBitList: 0 bits are added, by bits and by octets */
	check(&asn_DEF_N12, 10, "\xff\xc0", 2);
	check(&asn_DEF_N12, 3, "\xe0\x00", 2);
	check(&asn_DEF_N12, 0, "\x00\x00", 2);
	check(&asn_DEF_N12, 12, "\xff\xf0", 2);

	/* an extensible size and a range are not fixed sizes */
	check(&asn_DEF_E12, 10, "\x03\x06\xff\xc0", 4);
	check(&asn_DEF_V20, 10, "\x03\x06\xff\xc0", 4);

	{	/* a component with a fixed size of its own */
		uint8_t octet = 0xc0;
		uint8_t out[4];
		Holder_t h;
		asn_enc_rval_t er;

		memset(&h, 0, sizeof(h));
		h.f.buf = &octet;
		h.f.size = 1;
		h.f.bits_unused = 6;	/* 2 bits of 3 */
		er = asn_encode_to_buffer(0, ATS_CANONICAL_OER,
		                          &asn_DEF_Holder, &h, out, sizeof(out));
		assert(er.encoded == -1);
		h.f.bits_unused = 5;
		er = asn_encode_to_buffer(0, ATS_CANONICAL_OER,
		                          &asn_DEF_Holder, &h, out, sizeof(out));
		assert(er.encoded == 1 && out[0] == 0xc0);
	}
	return 0;
}
