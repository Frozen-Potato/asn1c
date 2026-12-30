/*
 * Enumerators of an imported ENUMERATED type as actual parameters (X.683
 * 8.12, X.680 20.11): the decoder sets an absent member to the enumerator
 * of that name, whatever value of the name the module has.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>

#include <Holder.h>

int
main(void) {
	/* each member is an empty SEQUENCE: the DEFAULTs are left out */
	static const uint8_t in[] = {
		0x30, 0x0c, 0xa0, 0x00, 0xa1, 0x00, 0xa2, 0x00,
		0xa3, 0x02, 0xa0, 0x00, 0xa4, 0x00 };
	uint8_t buf[64];
	Holder_t *h = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	rv = ber_decode(0, &asn_DEF_Holder, (void **)&h, in, sizeof(in));
	assert(rv.code == RC_OK);
	assert(h->name.f == 0);
	assert(h->clash.f && *h->clash.f == 1);
	assert(h->ref.f && *h->ref.f == 2);
	assert(h->two.g.f && *h->two.g.f == 1);

	er = der_encode_to_buffer(&asn_DEF_Holder, h, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)sizeof(in));
	assert(!memcmp(buf, in, sizeof(in)));

	ASN_STRUCT_FREE(asn_DEF_Holder, h);
	return 0;
}
