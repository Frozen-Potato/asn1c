/*
 * KNOWN-ISSUES row 761: an actual parameter is not an identifier of the
 * constrained type of the body (X.683 9.8, X.680 19.12).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>

/*
 * The PDU of object "id" is read from DER: "allowed" is what
 * asn_check_constraints() says, "der" the members DER keeps and "uper" the
 * whole PDU in UNALIGNED PER, whose offsets start at the lower bound.
 */
static void
check(int line, int id, const unsigned char *body, size_t body_size,
	  int allowed, const unsigned char *der, size_t der_size,
	  const unsigned char *uper, size_t uper_size) {
	unsigned char in[128], out[128];
	char errbuf[256];
	size_t errlen = sizeof(errbuf), len;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	PDU_t *st = 0;

	assert(body_size < 100 && der_size < 100);
	in[0] = 0x30, in[1] = (unsigned char)(body_size + 7);
	in[2] = 0x80, in[3] = 0x01, in[4] = (unsigned char)id;
	in[5] = 0xa1, in[6] = (unsigned char)(body_size + 2);
	in[7] = 0x30, in[8] = (unsigned char)body_size;
	memcpy(in + 9, body, body_size);
	rv = asn_decode(0, ATS_BER, &asn_DEF_PDU, (void **)&st, in, body_size + 9);
	if(rv.code != RC_OK) {
		printf("line %d: not decoded\n", line);
		fflush(stdout);
		assert(0);
	}
	if((asn_check_constraints(&asn_DEF_PDU, st, errbuf, &errlen) == 0)
	   != allowed) {
		printf("line %d: constraints say the value is %sallowed\n", line,
			   allowed ? "not " : "");
		fflush(stdout);
		assert(0);
	}
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_PDU, st, out, sizeof(out));
	len = der_size + 9;
	if(er.encoded != (ssize_t)len || out[8] != der_size
	   || memcmp(out + 9, der, der_size)) {
		printf("line %d: DER differs\n", line);
		fflush(stdout);
		assert(0);
	}
	if(uper_size) {
		er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_PDU,
								  st, out, sizeof(out));
		if(er.encoded != (ssize_t)uper_size || memcmp(out, uper, uper_size)) {
			printf("line %d: UPER differs\n", line);
			fflush(stdout);
			assert(0);
		}
	}
	ASN_STRUCT_FREE(asn_DEF_PDU, st);
}

int
main(void) {
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		static const unsigned char u[] = { 0x01, 0x01, 0x01, 0x00 };
		check(__LINE__, 1, b, 3, 1, d, 3, u, 4);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0x80, 0x01, 0x08 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 1, b, 3, 0, d, 3, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x03 };
		static const unsigned char d[] = { 0x80, 0x01, 0x03 };
		static const unsigned char u[] = { 0x01, 0x02, 0x01, 0x00 };
		check(__LINE__, 2, b, 3, 1, d, 3, u, 4);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x02 };
		static const unsigned char d[] = { 0x80, 0x01, 0x02 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 2, b, 3, 0, d, 3, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		static const unsigned char u[] = { 0x01, 0x04, 0x01, 0x00 };
		check(__LINE__, 4, b, 3, 1, d, 3, u, 4);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0x80, 0x01, 0x08 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 4, b, 3, 0, d, 3, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		static const unsigned char u[] = { 0x01, 0x06, 0x01, 0x00 };
		check(__LINE__, 6, b, 3, 1, d, 3, u, 4);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0x80, 0x01, 0x08 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 6, b, 3, 0, d, 3, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x14 };
		static const unsigned char d[] = { 0x80, 0x01, 0x14 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 6, b, 3, 1, d, 3, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x15 };
		static const unsigned char d[] = { 0x80, 0x01, 0x15 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 6, b, 3, 0, d, 3, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x07 };
		static const unsigned char d[] = { 0x80, 0x01, 0x07 };
		static const unsigned char u[] = { 0x01, 0x07, 0x01, 0x00 };
		check(__LINE__, 7, b, 3, 1, d, 3, u, 4);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x06 };
		static const unsigned char d[] = { 0x80, 0x01, 0x06 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 7, b, 3, 0, d, 3, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 3, b, 3, 1, d, 0, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x03 };
		static const unsigned char d[] = { 0x80, 0x01, 0x03 };
		static const unsigned char u[] = { 0 };
		check(__LINE__, 3, b, 3, 1, d, 3, u, 0);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		static const unsigned char u[] = { 0x01, 0x05, 0x01, 0x00 };
		check(__LINE__, 5, b, 3, 1, d, 3, u, 4);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0x80, 0x01, 0x08 };
		check(__LINE__, 5, b, 3, 0, d, 3, 0, 0);
	}
	printf("OK\n");
	return 0;
}
