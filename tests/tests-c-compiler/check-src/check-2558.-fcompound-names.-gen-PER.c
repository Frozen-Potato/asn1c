/*
 * 2558: an object set of instances of one parameterized object, imported and
 * read before the module which defines it. The bytes are those of the same
 * set written in one module: the body member named by a dummy reference is
 * tagged explicitly (X.680 31.2.7).
 */
#undef NDEBUG
#include <stdio.h>
#include <assert.h>
#include <string.h>

#include <asn_application.h>

#include <T.h>

static void
check(const uint8_t *der, size_t der_size, const uint8_t *per, size_t per_size) {
	uint8_t out[64];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	T_t *t = 0;

	rv = asn_decode(0, ATS_DER, &asn_DEF_T, (void **)&t, der, der_size);
	assert(rv.code == RC_OK && rv.consumed == der_size);
	assert(!asn_check_constraints(&asn_DEF_T, t, 0, 0));

	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_T, t, out, sizeof(out));
	assert(er.encoded == (ssize_t)der_size && !memcmp(out, der, der_size));
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T, t,
				  out, sizeof(out));
	assert(er.encoded == (ssize_t)per_size && !memcmp(out, per, per_size));
	ASN_STRUCT_FREE(asn_DEF_T, t);

	t = 0;
	rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T, (void **)&t,
			per, per_size);
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_T, t, out, sizeof(out));
	assert(er.encoded == (ssize_t)der_size && !memcmp(out, der, der_size));
	ASN_STRUCT_FREE(asn_DEF_T, t);
}

int
main(void) {
	/* id 7: a Flag, 8: a BOOLEAN, 9: a Local; b FALSE and c 5 in each */
	static const uint8_t der7[] = {0x30, 0x12, 0x80, 0x01, 0x07, 0xa1, 0x0d,
		0x30, 0x0b, 0xa0, 0x03, 0x01, 0x01, 0xff, 0x81, 0x01, 0x00,
		0x82, 0x01, 0x05};
	static const uint8_t der8[] = {0x30, 0x12, 0x80, 0x01, 0x08, 0xa1, 0x0d,
		0x30, 0x0b, 0xa0, 0x03, 0x01, 0x01, 0xff, 0x81, 0x01, 0x00,
		0x82, 0x01, 0x05};
	static const uint8_t der9[] = {0x30, 0x12, 0x80, 0x01, 0x09, 0xa1, 0x0d,
		0x30, 0x0b, 0xa0, 0x03, 0x04, 0x01, 0xab, 0x81, 0x01, 0x00,
		0x82, 0x01, 0x05};
	static const uint8_t per7[] = {0x01, 0x07, 0x01, 0xa8};
	static const uint8_t per8[] = {0x01, 0x08, 0x01, 0xa8};
	static const uint8_t per9[] = {0x01, 0x09, 0x03, 0x01, 0xab, 0x50};

	check(der7, sizeof(der7), per7, sizeof(per7));
	check(der8, sizeof(der8), per8, sizeof(per8));
	check(der9, sizeof(der9), per9, sizeof(per9));

	return 0;
}
