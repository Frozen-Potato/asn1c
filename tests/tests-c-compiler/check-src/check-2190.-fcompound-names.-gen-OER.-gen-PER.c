/*
 * A BIT STRING without a NamedBitList with more bits than its fixed size is
 * not a value of the type, also when the extra bits are 0: the OER encoder
 * refuses it, as the PER encoders do (X.696 13.2.2, X.680 22.6; KNOWN-ISSUES
 * row 763). With a NamedBitList 0 bits are removed (X.696 13.2.4).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <B12.h>
#include <N12.h>
#include <Holder.h>

static void
check(const asn_TYPE_descriptor_t *td, const void *octets, int bits,
      const char *want, int want_len) {
	static const enum asn_transfer_syntax rules[] = {
		ATS_CANONICAL_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER};
	uint8_t copy[4];
	uint8_t out[16];
	BIT_STRING_t st;
	size_t i;

	memcpy(copy, octets, (bits + 7) / 8);
	memset(&st, 0, sizeof(st));
	st.buf = copy;
	st.size = (bits + 7) / 8;
	st.bits_unused = 8 * st.size - bits;
	for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
		asn_enc_rval_t er = asn_encode_to_buffer(0, rules[i], td, &st,
		                                         out, sizeof(out));
		if(er.encoded != want_len
		   || (want_len > 0 && memcmp(out, want, want_len))) {
			fprintf(stderr, "%s, %d bits, syntax %d: %zd\n",
			        td->name, bits, (int)rules[i], er.encoded);
			assert(!"encoding");
		}
	}
}

int
main(void) {
	int bits;

	check(&asn_DEF_B12, "\xff\xf0", 12, "\xff\xf0", 2);
	/* longer by bits of the last octet and by octets, all 0 */
	for(bits = 13; bits <= 24; bits++)
		check(&asn_DEF_B12, "\xff\xf0\x00", bits, "", -1);
	/* longer by a 1 bit */
	check(&asn_DEF_B12, "\xff\xf8", 13, "", -1);

	/* NamedBitList: the 0 bits are removed */
	for(bits = 13; bits <= 24; bits++)
		check(&asn_DEF_N12, "\x90\x00\x00", bits, "\x90\x00", 2);

	{	/* a component with a fixed size of its own */
		uint8_t octet = 0xa0;
		uint8_t out[4];
		Holder_t h;
		asn_enc_rval_t er;

		memset(&h, 0, sizeof(h));
		h.f.buf = &octet;
		h.f.size = 1;
		h.f.bits_unused = 4;	/* 4 bits of 3 */
		er = asn_encode_to_buffer(0, ATS_CANONICAL_OER,
		                          &asn_DEF_Holder, &h, out, sizeof(out));
		assert(er.encoded == -1);
		h.f.bits_unused = 5;
		er = asn_encode_to_buffer(0, ATS_CANONICAL_OER,
		                          &asn_DEF_Holder, &h, out, sizeof(out));
		assert(er.encoded == 1 && out[0] == 0xa0);
	}
	return 0;
}
