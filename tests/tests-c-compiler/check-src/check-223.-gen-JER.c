/*
 * JER decoders undo the JSON escapes of every JSON string they read
 * (X.697 25.3 NOTE: the use of escapes is allowed in all JSON strings):
 * hexadecimal digits, the BIT STRING member names, the special REAL strings,
 * the SEQUENCE member names and the CHOICE alternative names. Malformed
 * escapes and lone surrogates are refused.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>

#include <asn_application.h>
#include <Oct.h>
#include <Gen.h>
#include <Bits.h>
#include <Rl.h>
#include <Rec.h>
#include <Cho.h>

/*
 * Not the C library's isnan() and isinf(): mingw-w64's are inline functions
 * in math.h whose unsigned arithmetic wraps by design, which trips
 * -fsanitize=unsigned-integer-overflow in the test.
 */
#undef isnan
#undef isinf
#define isnan(x)    ((x) != (x))
#define isinf(x)    (!isnan(x) && ((x) - (x)) != 0.0)

static const uint8_t octs[] = { 0xAB, 0x01, 0xFF };

static void
ok_oct(const asn_TYPE_descriptor_t *td, const char *json) {
	void *back = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_JER, td, &back, json, strlen(json));
	assert(rv.code == RC_OK);
	assert(((OCTET_STRING_t *)back)->size == sizeof(octs));
	assert(memcmp(((OCTET_STRING_t *)back)->buf, octs, sizeof(octs)) == 0);
	ASN_STRUCT_FREE(*td, back);
}

static void
bad(const asn_TYPE_descriptor_t *td, const char *json) {
	void *back = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_JER, td, &back, json, strlen(json));
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*td, back);
}

int
main(void) {
	void *back = 0;
	asn_dec_rval_t rv;
	size_t k;
	static const char *const bad_hex[] = {
		"\"\\u0041B01FF\"x", "\"\\u00\"", "\"\\uD83D\"", "\"\\uDC00AB\"",
		"\"\\uD83D\\u0041\"", "\"\\x41B01FF\"", "\"AB\\", "\"\\u004G\"",
		"\"\\u00e9B\"", "\"\\uD83D\\uDE00\"", "\"A\\u0042\\n\""
	};

	/* OCTET STRING and GeneralString: escaped hex digits */
	ok_oct(&asn_DEF_Oct, "\"\\u0041B01FF\"");
	ok_oct(&asn_DEF_Oct, "\"AB\\u0030\\u0031FF\"");
	ok_oct(&asn_DEF_Oct, "\"\\u0061\\u0062\\u0030\\u0031\\u0066\\u0066\"");
	ok_oct(&asn_DEF_Gen, "\"\\u0041B01\\u0046F\"");
	ok_oct(&asn_DEF_Gen, "\"AB01FF\"");
	for(k = 0; k < sizeof(bad_hex) / sizeof(bad_hex[0]); k++) {
		bad(&asn_DEF_Oct, bad_hex[k]);
		bad(&asn_DEF_Gen, bad_hex[k]);
	}

	/* BIT STRING: escaped member names and escaped hex */
	{
		static const char *const good[] = {
			"{\"value\":\"A0\",\"length\":3}",
			"{\"\\u0076alue\":\"A0\",\"length\":3}",
			"{\"value\":\"\\u0041\\u0030\",\"\\u006cength\":3}",
			"{\"v\\u0061lue\":\"\\u0041\\u0030\",\"l\\u0065ngth\":3}",
			"{\"length\":3,\"\\u0076alue\":\"A0\"}"
		};
		for(k = 0; k < sizeof(good) / sizeof(good[0]); k++) {
			BIT_STRING_t *bs;
			rv = asn_decode(0, ATS_JER, &asn_DEF_Bits, &back, good[k],
					strlen(good[k]));
			assert(rv.code == RC_OK);
			bs = (BIT_STRING_t *)back;
			assert(bs->size == 1 && bs->buf[0] == 0xA0
			       && bs->bits_unused == 5);
			ASN_STRUCT_FREE(asn_DEF_Bits, back);
			back = 0;
		}
		bad(&asn_DEF_Bits, "{\"\\u0076alue\":\"A0\",\"\\u0076alue\":\"A0\"}");
		bad(&asn_DEF_Bits, "{\"\\u0076alu\":\"A0\",\"length\":3}");
		bad(&asn_DEF_Bits, "{\"value\":\"\\u00\",\"length\":3}");
		bad(&asn_DEF_Bits, "{\"value\":\"\\uD83D\",\"length\":3}");
		bad(&asn_DEF_Bits, "{\"va\\q\":\"A0\",\"length\":3}");
		bad(&asn_DEF_Bits, "{\"value\":\"A\\u0030\",\"length\":\"3\"}");
	}

	/* REAL: special strings with escapes */
	{
		double d;
		rv = asn_decode(0, ATS_JER, &asn_DEF_Rl, &back, "\"N\\u0061N\"", strlen("\"N\\u0061N\""));
		assert(rv.code == RC_OK);
		d = *(double *)back;
		assert(isnan(d));
		ASN_STRUCT_FREE(asn_DEF_Rl, back);
		back = 0;
		rv = asn_decode(0, ATS_JER, &asn_DEF_Rl, &back, "\"\\u002DINF\"", strlen("\"\\u002DINF\""));
		assert(rv.code == RC_OK);
		d = *(double *)back;
		assert(d < 0 && isinf(d));
		ASN_STRUCT_FREE(asn_DEF_Rl, back);
		back = 0;
		rv = asn_decode(0, ATS_JER, &asn_DEF_Rl, &back, "\"I\\u004eF\"", strlen("\"I\\u004eF\""));
		assert(rv.code == RC_OK);
		d = *(double *)back;
		assert(d > 0 && isinf(d));
		ASN_STRUCT_FREE(asn_DEF_Rl, back);
		back = 0;
		bad(&asn_DEF_Rl, "\"N\\u0061\"");
		bad(&asn_DEF_Rl, "\"N\\q\"");
		bad(&asn_DEF_Rl, "\"N\\uD83D\"");
		bad(&asn_DEF_Rl, "\"N\\u00\"");
	}

	/* SEQUENCE member names */
	{
		Rec_t *rec = 0;
		const char *j = "{\"\\u0061lpha\":7,\"b\\u0065ta\":\"AB\"}";
		rv = asn_decode(0, ATS_JER, &asn_DEF_Rec, (void **)&rec, j, strlen(j));
		assert(rv.code == RC_OK);
		assert(rec->alpha == 7 && rec->beta && rec->beta->size == 1
		       && rec->beta->buf[0] == 0xAB);
		ASN_STRUCT_FREE(asn_DEF_Rec, rec);
		bad(&asn_DEF_Rec, "{\"\\u0061lph\":7}");
		bad(&asn_DEF_Rec, "{\"\\u0061lpha\":7,\"\\u0061lpha\":7}");
		bad(&asn_DEF_Rec, "{\"\\uD83Dlpha\":7}");
		bad(&asn_DEF_Rec, "{\"al\\pha\":7}");
		bad(&asn_DEF_Rec, "{\"alpha\":7,\"beta\":\"\\u0041\"}");
	}

	/* CHOICE alternative names */
	{
		Cho_t *cho = 0;
		const char *j = "{\"s\\u0065cond\":true}";
		rv = asn_decode(0, ATS_JER, &asn_DEF_Cho, (void **)&cho, j, strlen(j));
		assert(rv.code == RC_OK);
		assert(cho->present == Cho_PR_second && cho->choice.second);
		ASN_STRUCT_FREE(asn_DEF_Cho, cho);
		bad(&asn_DEF_Cho, "{\"s\\u0065con\":true}");
		bad(&asn_DEF_Cho, "{\"s\\ucond\":true}");
		bad(&asn_DEF_Cho, "{\"\\uDE00\":true}");
	}
	return 0;
}
