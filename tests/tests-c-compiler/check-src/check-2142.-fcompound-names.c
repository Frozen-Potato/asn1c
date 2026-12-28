/*
 * KNOWN-ISSUES row 752: a parameter as the upper bound of a range.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>
#include <Inline.h>
#include <Typed.h>

/*
 * An object of the set is read and written through the PDU: "allowed" is what
 * asn_check_constraints() says, "der" the members DER keeps (none of those
 * which equal their DEFAULT).
 */
static void
check(const asn_TYPE_descriptor_t *td, int line, int id,
	  const unsigned char *body, size_t body_size, int allowed,
	  const unsigned char *der, size_t der_size) {
	unsigned char in[128], out[128];
	char errbuf[256];
	size_t errlen = sizeof(errbuf), len;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	void *st = 0;

	assert(body_size < 100 && der_size < 100);
	if(id < 0) {
		/*
		 * A set written in the table constraint has no "{@id}": the type
		 * of alternative -id of the open type is taken.
		 */
		const asn_TYPE_descriptor_t *alt;
		assert((unsigned)-id <= td->elements[1].type->elements_count);
		alt = td->elements[1].type->elements[-id - 1].type;
		in[0] = 0x30, in[1] = (unsigned char)body_size;
		memcpy(in + 2, body, body_size);
		rv = asn_decode(0, ATS_BER, alt, &st, in, body_size + 2);
		assert(rv.code == RC_OK);
		if((asn_check_constraints(alt, st, errbuf, &errlen) == 0) != allowed) {
			printf("line %d: constraints say the value is %sallowed\n",
				   line, allowed ? "not " : "");
			fflush(stdout);
			assert(0);
		}
		er = asn_encode_to_buffer(0, ATS_DER, alt, st, out, sizeof(out));
		if(er.encoded != (ssize_t)(der_size + 2)
		   || memcmp(out + 2, der, der_size)) {
			printf("line %d: DER differs\n", line);
			fflush(stdout);
			assert(0);
		}
		ASN_STRUCT_FREE(*alt, st);
		return;
	}
	in[0] = 0x30, in[1] = (unsigned char)(body_size + 5);
	in[2] = 0x80, in[3] = 0x01, in[4] = (unsigned char)id;
	in[5] = 0xa1, in[6] = (unsigned char)(body_size + 2);
	in[7] = 0x30, in[8] = (unsigned char)body_size;
	memcpy(in + 9, body, body_size);
	len = body_size + 9;
	in[1] = (unsigned char)(len - 2);
	rv = asn_decode(0, ATS_BER, td, &st, in, len);
	if(rv.code != RC_OK) {
		printf("line %d: not decoded\n", line);
		fflush(stdout);
		assert(0);
	}
	if((asn_check_constraints(td, st, errbuf, &errlen) == 0) != allowed) {
		printf("line %d: constraints say the value is %sallowed: %.*s\n",
			   line, allowed ? "not " : "", allowed ? (int)errlen : 0, errbuf);
		fflush(stdout);
		assert(0);
	}
	er = asn_encode_to_buffer(0, ATS_DER, td, st, out, sizeof(out));
	len = der_size + 9;
	if(er.encoded != (ssize_t)len || out[8] != der_size
	   || memcmp(out + 9, der, der_size)) {
		printf("line %d: DER differs\n", line);
		fflush(stdout);
		assert(0);
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x00 };
		static const unsigned char d[] = { 0x80, 0x01, 0x00 };
		check(&asn_DEF_Typed, __LINE__, -1, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0xff };
		static const unsigned char d[] = { 0x80, 0x01, 0xff };
		check(&asn_DEF_Typed, __LINE__, -1, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0x80, 0x01, 0x08 };
		check(&asn_DEF_Typed, __LINE__, -1, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_Typed, __LINE__, -1, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x01 };
		static const unsigned char d[] = { 0x80, 0x01, 0x01 };
		check(&asn_DEF_Typed, __LINE__, -4, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x00 };
		static const unsigned char d[] = { 0x80, 0x01, 0x00 };
		check(&asn_DEF_Typed, __LINE__, -4, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x07 };
		static const unsigned char d[] = { 0x80, 0x01, 0x07 };
		check(&asn_DEF_Typed, __LINE__, -4, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0x80, 0x01, 0x08 };
		check(&asn_DEF_Typed, __LINE__, -4, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x02 };
		static const unsigned char d[] = { 0x80, 0x01, 0x02 };
		check(&asn_DEF_Typed, __LINE__, -8, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x01 };
		static const unsigned char d[] = { 0x80, 0x01, 0x01 };
		check(&asn_DEF_Typed, __LINE__, -8, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0x80, 0x01, 0x08 };
		check(&asn_DEF_Typed, __LINE__, -8, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_Typed, __LINE__, -8, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x00 };
		static const unsigned char d[] = { 0x80, 0x01, 0x00 };
		check(&asn_DEF_PDU, __LINE__, 1, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0xff };
		static const unsigned char d[] = { 0x80, 0x01, 0xff };
		check(&asn_DEF_PDU, __LINE__, 1, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_PDU, __LINE__, 1, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x0a };
		static const unsigned char d[] = { 0x80, 0x01, 0x0a };
		check(&asn_DEF_PDU, __LINE__, 1, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_PDU, __LINE__, 2, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x0a };
		static const unsigned char d[] = { 0x80, 0x01, 0x0a };
		check(&asn_DEF_PDU, __LINE__, 2, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x0a };
		static const unsigned char d[] = { 0x80, 0x01, 0x0a };
		check(&asn_DEF_PDU, __LINE__, 3, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_PDU, __LINE__, 3, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x64 };
		static const unsigned char d[] = { 0x80, 0x01, 0x64 };
		check(&asn_DEF_PDU, __LINE__, 3, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x65 };
		static const unsigned char d[] = { 0x80, 0x01, 0x65 };
		check(&asn_DEF_PDU, __LINE__, 3, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x01 };
		static const unsigned char d[] = { 0x80, 0x01, 0x01 };
		check(&asn_DEF_PDU, __LINE__, 4, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x00 };
		static const unsigned char d[] = { 0x80, 0x01, 0x00 };
		check(&asn_DEF_PDU, __LINE__, 4, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0x80, 0x01, 0x08 };
		check(&asn_DEF_PDU, __LINE__, 4, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_PDU, __LINE__, 4, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x03 };
		static const unsigned char d[] = { 0x80, 0x01, 0x03 };
		check(&asn_DEF_PDU, __LINE__, 5, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x02 };
		static const unsigned char d[] = { 0x80, 0x01, 0x02 };
		check(&asn_DEF_PDU, __LINE__, 5, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_PDU, __LINE__, 5, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x0a };
		static const unsigned char d[] = { 0x80, 0x01, 0x0a };
		check(&asn_DEF_PDU, __LINE__, 5, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x00 };
		static const unsigned char d[] = { 0x80, 0x01, 0x00 };
		check(&asn_DEF_PDU, __LINE__, 6, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0xff };
		static const unsigned char d[] = { 0x80, 0x01, 0xff };
		check(&asn_DEF_PDU, __LINE__, 6, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_PDU, __LINE__, 6, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x0a };
		static const unsigned char d[] = { 0x80, 0x01, 0x0a };
		check(&asn_DEF_PDU, __LINE__, 6, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x14 };
		static const unsigned char d[] = { 0x80, 0x01, 0x14 };
		check(&asn_DEF_PDU, __LINE__, 6, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x13 };
		static const unsigned char d[] = { 0x80, 0x01, 0x13 };
		check(&asn_DEF_PDU, __LINE__, 6, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x1e };
		static const unsigned char d[] = { 0x80, 0x01, 0x1e };
		check(&asn_DEF_PDU, __LINE__, 6, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x1f };
		static const unsigned char d[] = { 0x80, 0x01, 0x1f };
		check(&asn_DEF_PDU, __LINE__, 6, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x00 };
		static const unsigned char d[] = { 0x80, 0x00 };
		check(&asn_DEF_PDU, __LINE__, 7, b, 2, 0, d, 2);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x78 };
		static const unsigned char d[] = { 0x80, 0x01, 0x78 };
		check(&asn_DEF_PDU, __LINE__, 7, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x09, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78 };
		static const unsigned char d[] = { 0x80, 0x09, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78 };
		check(&asn_DEF_PDU, __LINE__, 7, b, 11, 1, d, 11);
	}
	{
		static const unsigned char b[] = { 0x80, 0x0a, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78 };
		static const unsigned char d[] = { 0x80, 0x0a, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78, 0x78 };
		check(&asn_DEF_PDU, __LINE__, 7, b, 12, 0, d, 12);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x02 };
		static const unsigned char d[] = { 0x80, 0x01, 0x02 };
		check(&asn_DEF_PDU, __LINE__, 8, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x01 };
		static const unsigned char d[] = { 0x80, 0x01, 0x01 };
		check(&asn_DEF_PDU, __LINE__, 8, b, 3, 0, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0x80, 0x01, 0x09 };
		check(&asn_DEF_PDU, __LINE__, 8, b, 3, 1, d, 3);
	}
	{
		static const unsigned char b[] = { 0x80, 0x01, 0x0a };
		static const unsigned char d[] = { 0x80, 0x01, 0x0a };
		check(&asn_DEF_PDU, __LINE__, 8, b, 3, 0, d, 3);
	}
	return 0;
}
