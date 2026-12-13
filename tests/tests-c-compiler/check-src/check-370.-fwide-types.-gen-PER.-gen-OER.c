/*
 * With -fwide-types a base 10 REAL whose decimal exponent has more than nine
 * digits is read, written, compared and checked by its digits (X.680 12.9,
 * 21.3; X.690 8.5.8, 11.3.2). See 370-real-exponent-digits-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Big.h>
#include <Rng.h>
#include <Rec.h>

static void *
from_xer(const asn_TYPE_descriptor_t *td, const char *value, int *ok) {
	char text[256];
	void *p = 0;
	asn_dec_rval_t rv;

	snprintf(text, sizeof(text), "<%s>%s</%s>", td->xml_tag, value,
	         td->xml_tag);
	rv = asn_decode(0, ATS_BASIC_XER, td, &p, text, strlen(text));
	*ok = rv.code == RC_OK;
	if(!*ok) { ASN_STRUCT_FREE(*td, p); p = 0; }
	return p;
}

static int
accepts(const asn_TYPE_descriptor_t *td, const char *value) {
	char eb[256];
	size_t el = sizeof(eb);
	int ok, r;
	void *p = from_xer(td, value, &ok);
	assert(ok);
	r = asn_check_constraints(td, p, eb, &el) == 0;
	ASN_STRUCT_FREE(*td, p);
	return r;
}

int
main(void) {
	static const uint8_t want[] = { 0x09, 0x0e, 0x03, '1', '.', 'E',
		'1', '0', '0', '0', '0', '0', '0', '0', '0', '0' };
	uint8_t der[64];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	Big_t *a = 0, *b = 0, *c = 0;
	Rec_t *rec = 0;
	int ok;
	asn_encode_to_new_buffer_result_t nb;

	a = from_xer(&asn_DEF_Big, "1E1000000000", &ok);
	assert(ok && a);
	assert(asn_REAL_equals_decimal(a, "1E1000000000"));
	assert(asn_REAL_equals_decimal(a, "1.0E+1000000000"));
	assert(!asn_REAL_equals_decimal(a, "1E1000000001"));
	/* DER: the NR3 form of X.690 11.3.2 */
	er = der_encode_to_buffer(&asn_DEF_Big, a, der, sizeof(der));
	assert(er.encoded == (ssize_t)sizeof(want));
	assert(memcmp(der, want, sizeof(want)) == 0);
	rv = asn_decode(0, ATS_BER, &asn_DEF_Big, (void **)&b, der,
	                sizeof(want));
	assert(rv.code == RC_OK && b);
	assert(asn_DEF_Big.op->compare_struct(&asn_DEF_Big, a, b) == 0);
	/* and the next exponent is another value, in the right order */
	c = from_xer(&asn_DEF_Big, "1E1000000001", &ok);
	assert(ok && c);
	assert(asn_DEF_Big.op->compare_struct(&asn_DEF_Big, a, c) < 0);
	assert(asn_DEF_Big.op->compare_struct(&asn_DEF_Big, c, a) > 0);
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "-1E1000000000", &ok);
	assert(ok && c);
	assert(asn_DEF_Big.op->compare_struct(&asn_DEF_Big, c, a) < 0);
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	/* a negative exponent of ten digits */
	c = from_xer(&asn_DEF_Big, "25E-1234567890", &ok);
	assert(ok && c);
	assert(asn_REAL_equals_decimal(c, "2.5E-1234567889"));
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	/* 17 digits are read, and 18 (any number of digits: see check-389) */
	c = from_xer(&asn_DEF_Big, "1E99999999999999999", &ok);
	assert(ok && c);
	assert(asn_REAL_equals_decimal(c, "1E99999999999999999"));
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "1E999999999999999999", &ok);
	assert(ok && c);
	assert(asn_REAL_equals_decimal(c, "1E999999999999999999"));
	ASN_STRUCT_FREE(asn_DEF_Big, c);

	/* OER and PER */
	nb = asn_encode_to_new_buffer(0, ATS_CANONICAL_OER, &asn_DEF_Big, a);
	assert(nb.buffer && nb.result.encoded > 0);
	ASN_STRUCT_FREE(asn_DEF_Big, b);
	b = 0;
	rv = asn_decode(0, ATS_BASIC_OER, &asn_DEF_Big, (void **)&b, nb.buffer,
	                (size_t)nb.result.encoded);
	assert(rv.code == RC_OK && b);
	assert(asn_REAL_equals_decimal(b, "1E1000000000"));
	free(nb.buffer);
	ASN_STRUCT_FREE(asn_DEF_Big, b);
	b = 0;
	nb = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Big, a);
	assert(nb.buffer && nb.result.encoded > 0);
	rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Big, (void **)&b,
	                nb.buffer, (size_t)nb.result.encoded);
	assert(rv.code == RC_OK && b);
	assert(asn_REAL_equals_decimal(b, "1E1000000000"));
	free(nb.buffer);
	ASN_STRUCT_FREE(asn_DEF_Big, b);
	ASN_STRUCT_FREE(asn_DEF_Big, a);

	/* a range by the digits */
	assert(accepts(&asn_DEF_Rng, "1E1000000000"));
	assert(accepts(&asn_DEF_Rng, "1E1000000001"));
	assert(accepts(&asn_DEF_Rng, "5E1000000000"));
	assert(!accepts(&asn_DEF_Rng, "9E999999999"));
	assert(!accepts(&asn_DEF_Rng, "1.1E1000000001"));

	/* a DEFAULT */
	{
		const char *empty = "<Rec></Rec>";
		rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_Rec, (void **)&rec,
		                empty, strlen(empty));
		assert(rv.code == RC_OK && rec && rec->r);
		assert(asn_REAL_equals_decimal(rec->r, "1E1000000000"));
		er = der_encode_to_buffer(&asn_DEF_Rec, rec, der, sizeof(der));
		assert(er.encoded == 2 && der[0] == 0x30 && der[1] == 0);
		ASN_STRUCT_FREE(asn_DEF_Rec, rec);
	}
	return 0;
}
