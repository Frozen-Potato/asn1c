/*
 * DEFAULT OCTET STRING values written with fewer than whole octets (X.680
 * 23.6, 23.8): a member equal to the value filled with zero bits is left out
 * by the DER encoder (X.690 11.5) and set by the decoder of an absent one.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>

#include <Padded.h>

static ssize_t
der(const Padded_t *p, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = der_encode_to_buffer(&asn_DEF_Padded, p, buf, size);
	return er.encoded;
}

int
main(void) {
	/* hex 01 00, bin 50, ref 01 00, in { s AB C0 }, list { 80, F0 } */
	static const uint8_t all[] = {
		0x30, 0x1e, 0x80, 0x02, 0x01, 0x00, 0x81, 0x01, 0x50,
		0x82, 0x02, 0x01, 0x00, 0xa3, 0x04, 0x80, 0x02, 0xab, 0xc0,
		0xa4, 0x06, 0x04, 0x01, 0x80, 0x04, 0x01, 0xf0 };
	uint8_t buf[64];
	uint8_t all_buf[sizeof(all)];
	Padded_t *p = 0;
	asn_dec_rval_t rv;

	memcpy(all_buf, all, sizeof(all));
	all_buf[1] = sizeof(all) - 2;
	rv = ber_decode(0, &asn_DEF_Padded, (void **)&p, all_buf,
			sizeof(all_buf));
	assert(rv.code == RC_OK);
	assert(der(p, buf, sizeof(buf)) == 2);	/* 30 00 */

	p->hex->buf[1] = 1;
	assert(der(p, buf, sizeof(buf)) == 6);

	ASN_STRUCT_FREE(asn_DEF_Padded, p);
	return 0;
}
