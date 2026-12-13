/*
 * With -fwide-types a base 10 REAL whose decimal exponent has any number of
 * digits (more than 17 was refused) is read, written, compared and checked by
 * its digits (X.680 12.9, 21.3; X.690 8.5.8, 11.3.2). See
 * 389-real-exponent-unbounded-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Big.h>
#include <Pos.h>

static void *
from_xer(const asn_TYPE_descriptor_t *td, const char *value, int *ok) {
	char text[512];
	void *p = 0;
	asn_dec_rval_t rv;

	snprintf(text, sizeof(text), "<%s>%s</%s>", td->xml_tag, value,
	         td->xml_tag);
	rv = asn_decode(0, ATS_BASIC_XER, td, &p, text, strlen(text));
	*ok = rv.code == RC_OK;
	if(!*ok) { ASN_STRUCT_FREE(*td, p); p = 0; }
	return p;
}

#define	CMP(x, y) asn_DEF_Big.op->compare_struct(&asn_DEF_Big, (x), (y))

int
main(void) {
	/* 1E1000000000000000000000000 (25 digits) in the DER NR3 form */
	static const char e25[] = "1000000000000000000000000";
	char want[128], dtxt[128], text[128];
	uint8_t der[128];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	Big_t *a = 0, *b = 0, *c = 0;
	Pos_t *p = 0;
	asn_encode_to_new_buffer_result_t nb;
	size_t wl;
	int ok;

	snprintf(text, sizeof(text), "1E%s", e25);
	a = from_xer(&asn_DEF_Big, text, &ok);
	assert(ok && a);
	assert(asn_REAL_equals_decimal(a, text));
	snprintf(dtxt, sizeof(dtxt), "1.0E+%s", e25);
	assert(asn_REAL_equals_decimal(a, dtxt));
	assert(!asn_REAL_equals_decimal(a, "1E1000000000000000000000001"));
	assert(!asn_REAL_equals_decimal(a, "1E-1000000000000000000000000"));
	assert(!asn_REAL_equals_decimal(a, "1E1000000000000000000"));

	/* DER: the NR3 form of X.690 11.3.2 */
	want[0] = 0x09;
	want[2] = 0x03;
	wl = (size_t)snprintf(want + 3, sizeof(want) - 3, "1.E%s", e25);
	want[1] = (char)(wl + 1);
	er = der_encode_to_buffer(&asn_DEF_Big, a, der, sizeof(der));
	assert(er.encoded == (ssize_t)(wl + 3));
	assert(memcmp(der, want, wl + 3) == 0);
	rv = asn_decode(0, ATS_BER, &asn_DEF_Big, (void **)&b, der, wl + 3);
	assert(rv.code == RC_OK && b);
	assert(CMP(a, b) == 0);

	/* the order: by the exponent, as numbers */
	c = from_xer(&asn_DEF_Big, "1E1000000000000000000000001", &ok);
	assert(ok && c);
	assert(CMP(a, c) < 0 && CMP(c, a) > 0);
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "9E999999999999999999999999", &ok);
	assert(ok && c);
	assert(CMP(c, a) < 0 && CMP(a, c) > 0);
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "1E99999999999999999", &ok);
	assert(ok && c);
	assert(CMP(c, a) < 0);
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "-1E1000000000000000000000000", &ok);
	assert(ok && c);
	assert(CMP(c, a) < 0 && CMP(a, c) > 0);
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "1E-1000000000000000000000000", &ok);
	assert(ok && c);
	assert(CMP(c, a) < 0);
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "1E-1000000000000000000000001", &ok);
	{
		Big_t *d = from_xer(&asn_DEF_Big, "1E-1000000000000000000000000",
		                    &ok);
		assert(ok && c && d);
		assert(CMP(c, d) < 0);
		ASN_STRUCT_FREE(asn_DEF_Big, d);
	}
	ASN_STRUCT_FREE(asn_DEF_Big, c);

	/* a mantissa of several digits moves the exponent by a carry or a borrow */
	c = from_xer(&asn_DEF_Big, "12.5E999999999999999999", &ok);
	assert(ok && c);
	assert(asn_REAL_equals_decimal(c, "1.25E1000000000000000000"));
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "0.00125E1000000000000000000", &ok);
	assert(ok && c);
	assert(asn_REAL_equals_decimal(c, "1.25E999999999999999997"));
	ASN_STRUCT_FREE(asn_DEF_Big, c);
	c = from_xer(&asn_DEF_Big, "25E-99999999999999999999", &ok);
	assert(ok && c);
	assert(asn_REAL_equals_decimal(c, "2.5E-99999999999999999998"));
	assert(!asn_REAL_equals_decimal(c, "2.5E-99999999999999999999"));
	ASN_STRUCT_FREE(asn_DEF_Big, c);

	/* a short exponent plus the position of the first digit (more digits than the exponent has) */
	{
		char big[512], want_e[16];
		size_t k;
		for(k = 0; k < 404; k++) big[k] = (char)('1' + (int)(k % 9));
		strcpy(big + 404, "E10");
		c = from_xer(&asn_DEF_Big, big, &ok);
		assert(ok && c);
		nb = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, &asn_DEF_Big, c);
		assert(nb.buffer && nb.result.encoded > 0);
		snprintf(want_e, sizeof(want_e), "E413");
		assert(strstr((char *)nb.buffer, want_e) != 0);
		free(nb.buffer);
		ASN_STRUCT_FREE(asn_DEF_Big, c);
		c = from_xer(&asn_DEF_Big, "1.5E-3", &ok);
		assert(ok && c);
		assert(asn_REAL_equals_decimal(c, "15E-4"));
		ASN_STRUCT_FREE(asn_DEF_Big, c);
	}

	/* the XER text is written back with all its digits */
	{
		char out[256];
		size_t ol = 0;
		(void)ol;
		nb = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, &asn_DEF_Big, a);
		assert(nb.buffer && nb.result.encoded > 0);
		snprintf(out, sizeof(out), "1.0E%s", e25);
		assert(strstr((char *)nb.buffer, out) != 0);
		free(nb.buffer);
	}

	/* JER: the digits of the exponent are copied */
	nb = asn_encode_to_new_buffer(0, ATS_JER, &asn_DEF_Big, a);
	assert(nb.buffer && nb.result.encoded > 0);
	assert(strstr((char *)nb.buffer, e25) != 0);
	ASN_STRUCT_FREE(asn_DEF_Big, b);
	b = 0;
	rv = asn_decode(0, ATS_JER, &asn_DEF_Big, (void **)&b, nb.buffer,
	                (size_t)nb.result.encoded);
	assert(rv.code == RC_OK && b);
	assert(asn_REAL_equals_decimal(b, text));
	free(nb.buffer);
	ASN_STRUCT_FREE(asn_DEF_Big, b);
	b = 0;

	/* OER and PER */
	nb = asn_encode_to_new_buffer(0, ATS_CANONICAL_OER, &asn_DEF_Big, a);
	assert(nb.buffer && nb.result.encoded > 0);
	rv = asn_decode(0, ATS_BASIC_OER, &asn_DEF_Big, (void **)&b, nb.buffer,
	                (size_t)nb.result.encoded);
	assert(rv.code == RC_OK && b);
	assert(asn_REAL_equals_decimal(b, text));
	free(nb.buffer);
	ASN_STRUCT_FREE(asn_DEF_Big, b);
	b = 0;
	nb = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Big, a);
	assert(nb.buffer && nb.result.encoded > 0);
	rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Big, (void **)&b,
	                nb.buffer, (size_t)nb.result.encoded);
	assert(rv.code == RC_OK && b);
	assert(asn_REAL_equals_decimal(b, text));
	free(nb.buffer);
	ASN_STRUCT_FREE(asn_DEF_Big, b);

	/* a value range of 0..MAX holds it, its negative is below */
	{
		char eb[128];
		size_t el = sizeof(eb);
		p = from_xer(&asn_DEF_Pos, text, &ok);
		assert(ok && p);
		assert(asn_check_constraints(&asn_DEF_Pos, p, eb, &el) == 0);
		ASN_STRUCT_FREE(asn_DEF_Pos, p);
		snprintf(dtxt, sizeof(dtxt), "-1E%s", e25);
		p = from_xer(&asn_DEF_Pos, dtxt, &ok);
		assert(ok && p);
		el = sizeof(eb);
		assert(asn_check_constraints(&asn_DEF_Pos, p, eb, &el) != 0);
		ASN_STRUCT_FREE(asn_DEF_Pos, p);
	}

	/* a literal in a comparison, and the decimal exponent of 18 digits */
	assert(asn_REAL_cmp_literal(a, "1E1000000000000000000000001") < 0);
	assert(asn_REAL_cmp_literal(a, "1E1000000000000000000000000") == 0);
	assert(asn_REAL_cmp_literal(a, "9E999999999999999999999999") > 0);
	ASN_STRUCT_FREE(asn_DEF_Big, a);
	return 0;
}
