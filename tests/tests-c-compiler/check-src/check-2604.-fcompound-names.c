/*
 * List elements written in objects, with descriptors of their own: the types
 * compile and each value goes through BER and DER.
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

	assert(n + 9 <= sizeof(in));
	in[0] = 0x30;
	in[1] = n + 7;
	in[2] = 0xa0;
	in[3] = 3;
	in[4] = 2;
	in[5] = 1;
	in[6] = id;
	in[7] = 0xa1;
	in[8] = n;
	memcpy(in + 9, v, n);

	rv = ber_decode(0, &asn_DEF_A, (void **)&a, in, n + 9);
	printf("id %d: %d, expected %s\n", id, rv.code, ok ? "OK" : "failure");
	assert((rv.code == RC_OK) == ok);
	if(ok) {
		er = der_encode_to_buffer(&asn_DEF_A, a, out, sizeof(out));
		assert(er.encoded == (ssize_t)(n + 9));
		assert(memcmp(in, out, n + 9) == 0);
	}
	ASN_STRUCT_FREE(asn_DEF_A, a);
}

#define	CHECK(id, ok, ...)	do {				\
		static const unsigned char v[] = { __VA_ARGS__ };	\
		check(id, v, sizeof(v), ok);			\
	} while(0)

int
main(void) {
	CHECK(1, 1, 0x30, 3, 0x02, 1, 5);
	CHECK(2, 1, 0x30, 7, 0xa4, 5, 0xa5, 3, 0x02, 1, 5);
	CHECK(3, 1, 0x31, 7, 0xa4, 5, 0xa5, 3, 0x16, 1, 'a');
	CHECK(4, 1, 0x30, 7, 0xa6, 5, 0xa7, 3, 0x01, 1, 0xff);
	CHECK(5, 1, 0x30, 7, 0xa4, 5, 0xa5, 3, 0x02, 1, 3);
	/* the tags of another row */
	CHECK(4, 0, 0x30, 7, 0xa4, 5, 0xa5, 3, 0x01, 1, 0xff);
	return 0;
}
