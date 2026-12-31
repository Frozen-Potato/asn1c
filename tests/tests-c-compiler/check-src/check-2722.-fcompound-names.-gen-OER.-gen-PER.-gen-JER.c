/*
 * The tag default of what a parameterized object or object set writes is that
 * of its module (X.680 31.2.7, 13.3); the octets are worked out by hand.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>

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
	/* [4] written in Low: IMPLICIT */
	same(&asn_DEF_A, V("\x30\x06\x02\x01\x01\x84\x01\xff"));
	/* inline list written in Middle: AUTOMATIC */
	same(&asn_DEF_A, V("\x30\x08\x02\x01\x03\x30\x03\x80\x01\x07"));
	/* [5] on a dummy type: explicit */
	same(&asn_DEF_B, V("\x30\x08\x02\x01\x02\xa5\x03\x01\x01\xff"));
	/* [9] IMPLICIT */
	same(&asn_DEF_B, V("\x30\x06\x02\x01\x07\x89\x01\xff"));
	/* [6] EXPLICIT */
	same(&asn_DEF_C, V("\x30\x08\x02\x01\x06\xa6\x03\x01\x01\xff"));
	/* the actual parameter: EXPLICIT */
	same(&asn_DEF_D, V("\x30\x08\x02\x01\x08\xa8\x03\x01\x01\xff"));
	/* a named object: IMPLICIT */
	same(&asn_DEF_E, V("\x30\x06\x02\x01\x04\x87\x01\xff"));
	return 0;
}
