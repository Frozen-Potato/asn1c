#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>

static void
again(const uint8_t *in, size_t len) {
	void *v = 0;
	uint8_t buf[64];
	asn_enc_rval_t er;
	asn_dec_rval_t rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T,
				       &v, in, len);
	assert(rv.code == RC_OK && rv.consumed == len);
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T, v,
				  buf, sizeof(buf));
	assert(er.encoded == (ssize_t)len && !memcmp(buf, in, len));
	ASN_STRUCT_FREE(asn_DEF_T, v);
}

int
main(void) {
	/* id 1: Mine ::= INTEGER (0..7), 5; id 2: BOOLEAN TRUE */
	static const uint8_t a[] = { 1, 1, 1, 0xA0 }, b[] = { 1, 2, 1, 0x80 };
	/* no object has the id 3 */
	static const uint8_t c[] = { 1, 3, 1, 0x80 };
	void *v = 0;
	asn_dec_rval_t rv;
	again(a, sizeof(a));
	again(b, sizeof(b));
	rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T, &v, c,
			sizeof(c));
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_T, v);
	return 0;
}
