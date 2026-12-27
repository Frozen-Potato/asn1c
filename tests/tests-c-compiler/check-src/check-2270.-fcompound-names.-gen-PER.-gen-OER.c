#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>
#include <F.h>
#include <G.h>
#include <H.h>

/* v encodes to want */
static void
encodes(const asn_TYPE_descriptor_t *td, const void *v,
        enum asn_transfer_syntax syntax, const uint8_t *want, size_t len) {
	uint8_t buf[64];
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, v, buf, sizeof(buf));
	if(er.encoded != (ssize_t)len || memcmp(buf, want, len)) {
		size_t i;
		fprintf(stderr, "%s syntax %d: %zd:", td->name, (int)syntax, er.encoded);
		for(i = 0; er.encoded > 0 && i < (size_t)er.encoded; i++)
			fprintf(stderr, " %02X", buf[i]);
		fprintf(stderr, "\n");
		assert(!"encoding");
	}
}

/* in decodes, all of it, and encodes to the same octets */
static void
again(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
      const uint8_t *in, size_t len) {
	void *v = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &v, in, len);
	if(rv.code != RC_OK || rv.consumed != len) {
		fprintf(stderr, "%s syntax %d, id %d: not decoded\n", td->name,
			(int)syntax, (int)len);
		assert(!"decoding");
	}
	encodes(td, v, syntax, in, len);
	ASN_STRUCT_FREE(*td, v);
}

static void
refused(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
        const uint8_t *in, size_t len) {
	void *v = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &v, in, len);
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*td, v);
}

#define	UPER	ATS_UNALIGNED_BASIC_PER
#define	OER	ATS_BASIC_OER
#define	O(...)	(const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__})

int
main(void) {
	again(&asn_DEF_A, UPER, O(1, 3, 1, 0x80));
	again(&asn_DEF_A, OER, O(1, 3, 1, 0xFF));
	refused(&asn_DEF_A, UPER, O(1, 4, 1, 0x80));
	refused(&asn_DEF_A, OER, O(1, 4, 1, 0xFF));
	again(&asn_DEF_B, UPER, O(1, 4, 1, 0x80));
	again(&asn_DEF_B, OER, O(1, 4, 1, 0xFF));
	refused(&asn_DEF_B, UPER, O(1, 3, 1, 0x80));
	refused(&asn_DEF_B, OER, O(1, 3, 1, 0xFF));
	again(&asn_DEF_C, UPER, O(1, 3, 1, 0x80));
	again(&asn_DEF_C, OER, O(1, 3, 1, 0xFF));
	again(&asn_DEF_C, UPER, O(1, 2, 1, 0x00));
	again(&asn_DEF_C, OER, O(1, 2, 0));
	again(&asn_DEF_D, UPER, O(1, 5, 1, 0x80));
	again(&asn_DEF_D, OER, O(1, 5, 1, 0xFF));
	again(&asn_DEF_D, UPER, O(1, 9, 1, 0x00));
	again(&asn_DEF_D, OER, O(1, 9, 0));
	again(&asn_DEF_E, UPER, O(1, 1, 1, 0xA0));
	again(&asn_DEF_E, OER, O(1, 1, 1, 5));
	again(&asn_DEF_F, UPER, O(1, 0xFD, 1, 0x80));
	again(&asn_DEF_F, OER, O(1, 0xFD, 1, 0xFF));
	again(&asn_DEF_G, UPER, O(1, 3, 1, 0x80));
	again(&asn_DEF_G, OER, O(1, 3, 1, 0xFF));
	refused(&asn_DEF_G, UPER, O(1, 8, 1, 0x80));
	refused(&asn_DEF_G, OER, O(1, 8, 1, 0xFF));
	again(&asn_DEF_H, UPER, O(1, 7, 1, 0x80));
	again(&asn_DEF_H, OER, O(1, 7, 1, 0xFF));

	return 0;
}
