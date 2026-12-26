/*
 * A dummy value set passed on to another parameterized type keeps the values
 * of the actual parameter.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PI.h>
#include <T3.h>
#include <M3.h>
#include <M4.h>

/* whether the value with these DER octets satisfies the constraints */
static int
good(const asn_TYPE_descriptor_t *td, const unsigned char *der, size_t size) {
	char msg[128];
	size_t len = sizeof(msg);
	void *st = 0;
	asn_dec_rval_t rv;
	int ok;

	rv = asn_decode(0, ATS_BER, td, &st, der, size);
	assert(rv.code == RC_OK);
	ok = asn_check_constraints(td, st, msg, &len) == 0;
	ASN_STRUCT_FREE(*td, st);
	return ok;
}

int
main(void) {
	unsigned char pi[] = { 0x30, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x02 };
	unsigned char t3[] = { 0x30, 0x07, 0xa0, 0x05, 0xa0, 0x03,
		0x80, 0x01, 0x09 };
	/* c has an explicit tag, being a dummy type (X.680 31.2.7 c) */
	unsigned char m3[] = { 0x30, 0x0d, 0xa0, 0x0b, 0x80, 0x01, 0x07,
		0x81, 0x01, 0x07, 0xa2, 0x03, 0x01, 0x01, 0x00 };
	unsigned char out[32];
	PI_t *st = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	assert(good(&asn_DEF_PI, pi, sizeof(pi)));
	pi[6] = 3;
	assert(!good(&asn_DEF_PI, pi, sizeof(pi)));

	/* a is (1..2): one bit, 2 is 1 */
	pi[6] = 2;
	rv = asn_decode(0, ATS_BER, &asn_DEF_PI, (void **)&st, pi, sizeof(pi));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_PI, st,
		out, sizeof(out));
	assert(er.encoded == 1 && out[0] == 0x80);
	ASN_STRUCT_FREE(asn_DEF_PI, st);

	/* { 1 | 2 | 9 | 5 } */
	assert(good(&asn_DEF_T3, t3, sizeof(t3)));
	t3[8] = 5;
	assert(good(&asn_DEF_T3, t3, sizeof(t3)));
	t3[8] = 3;
	assert(!good(&asn_DEF_T3, t3, sizeof(t3)));

	/* a ({ 1 | 2 | 7 }), b (0..7) */
	assert(good(&asn_DEF_M3, m3, sizeof(m3)));
	m3[6] = 3;
	assert(!good(&asn_DEF_M3, m3, sizeof(m3)));
	m3[6] = 1;
	m3[9] = 8;
	assert(!good(&asn_DEF_M3, m3, sizeof(m3)));

	/* s ({ 0..w }), t ({ w | 1 }), w = 7 */
	{
		unsigned char m4[] = { 0x30, 0x0a, 0xa0, 0x03, 0x80, 0x01, 0x07,
			0xa1, 0x03, 0x80, 0x01, 0x01 };
		assert(good(&asn_DEF_M4, m4, sizeof(m4)));
		m4[6] = 8;
		assert(!good(&asn_DEF_M4, m4, sizeof(m4)));
		m4[6] = 0;
		m4[11] = 2;
		assert(!good(&asn_DEF_M4, m4, sizeof(m4)));
	}

	printf("OK\n");
	return 0;
}
