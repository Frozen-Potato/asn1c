#undef NDEBUG
#include <assert.h>
#include <Color.h>

int
main(void) {
	Color_t value = Color_green;
	void *back = NULL;
	unsigned char buf[16];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;

	assert(Color_red == 0 && value == 1 && Color_blue == 2);
	assert(Color_black == -7 && Color_gold == 5 && Color_silver == 6);
	er = der_encode_to_buffer(&asn_DEF_Color, &value, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = ber_decode(NULL, &asn_DEF_Color, &back, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK && *(Color_t *)back == 1);
	ASN_STRUCT_FREE(asn_DEF_Color, back);
	return 0;
}
