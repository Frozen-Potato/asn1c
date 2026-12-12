/*
 * With -fwide-types a realnumber beyond the range of a double (1E400,
 * 1E-400; X.680 12.9) is the base 10 value of its digits (21.8): a single
 * value, a range end and a DEFAULT. See 369-real-beyond-double-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Single.h>
#include <Upper.h>
#include <Tiny.h>
#include <Rec.h>

/* <tag>value</tag> decoded as XER; is it accepted by the constraint? */
static int
accepts(const asn_TYPE_descriptor_t *td, const char *value) {
	char text[1024], eb[256];
	size_t el = sizeof(eb);
	void *p = 0;
	asn_dec_rval_t rv;
	int r;

	snprintf(text, sizeof(text), "<%s>%s</%s>", td->xml_tag, value,
	         td->xml_tag);
	rv = asn_decode(0, ATS_BASIC_XER, td, &p, text, strlen(text));
	if(rv.code != RC_OK) { fprintf(stderr, "%s: not decoded\n", value); abort(); }
	r = asn_check_constraints(td, p, eb, &el) == 0;
	ASN_STRUCT_FREE(*td, p);
	return r;
}

int
main(void) {
	Rec_t *rec = 0;
	asn_dec_rval_t rv;
	const char *empty = "<Rec></Rec>";
	uint8_t der[64];
	asn_enc_rval_t er;

	assert(accepts(&asn_DEF_Single, "1E400"));
	assert(accepts(&asn_DEF_Single, "1.0E400"));
	assert(accepts(&asn_DEF_Single, "10E399"));
	assert(!accepts(&asn_DEF_Single, "1E401"));
	assert(!accepts(&asn_DEF_Single, "1E399"));
	assert(!accepts(&asn_DEF_Single, "-1E400"));
	assert(!accepts(&asn_DEF_Single, "1.7976931348623157E308"));

	assert(accepts(&asn_DEF_Upper, "1E400"));
	assert(accepts(&asn_DEF_Upper, "1E399"));
	assert(!accepts(&asn_DEF_Upper, "1.0000000001E400"));
	assert(!accepts(&asn_DEF_Upper, "1E401"));
	assert(accepts(&asn_DEF_Upper, "1E-400"));
	assert(!accepts(&asn_DEF_Upper, "-1E-400"));

	assert(accepts(&asn_DEF_Tiny, "1E-400"));
	assert(accepts(&asn_DEF_Tiny, "1"));
	assert(accepts(&asn_DEF_Tiny, "5E-324"));
	assert(!accepts(&asn_DEF_Tiny, "1E-401"));
	assert(!accepts(&asn_DEF_Tiny, "1.5"));

	/* DEFAULT 1E400 and DEFAULT -1E-400 */
	rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_Rec, (void **)&rec, empty,
	                strlen(empty));
	assert(rv.code == RC_OK && rec);
	assert(rec->big && asn_REAL_equals_decimal(rec->big, "1E400"));
	assert(rec->small && asn_REAL_equals_decimal(rec->small, "-1E-400"));
	/* a value equal to its DEFAULT is not encoded */
	er = der_encode_to_buffer(&asn_DEF_Rec, rec, der, sizeof(der));
	assert(er.encoded == 2 && der[0] == 0x30 && der[1] == 0);
	assert(asn_REAL_set_decimal(rec->big, "1E401", 5) == 0);
	er = der_encode_to_buffer(&asn_DEF_Rec, rec, der, sizeof(der));
	assert(er.encoded > 2);
	/* and it is read back as that value */
	ASN_STRUCT_FREE(asn_DEF_Rec, rec);
	rec = 0;
	rv = asn_decode(0, ATS_DER, &asn_DEF_Rec, (void **)&rec, der,
	                (size_t)er.encoded);
	assert(rv.code == RC_OK && rec);
	assert(asn_REAL_equals_decimal(rec->big, "1E401"));
	assert(asn_REAL_equals_decimal(rec->small, "-1E-400"));
	ASN_STRUCT_FREE(asn_DEF_Rec, rec);
	return 0;
}
