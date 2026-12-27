#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>
#include <U.h>
#include <V.h>
#include <UserRef.h>
#include <HandedOn.h>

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
	/* d is red of C, 2; the other object has the module value as its id */
	again(&asn_DEF_T, UPER, O(1, 2, 1, 0x80));
	again(&asn_DEF_T, OER, O(1, 2, 1, 0xFF));
	again(&asn_DEF_T, UPER, O(1, 1, 1, 0x00));
	again(&asn_DEF_T, OER, O(1, 1, 0));
	refused(&asn_DEF_T, UPER, O(1, 50, 1, 0x80));
	refused(&asn_DEF_T, OER, O(1, 50, 1, 0xFF));
	/* d is the enumerator red */
	again(&asn_DEF_U, UPER, O(0x80, 0xC0, 0x00));
	again(&asn_DEF_U, OER, O(1, 1, 0xFF));
	again(&asn_DEF_U, UPER, O(0x00, 0x80, 0x00));
	again(&asn_DEF_U, OER, O(0, 0));

	again(&asn_DEF_V, UPER, O(1, 2, 1, 0x80));
	again(&asn_DEF_V, OER, O(1, 2, 1, 0xFF));
	refused(&asn_DEF_V, UPER, O(1, 50, 1, 0x80));
	refused(&asn_DEF_V, OER, O(1, 50, 1, 0xFF));

	/* the DEFAULT is the value 50: a 2 which is sent stays one */
	again(&asn_DEF_UserRef, OER, O(1, 9, 3, 0x80, 0x01, 0x02));

	/* the lower bound is the value 50, not the red of the type, 3 */
	again(&asn_DEF_HandedOn, OER, O(1, 9, 1, 50));
	{
		static const unsigned char low[] = { 1, 9, 1, 3 };
		HandedOn_t *h = 0;
		char err[128];
		size_t errlen = sizeof(err);
		asn_dec_rval_t rval = oer_decode(0, &asn_DEF_HandedOn,
			(void **)&h, low, sizeof(low));
		assert(rval.code == RC_OK);
		assert(asn_check_constraints(&asn_DEF_HandedOn, h, err, &errlen));
		ASN_STRUCT_FREE(asn_DEF_HandedOn, h);
	}

	return 0;
}
