/*
 * A REAL whose values are single base 2 values is constrained to base 2: XER
 * reads 1.5 as the base 2 value (X.680 21.8, KNOWN-ISSUES row 591).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <One.h>
#include <Two.h>
#include <Mem.h>
#include <Mix.h>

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
		One_t *p = dec_text(&asn_DEF_One, ATS_BASIC_XER, "<One>1.5</One>");
		assert(p && check(&asn_DEF_One, p));
		ENC(asn_DEF_One, p, ATS_DER, "\x09\x03\x80\xff\x03");
		ENC(asn_DEF_One, p, ATS_UNALIGNED_BASIC_PER, "\x03\x80\xff\x03");
		ENC(asn_DEF_One, p, ATS_JER_MINIFIED, "1.5");
		ASN_STRUCT_FREE(asn_DEF_One, p);
	}
	{
		Two_t *p = dec_text(&asn_DEF_Two, ATS_BASIC_XER, "<Two>4.5</Two>");
		assert(p && check(&asn_DEF_Two, p));
		ENC(asn_DEF_Two, p, ATS_DER, "\x09\x03\x80\xff\x09");
		ASN_STRUCT_FREE(asn_DEF_Two, p);
	}
	{
		Mem_t *p = dec_text(&asn_DEF_Mem, ATS_BASIC_XER,
			"<Mem><m>1.5</m></Mem>");
		assert(p && check(&asn_DEF_Mem, p));
		ENC(asn_DEF_Mem, p, ATS_DER, "\x30\x05\x80\x03\x80\xff\x03");
		ASN_STRUCT_FREE(asn_DEF_Mem, p);
	}
	{
		Mix_t *p = dec_text(&asn_DEF_Mix, ATS_BASIC_XER, "<Mix>2.5</Mix>");
		assert(p && check(&asn_DEF_Mix, p));
		ENC(asn_DEF_Mix, p, ATS_DER, "\x09\x07\x03" "25.E-1");
		ASN_STRUCT_FREE(asn_DEF_Mix, p);
		p = DEC(asn_DEF_Mix, ATS_DER, "\x09\x03\x80\xff\x03");
		assert(p && check(&asn_DEF_Mix, p));
		ASN_STRUCT_FREE(asn_DEF_Mix, p);
	}
	return 0;
}
