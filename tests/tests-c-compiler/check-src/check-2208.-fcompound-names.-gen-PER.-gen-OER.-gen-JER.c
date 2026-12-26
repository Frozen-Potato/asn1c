/*
 * "pv{...}" inside braces in a parameterized object set: the value of the
 * module of the set, not the one of the using module ({ n, 5 } there).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>

/* the encoding of p in the syntax is exactly these octets */
static void
same(int line, enum asn_transfer_syntax syntax, const PDU_t *p,
	const void *want, size_t size) {
	char got[128];
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, &asn_DEF_PDU, p,
		got, sizeof(got));

	if(er.encoded != (ssize_t)size || memcmp(got, want, size)) {
		printf("line %d: the encoding differs\n", line);
		assert(0);
	}
}

/* m written as the default of object id is left out */
static void
check(int id, const unsigned char *m, size_t m_size) {
	unsigned char in[64];
	unsigned char der[] = { 0x30, 0x07, 0x80, 0x01, 0x00, 0xa1, 0x02,
		0x30, 0x00 };
	unsigned char per[] = { 0x01, 0x00, 0x01, 0x00 };
	char jer[32];
	PDU_t *p = 0;
	asn_dec_rval_t rv;

	in[0] = 0x30, in[1] = (unsigned char)(m_size + 7);
	in[2] = 0x80, in[3] = 0x01, in[4] = (unsigned char)id;
	in[5] = 0xa1, in[6] = (unsigned char)(m_size + 2);
	in[7] = 0x30, in[8] = (unsigned char)m_size;
	memcpy(in + 9, m, m_size);
	rv = asn_decode(0, ATS_BER, &asn_DEF_PDU, (void **)&p, in, m_size + 9);
	assert(rv.code == RC_OK);
	der[4] = per[1] = (unsigned char)id;
	snprintf(jer, sizeof(jer), "{\"id\":%d,\"v\":{}}", id);
	same(__LINE__, ATS_DER, p, der, sizeof(der));
	same(__LINE__, ATS_UNALIGNED_BASIC_PER, p, per, sizeof(per));
	same(__LINE__, ATS_CANONICAL_OER, p, per, sizeof(per));
	same(__LINE__, ATS_JER_MINIFIED, p, jer, strlen(jer));
	ASN_STRUCT_FREE(asn_DEF_PDU, p);
}

int
main(void) {
	/* { { 7 } }, { { 1 }, { 3 } } and { a { 7 } } */
	static const unsigned char one[] = { 0xa0, 0x05, 0x30, 0x03,
		0x02, 0x01, 0x07 };
	static const unsigned char two[] = { 0xa0, 0x0a, 0x30, 0x03,
		0x02, 0x01, 0x01, 0x30, 0x03, 0x02, 0x01, 0x03 };
	static const unsigned char three[] = { 0xa0, 0x05, 0xa0, 0x03,
		0x02, 0x01, 0x07 };

	check(1, one, sizeof(one));
	check(2, two, sizeof(two));
	check(3, three, sizeof(three));
	printf("OK\n");
	return 0;
}
