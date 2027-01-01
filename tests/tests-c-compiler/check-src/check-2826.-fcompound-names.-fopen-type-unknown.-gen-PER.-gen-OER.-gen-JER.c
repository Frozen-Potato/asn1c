/*
 * An identifier of the set whose linked object set has no object (X.681
 * 12.5, 12.9): the value of the open type is kept as received.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>

static void
keeps(enum asn_transfer_syntax syntax, const void *in, size_t len) {
	unsigned char out[256];
	void *st = 0;
	asn_enc_rval_t e;

	assert(asn_decode(0, syntax, &asn_DEF_T, &st, in, len).code == RC_OK);
	assert(((T_t *)st)->a.present == T__a_PR_unknown);
	assert(!asn_check_constraints(&asn_DEF_T, st, 0, 0));
	e = asn_encode_to_buffer(0, syntax, &asn_DEF_T, st, out, sizeof(out));
	assert(e.encoded == (ssize_t)len);
	assert(!memcmp(out, in, len));
	ASN_STRUCT_FREE(asn_DEF_T, st);
}

int
main() {
	/* i = 1, an open type of the octets AA BB */
	static const unsigned char der[] =
		{ 0x30, 0x09, 0x80, 0x01, 0x01, 0xa1, 0x04, 0x04, 0x02, 0xaa, 0xbb };
	static const unsigned char per[] = { 1, 1, 2, 0xaa, 0xbb };
	keeps(ATS_DER, der, sizeof(der));
	keeps(ATS_UNALIGNED_BASIC_PER, per, sizeof(per));
	keeps(ATS_ALIGNED_BASIC_PER, per, sizeof(per));
	keeps(ATS_CANONICAL_OER, per, sizeof(per));
	return 0;
}
