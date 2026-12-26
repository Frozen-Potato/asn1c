/*
 * KNOWN-ISSUES row 742: the names of the body of a parameterized object set
 * mean its module (7), not the module which uses the set (9).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>
#include <T.h>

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


/* the encoding of sptr in the syntax is exactly these octets */
static void
same(int line, enum asn_transfer_syntax syntax,
	const asn_TYPE_descriptor_t *td, const void *sptr,
	const void *want, size_t size) {
	char got[128];
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, sptr,
		got, sizeof(got));

	if(er.encoded != (ssize_t)size || memcmp(got, want, size)) {
		printf("line %d: the encoding differs\n", line);
		assert(0);
	}
}

/* T: values of the set's module, used in a module with other ones */
static void
check_type(void) {
	/* m is { { b } }, n is { 9 }: pv{red} with the red of where it is */
	static const unsigned char absent[] = { 0x30, 0x02, 0x82, 0x00 };
	unsigned char out[64];
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	T_t *t = 0;

	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, absent,
		sizeof(absent));
	assert(rv.code == RC_OK);
	assert(t->m && t->m->list.count == 1 && t->m->list.array[0]->size == 1
		&& t->m->list.array[0]->buf[0] == 0x40);
	assert(t->n && t->n->list.count == 1 && *t->n->list.array[0] == 7);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_T, t, out, sizeof(out));
	assert(er.encoded == sizeof(absent)
		&& !memcmp(out, absent, sizeof(absent)));
	same(__LINE__, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T, t, "\x00", 1);
	same(__LINE__, ATS_CANONICAL_OER, &asn_DEF_T, t, "\x00", 1);
	same(__LINE__, ATS_JER_MINIFIED, &asn_DEF_T, t, "{\"z\":null}", 10);
	ASN_STRUCT_FREE(asn_DEF_T, t);
}

int
main(void) {
	{
		static const unsigned char b[] = { 0xa0, 0x08, 0x30, 0x06, 0x80, 0x01, 0x07, 0x81, 0x01, 0x07 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x01, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x01, 0x01, 0x00 };
		check(__LINE__, 1, b, 10, 1, d, 0, u, 4,
			o, 4, "{\"id\":1,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x08, 0x30, 0x06, 0x80, 0x01, 0x09, 0x81, 0x01, 0x09 };
		static const unsigned char d[] = { 0xa0, 0x08, 0x30, 0x06, 0x80, 0x01, 0x09, 0x81, 0x01, 0x09 };
		static const unsigned char u[] = { 0 };
		static const unsigned char o[] = { 0x01, 0x01, 0x07, 0x80, 0x01, 0x01, 0x01, 0x09, 0x01, 0x09 };
		check(__LINE__, 1, b, 10, 1, d, 10, u, 0,
			o, 10, "{\"id\":1,\"v\":{\"m\":[{\"a\":9,\"b\":9}]}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0xa0, 0x03, 0x02, 0x01, 0x07 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x02, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x02, 0x01, 0x00 };
		check(__LINE__, 2, b, 7, 1, d, 0, u, 4,
			o, 4, "{\"id\":2,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0xa0, 0x03, 0x02, 0x01, 0x09 };
		static const unsigned char d[] = { 0xa0, 0x05, 0xa0, 0x03, 0x02, 0x01, 0x09 };
		static const unsigned char u[] = { 0 };
		static const unsigned char o[] = { 0x01, 0x02, 0x05, 0x80, 0x01, 0x01, 0x01, 0x09 };
		check(__LINE__, 2, b, 7, 1, d, 7, u, 0,
			o, 8, "{\"id\":2,\"v\":{\"m\":{\"s\":[9]}}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x0a, 0x01, 0x00 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x03, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x03, 0x01, 0x00 };
		check(__LINE__, 3, b, 5, 1, d, 0, u, 4,
			o, 4, "{\"id\":3,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x0a, 0x01, 0x01 };
		static const unsigned char d[] = { 0xa0, 0x03, 0x0a, 0x01, 0x01 };
		static const unsigned char u[] = { 0 };
		static const unsigned char o[] = { 0x01, 0x03, 0x04, 0x80, 0x01, 0x01, 0x01 };
		check(__LINE__, 3, b, 5, 1, d, 5, u, 0,
			o, 7, "{\"id\":3,\"v\":{\"m\":[\"y\"]}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x02, 0x01, 0x07 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x04, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x04, 0x01, 0x00 };
		check(__LINE__, 4, b, 5, 1, d, 0, u, 4,
			o, 4, "{\"id\":4,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x02, 0x01, 0x09 };
		static const unsigned char d[] = { 0xa0, 0x03, 0x02, 0x01, 0x09 };
		static const unsigned char u[] = { 0 };
		static const unsigned char o[] = { 0x01, 0x04, 0x05, 0x80, 0x01, 0x01, 0x01, 0x09 };
		check(__LINE__, 4, b, 5, 1, d, 5, u, 0,
			o, 8, "{\"id\":4,\"v\":{\"m\":[9]}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x02, 0x01, 0x07 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x05, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x05, 0x01, 0x00 };
		check(__LINE__, 5, b, 5, 1, d, 0, u, 4,
			o, 4, "{\"id\":5,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x03, 0x02, 0x01, 0x09 };
		static const unsigned char d[] = { 0xa0, 0x03, 0x02, 0x01, 0x09 };
		static const unsigned char u[] = { 0 };
		static const unsigned char o[] = { 0x01, 0x05, 0x05, 0x80, 0x01, 0x01, 0x01, 0x09 };
		check(__LINE__, 5, b, 5, 1, d, 5, u, 0,
			o, 8, "{\"id\":5,\"v\":{\"m\":[9]}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0x0c, 0x03, 0x61, 0x76, 0x37 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x06, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x06, 0x01, 0x00 };
		check(__LINE__, 6, b, 7, 1, d, 0, u, 4,
			o, 4, "{\"id\":6,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0x0c, 0x03, 0x61, 0x76, 0x39 };
		static const unsigned char d[] = { 0xa0, 0x05, 0x0c, 0x03, 0x61, 0x76, 0x39 };
		static const unsigned char u[] = { 0 };
		static const unsigned char o[] = { 0x01, 0x06, 0x07, 0x80, 0x01, 0x01, 0x03, 0x61, 0x76, 0x39 };
		check(__LINE__, 6, b, 7, 1, d, 7, u, 0,
			o, 10, "{\"id\":6,\"v\":{\"m\":[\"av9\"]}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x07 };
		static const unsigned char d[] = { 0 };
		static const unsigned char u[] = { 0x01, 0x07, 0x01, 0x00 };
		static const unsigned char o[] = { 0x01, 0x07, 0x01, 0x00 };
		check(__LINE__, 7, b, 7, 1, d, 0, u, 4,
			o, 4, "{\"id\":7,\"v\":{}}");
	}
	{
		static const unsigned char b[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x09 };
		static const unsigned char d[] = { 0xa0, 0x05, 0xa0, 0x03, 0x80, 0x01, 0x09 };
		static const unsigned char u[] = { 0 };
		static const unsigned char o[] = { 0x01, 0x07, 0x04, 0x80, 0x80, 0x01, 0x09 };
		check(__LINE__, 7, b, 7, 1, d, 7, u, 0,
			o, 7, "{\"id\":7,\"v\":{\"m\":{\"c\":{\"p\":9}}}}");
	}
	check_type();
	printf("OK\n");
	return 0;
}
