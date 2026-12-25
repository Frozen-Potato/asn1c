/*
 * A REAL held as a C double whose values are base 10 values, but whose base no
 * inner type constraint restricts to 10, is the object of X.697 23.4 in JER
 * (23.1.3, 23.1.5; KNOWN-ISSUES row 596).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <One.h>
#include <Mem.h>
#include <Only.h>
#include <Zero.h>

/* the contents octets of 1.25, 1.5, 4.5 and 5 in base 2 (X.690 8.5.7) and in
 * base 10 (8.5.8, 11.3.2) */
static void *
dec(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
    const void *data, size_t len) {
	void *p = 0;
	asn_dec_rval_t rv = asn_decode(0, ats, td, &p, data, len);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, p);
		return 0;
	}
	return p;
}

static int
check(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[256];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el) == 0;
}

/* The encoding of p is exactly these octets (or this text) */
static void
enc_is(const asn_TYPE_descriptor_t *td, const void *p,
       enum asn_transfer_syntax ats, const void *want, size_t len) {
	char out[1024];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, out, sizeof(out));
	if(er.encoded < 0 || (size_t)er.encoded != len
	   || memcmp(out, want, len)) {
		fprintf(stderr, "%s, syntax %d: %zd octets, not the expected %zu\n",
			td->name, (int)ats, er.encoded, len);
		assert(!"encoding");
	}
}
#define	ENC(td, p, ats, lit)	enc_is(&td, p, ats, lit, sizeof(lit) - 1)

static void *
dec_text(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
         const char *text) {
	return dec(td, ats, text, strlen(text));
}
#define	DEC(td, ats, lit)	dec(&td, ats, lit, sizeof(lit) - 1)

int
main(void) {
	{
		One_t *p = dec_text(&asn_DEF_One, ATS_JER, "{\"base10Value\":1.5}");
		assert(p);
		ENC(asn_DEF_One, p, ATS_JER_MINIFIED, "{\"base10Value\":1.5}");
		ENC(asn_DEF_One, p, ATS_DER, "\x09\x07\x03" "15.E-1");
		ASN_STRUCT_FREE(asn_DEF_One, p);
		p = dec_text(&asn_DEF_One, ATS_JER, "{\"base10Value\":1.5}");
		assert(p && check(&asn_DEF_One, p));
		ASN_STRUCT_FREE(asn_DEF_One, p);
	}
	{
		Mem_t *p = dec_text(&asn_DEF_Mem, ATS_JER,
			"{\"m\":{\"base10Value\":1.5},\"n\":2}");
		assert(p);
		ENC(asn_DEF_Mem, p, ATS_JER_MINIFIED,
			"{\"m\":{\"base10Value\":1.5},\"n\":2.0}");
		ASN_STRUCT_FREE(asn_DEF_Mem, p);
	}
	{	/* constrained to base 10: a number (23.1.4) */
		Only_t *p = dec_text(&asn_DEF_Only, ATS_JER, "1.5");
		assert(p);
		ENC(asn_DEF_Only, p, ATS_JER_MINIFIED, "1.5");
		ASN_STRUCT_FREE(asn_DEF_Only, p);
	}
	{	/* zero is a number (23.1.2) */
		Zero_t *p = dec_text(&asn_DEF_Zero, ATS_JER, "0");
		assert(p);
		ENC(asn_DEF_Zero, p, ATS_JER_MINIFIED, "0.0");
		ASN_STRUCT_FREE(asn_DEF_Zero, p);
	}
	return 0;
}
