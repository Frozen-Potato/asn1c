/*
 * X.697 23.3 and A.4: REAL (0 | WITH COMPONENTS { ..., base (10), ... }) has
 * the effective base 10 only, zero having no base: a JSON number.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Annex.h>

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
		Annex_t *p = dec_text(&asn_DEF_Annex, ATS_JER, "14.56");
		assert(p && check(&asn_DEF_Annex, p));
		ENC(asn_DEF_Annex, p, ATS_JER_MINIFIED, "14.56");
		ENC(asn_DEF_Annex, p, ATS_DER, "\x09\x09\x03" "1456.E-2");
		ASN_STRUCT_FREE(asn_DEF_Annex, p);
		p = dec_text(&asn_DEF_Annex, ATS_JER, "0");
		assert(p && check(&asn_DEF_Annex, p));
		ENC(asn_DEF_Annex, p, ATS_DER, "\x09\x00");
		ASN_STRUCT_FREE(asn_DEF_Annex, p);
	}
	return 0;
}
