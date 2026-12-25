/*
 * REAL (5): a number is a realnumber (X.680 12.9) and names the base 10 value
 * (21.8). The check of a REAL_t refuses the base 2 value of the same number
 * (KNOWN-ISSUES row 592).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Five.h>
#include <Some.h>
#include <Two.h>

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
#define	OK(td, lit, want) do {					\
		void *p = DEC(td, ATS_DER, lit);			\
		assert(p && check(&td, p) == (want));			\
		ASN_STRUCT_FREE(td, p);					\
	} while(0)
	OK(asn_DEF_Five, "\x09\x06\x03" "5.E+0", 1);
	OK(asn_DEF_Five, "\x09\x03\x80\x00\x05", 0);
	OK(asn_DEF_Some, "\x09\x06\x03" "5.E+0", 1);
	OK(asn_DEF_Some, "\x09\x03\x80\x00\x05", 0);
	OK(asn_DEF_Some, "\x09\x07\x03" "-3.E+0", 1);
	OK(asn_DEF_Some, "\x09\x03\xc0\x00\x03", 0);
	/* a range is by number: both bases (X.680 51.4.2) */
	OK(asn_DEF_Some, "\x09\x03\x80\x03\x01", 1);
	OK(asn_DEF_Some, "\x09\x06\x03" "8.E+0", 1);
	OK(asn_DEF_Two, "\x09\x03\x80\x00\x05", 1);
	OK(asn_DEF_Two, "\x09\x06\x03" "5.E+0", 0);
	{
		Five_t *p = dec_text(&asn_DEF_Five, ATS_BASIC_XER, "<Five>5</Five>");
		assert(p && check(&asn_DEF_Five, p));
		ASN_STRUCT_FREE(asn_DEF_Five, p);
	}
	return 0;
}
