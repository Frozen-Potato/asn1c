/*
 * GeneralString, GraphicString, TeletexString, T61String and VideotexString
 * in JER: encoded as if they were an OCTET STRING (X.697 38.2), a JSON string
 * of hexadecimal digits (X.697 25.3); the character form is refused.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <GS.h>
#include <GrS.h>
#include <TS.h>
#include <T61S.h>
#include <VS.h>
#include <Rec.h>

static const uint8_t octs[] = { 'h', 'i', 0x22, 0x5c, 0x00, 0xe9, 0xff };
#define HEXTXT "\"686922" "5C" "00E9FF\""

static void
check_one(const asn_TYPE_descriptor_t *td, size_t struct_size) {
	void *st = calloc(1, struct_size), *back = 0;
	OCTET_STRING_t *os = (OCTET_STRING_t *)st;
	char buf[256];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	enum asn_transfer_syntax ts[2];
	int i;

	ts[0] = ATS_JER;
	ts[1] = ATS_JER;
	assert(OCTET_STRING_fromBuf(os, (const char *)octs, sizeof(octs)) == 0);
	for(i = 0; i < 2; i++) {
		memset(buf, 0, sizeof(buf));
		er = asn_encode_to_buffer(0, ts[i], td, st, buf, sizeof(buf) - 1);
		assert(er.encoded == (ssize_t)strlen(HEXTXT));
		assert(strcmp(buf, HEXTXT) == 0);
		rv = asn_decode(0, ATS_JER, td, &back, buf, strlen(buf));
		assert(rv.code == RC_OK);
		assert(((OCTET_STRING_t *)back)->size == sizeof(octs));
		assert(memcmp(((OCTET_STRING_t *)back)->buf, octs, sizeof(octs)) == 0);
		ASN_STRUCT_FREE(*td, back);
		back = 0;
	}
	/* Lower case digits are read */
	{
		const char *alt = "\"6869225c00e9fF\"";
		rv = asn_decode(0, ATS_JER, td, &back, alt, strlen(alt));
		assert(rv.code == RC_OK);
		assert(((OCTET_STRING_t *)back)->size == sizeof(octs));
		assert(memcmp(((OCTET_STRING_t *)back)->buf, octs, sizeof(octs)) == 0);
		ASN_STRUCT_FREE(*td, back);
		back = 0;
	}
	/* The character form, odd digit count, non-digits and non-strings */
	{
		static const char *const bad[] = {
			"\"hi\"", "\"h\\u00e9\"", "\"abc\"", "\"GG\"", "7",
			"[\"6869\"]", "\"6869"
		};
		size_t k;
		for(k = 0; k < sizeof(bad) / sizeof(bad[0]); k++) {
			rv = asn_decode(0, ATS_JER, td, &back, bad[k],
					strlen(bad[k]));
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(*td, back);
			back = 0;
		}
	}
	/* The empty string */
	assert(OCTET_STRING_fromBuf(os, "", 0) == 0);
	er = asn_encode_to_buffer(0, ATS_JER, td, st, buf, sizeof(buf) - 1);
	assert(er.encoded == 2 && memcmp(buf, "\"\"", 2) == 0);
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	Rec_t *rec = (Rec_t *)calloc(1, sizeof(*rec));
	char buf[256];
	asn_enc_rval_t er;
	void *back = 0;
	asn_dec_rval_t rv;
	static const char rec_json[] = "{\"a\":\"6869\",\"b\":\"E9\"}";

	check_one(&asn_DEF_GS, sizeof(GS_t));
	check_one(&asn_DEF_GrS, sizeof(GrS_t));
	check_one(&asn_DEF_TS, sizeof(TS_t));
	check_one(&asn_DEF_T61S, sizeof(T61S_t));
	check_one(&asn_DEF_VS, sizeof(VS_t));

	assert(OCTET_STRING_fromBuf(&rec->a, "hi", 2) == 0);
	rec->b = (VideotexString_t *)calloc(1, sizeof(*rec->b));
	assert(OCTET_STRING_fromBuf(rec->b, "\351", 1) == 0);
	memset(buf, 0, sizeof(buf));
	er = asn_encode_to_buffer(0, ATS_JER, &asn_DEF_Rec, rec, buf,
				  sizeof(buf) - 1);
	assert(er.encoded > 0);
	assert(strstr(buf, "\"a\": \"6869\"") || strstr(buf, "\"a\":\"6869\""));
	assert(strstr(buf, "\"E9\""));
	rv = asn_decode(0, ATS_JER, &asn_DEF_Rec, &back, rec_json,
			strlen(rec_json));
	assert(rv.code == RC_OK);
	assert(asn_DEF_Rec.op->compare_struct(&asn_DEF_Rec, rec, back) == 0);
	ASN_STRUCT_FREE(asn_DEF_Rec, back);
	ASN_STRUCT_FREE(asn_DEF_Rec, rec);
	printf("OK\n");
	return 0;
}
