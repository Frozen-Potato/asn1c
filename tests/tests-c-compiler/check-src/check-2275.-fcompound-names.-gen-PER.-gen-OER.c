#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>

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
	/* the actual is the value red, 50; the red of the body is 2 */
	again(&asn_DEF_T, UPER, O(1, 50, 1, 0x80));
	again(&asn_DEF_T, OER, O(1, 50, 1, 0xFF));
	again(&asn_DEF_T, OER, O(1, 2, 0));

	return 0;
}
