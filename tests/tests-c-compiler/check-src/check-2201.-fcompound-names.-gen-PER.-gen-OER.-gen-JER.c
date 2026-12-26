/*
 * KNOWN-ISSUES row 779: an actual parameter which is a value name is the using
 * module's value, also where a component has an identifier of that name.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>
#include <T.h>
#include <U.h>

/* COER and minified JER of sptr are exactly these */
static void
oer_jer(int line, const asn_TYPE_descriptor_t *td, const void *sptr,
	const unsigned char *oer, size_t oer_size, const char *jer) {
	char got[128];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, td,
		sptr, got, sizeof(got));

	if(er.encoded != (ssize_t)oer_size || memcmp(got, oer, oer_size)) {
		printf("line %d: OER differs\n", line);
		fflush(stdout);
		assert(0);
	}
	er = asn_encode_to_buffer(0, ATS_JER_MINIFIED, td, sptr, got,
		sizeof(got));
	if(er.encoded != (ssize_t)strlen(jer) || memcmp(got, jer, strlen(jer))) {
		printf("line %d: JER differs\n", line);
		fflush(stdout);
		assert(0);
	}
}

/*
 * The PDU of object "id" is read from DER: "allowed" is what
 * asn_check_constraints() says, "der" the members DER keeps and "uper" the
 * whole PDU in UNALIGNED PER, whose offsets start at the lower bound.
 */
static void
check(int line, int id, const unsigned char *body, size_t body_size,
	  int allowed, const unsigned char *der, size_t der_size,
	  const unsigned char *uper, size_t uper_size,
	  const unsigned char *oer, size_t oer_size, const char *jer) {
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
	oer_jer(line, &asn_DEF_PDU, st, oer, oer_size, jer);
	ASN_STRUCT_FREE(asn_DEF_PDU, st);
}


/* T: the DEFAULTs of a parameterized type, 9 is the value of the using module */
static void
check_type(void) {
	static const unsigned char given[] = { 0x30, 0x0a, 0xa0, 0x05, 0xa0, 0x03,
		0x80, 0x01, 0x09, 0x81, 0x01, 0x09 };
	static const unsigned char three[] = { 0x30, 0x0a, 0xa0, 0x05, 0xa0, 0x03,
		0x80, 0x01, 0x03, 0x81, 0x01, 0x03 };
	static const unsigned char absent[] = { 0x30, 0x00 };
	static const unsigned char g3[] = { 0x30, 0x05, 0xa0, 0x03, 0x80, 0x01,
		0x03 };
	static const unsigned char g8[] = { 0x30, 0x05, 0xa0, 0x03, 0x80, 0x01,
		0x08 };
	unsigned char out[64];
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	T_t *t = 0;
	U_t *u = 0;

	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, given, sizeof(given));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_T, t, out, sizeof(out));
	assert(er.encoded == 2 && !memcmp(out, absent, 2));
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T, t, out,
		sizeof(out));
	assert(er.encoded == 1 && out[0] == 0);
	{
		static const unsigned char o[] = { 0x00 };
		oer_jer(__LINE__, &asn_DEF_T, t,
			o, 1, "{}");
	}
	ASN_STRUCT_FREE(asn_DEF_T, t);
	t = 0;
	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, three, sizeof(three));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_T, t, out, sizeof(out));
	assert(er.encoded == sizeof(three) && !memcmp(out, three, sizeof(three)));
	{
		static const unsigned char o[] = { 0xc0, 0x80, 0x01, 0x03, 0x01, 0x03 };
		oer_jer(__LINE__, &asn_DEF_T, t,
			o, 6, "{\"m\":{\"s\":{\"m\":3}},\"n\":3}");
	}
	ASN_STRUCT_FREE(asn_DEF_T, t);

	/* U: the governor has red(3), the component red(8) */
	rv = asn_decode(0, ATS_BER, &asn_DEF_U, (void **)&u, g3, sizeof(g3));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_U, u, out, sizeof(out));
	assert(er.encoded == 2 && !memcmp(out, absent, 2));
	{
		static const unsigned char o[] = { 0x00 };
		oer_jer(__LINE__, &asn_DEF_U, u,
			o, 1, "{}");
	}
	ASN_STRUCT_FREE(asn_DEF_U, u);
	u = 0;
	rv = asn_decode(0, ATS_BER, &asn_DEF_U, (void **)&u, g8, sizeof(g8));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_U, u, out, sizeof(out));
	assert(er.encoded == sizeof(g8) && !memcmp(out, g8, sizeof(g8)));
	{
		static const unsigned char o[] = { 0x80, 0x01, 0x08 };
		oer_jer(__LINE__, &asn_DEF_U, u,
			o, 3, "{\"m\":{\"m\":8}}");
	}
	ASN_STRUCT_FREE(asn_DEF_U, u);
}

int
main(void) {
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x01, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x01, 0x01, 0x00 };
		check(__LINE__, 1, b, 5, 1, d, 0, u, 4,
			o, 4, "{\"id\":1,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x80, 0x01, 0x03 };
		static const unsigned char d[] = { 0xa0, 0x03, 0x80, 0x01, 0x03 };
		static const unsigned char u[] = { 0x01, 0x01, 0x03, 0x80, 0x81, 0x80 };
		static const unsigned char o[] = { 0x01, 0x01, 0x03, 0x80, 0x01, 0x03 };
		check(__LINE__, 1, b, 5, 1, d, 5, u, 6,
			o, 6, "{\"id\":1,\"v\":{\"m\":{\"m\":3}}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x04, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x04, 0x01, 0x00 };
		check(__LINE__, 4, b, 7, 1, d, 0, u, 4,
			o, 4, "{\"id\":4,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x03 };
		static const unsigned char d[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x03 };
		static const unsigned char u[] = { 0x01, 0x04, 0x03, 0x80, 0x81, 0x80 };
		static const unsigned char o[] = { 0x01, 0x04, 0x04, 0x80, 0x80, 0x01, 0x03 };
		check(__LINE__, 4, b, 7, 1, d, 7, u, 6,
			o, 7, "{\"id\":4,\"v\":{\"m\":{\"s\":{\"m\":3}}}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x06, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x06, 0x01, 0x00 };
		check(__LINE__, 6, b, 7, 1, d, 0, u, 4,
			o, 4, "{\"id\":6,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x03 };
		static const unsigned char d[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x03 };
		static const unsigned char u[] = { 0x01, 0x06, 0x03, 0x80, 0x81, 0x80 };
		static const unsigned char o[] = { 0x01, 0x06, 0x03, 0x80, 0x01, 0x03 };
		check(__LINE__, 6, b, 7, 1, d, 7, u, 6,
			o, 6, "{\"id\":6,\"v\":{\"m\":{\"s\":{\"m\":3}}}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x80, 0x01, 0x03 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x0b, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x0b, 0x01, 0x00 };
		check(__LINE__, 11, b, 5, 1, d, 0, u, 4,
			o, 4, "{\"id\":11,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x80, 0x01, 0x08 };
		static const unsigned char d[] = { 0xa0, 0x03, 0x80, 0x01, 0x08 };
		static const unsigned char u[] = { 0x01, 0x0b, 0x03, 0x80, 0x84, 0x00 };
		static const unsigned char o[] = { 0x01, 0x0b, 0x03, 0x80, 0x01, 0x08 };
		check(__LINE__, 11, b, 5, 1, d, 5, u, 6,
			o, 6, "{\"id\":11,\"v\":{\"m\":{\"m\":8}}}");
	}
	check_type();
	printf("OK\n");
	return 0;
}
