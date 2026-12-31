/*
 * A tag number which is an actual parameter with the name of a dummy
 * reference (X.683 9.7, 9.8); the octets are worked out by hand (X.690 8.1.2).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <A.h>
#include <B.h>
#include <Big.h>

#define V(s) (s), sizeof(s) - 1

static void
same(const asn_TYPE_descriptor_t *td, const char *der, size_t size) {
	uint8_t out[64];
	void *st = 0;
	asn_dec_rval_t rv = ber_decode(0, td, &st, der, size);
	asn_enc_rval_t er;

	assert(rv.code == RC_OK && rv.consumed == size);
	er = der_encode_to_buffer(td, st, out, sizeof(out));
	assert(er.encoded == (ssize_t)size && !memcmp(out, der, size));
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	/* a [9] 1, b [7] 2 */
	same(&asn_DEF_A, V("\x30\x0a\xa9\x03\x02\x01\x01"
			   "\xa7\x03\x02\x01\x02"));
	/* a [7] 1, b [3] 2 */
	same(&asn_DEF_B, V("\x30\x0a\xa7\x03\x02\x01\x01"
			   "\xa3\x03\x02\x01\x02"));
	return 0;
}
