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
	T_t t;
	char err[128];
	size_t len = sizeof(err);

	memset(&t, 0, sizeof(t));
	t.a.a = t.b.a = t.c.a = t.d.s.a = t.e.s.a = 5;
	/* a, c: 0..255; b: 0..1000; d: 0..300; e: 0..7 */
	encodes(&asn_DEF_T, &t, UPER, O(0x05, 0x01, 0x41, 0x40, 0xB4));
	encodes(&asn_DEF_T, &t, OER, O(5, 0, 5, 5, 0, 5, 5));
	again(&asn_DEF_T, UPER, O(0x05, 0x01, 0x41, 0x40, 0xB4));
	again(&asn_DEF_T, OER, O(5, 0, 5, 5, 0, 5, 5));
	assert(asn_check_constraints(&asn_DEF_T, &t, err, &len) == 0);
	t.b.a = 1000;
	t.d.s.a = 300;
	len = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_T, &t, err, &len) == 0);
	t.e.s.a = 8;
	len = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_T, &t, err, &len) != 0);

	return 0;
}
