/*
 * X.680 31.2.7: the element of a list written in an object is tagged as in a
 * named type: IMPLICIT here, EXPLICIT only before an untagged CHOICE.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <A.h>

/* A with the identifier id and the value v */
static void
check(int id, const unsigned char *v, size_t n, int ok) {
	unsigned char in[64], out[64];
	A_t *a = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	assert(n + 7 <= sizeof(in));
	in[0] = 0x30;
	in[1] = n + 5;
	in[2] = 0x80;
	in[3] = 1;
	in[4] = id;
	in[5] = 0xa1;
	in[6] = n;
	memcpy(in + 7, v, n);

	rv = ber_decode(0, &asn_DEF_A, (void **)&a, in, n + 7);
	printf("id %d: %d, expected %s\n", id, rv.code, ok ? "OK" : "failure");
	assert((rv.code == RC_OK) == ok);
	if(ok) {
		er = der_encode_to_buffer(&asn_DEF_A, a, out, sizeof(out));
		assert(er.encoded == (ssize_t)(n + 7));
		assert(memcmp(in, out, n + 7) == 0);
	}
	ASN_STRUCT_FREE(asn_DEF_A, a);
}

#define	CHECK(id, ok, ...)	do {				\
		static const unsigned char v[] = { __VA_ARGS__ };	\
		check(id, v, sizeof(v), ok);			\
	} while(0)

int
main(void) {
	CHECK(1, 1, 0x30, 3, 0x84, 1, 5);
	CHECK(2, 1, 0x31, 3, 0x84, 1, 5);
	CHECK(3, 1, 0x30, 5, 0x30, 3, 0x84, 1, 5);
	CHECK(4, 1, 0x30, 5, 0xa0, 3, 0x84, 1, 5);
	CHECK(5, 1, 0x30, 5, 0xa4, 3, 0x80, 1, 5);
	/* the EXPLICIT element, which was written before */
	CHECK(1, 0, 0x30, 5, 0xa4, 3, 0x02, 1, 5);
	CHECK(2, 0, 0x31, 5, 0xa4, 3, 0x02, 1, 5);
	return 0;
}
