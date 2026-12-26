/*
 * WITH COMPONENT of a list leaves its REAL elements base 10 values only: they
 * are encoded in base 10 (X.690 8.5.4, KNOWN-ISSUES row 575); C double.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <L.h>
#include <Lref.h>
#include <Lo.h>
#include <Lm.h>
#include <Ls.h>
#include <Ll.h>
#include <Lt.h>

/*
 * The value is read from its XML text, checked, and every encoding of it is
 * exactly the one given, is read back and written again the same.
 */
static void
same(const asn_TYPE_descriptor_t *td, const void *p,
     enum asn_transfer_syntax ats, const void *want, size_t len) {
	unsigned char out[512];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, out, sizeof(out));
	if(er.encoded < 0 || (size_t)er.encoded != len || memcmp(out, want, len)) {
		fprintf(stderr, "%s, syntax %d: %zd octets, not the expected %zu\n",
			td->name, (int)ats, er.encoded, len);
		assert(!"encoding");
	}
}

static void
value(const asn_TYPE_descriptor_t *td, const char *xer, const char *jer,
      const char *der, size_t der_len, const char *uper, size_t uper_len,
      const char *aper, size_t aper_len, const char *oer, size_t oer_len) {
	const struct {
		enum asn_transfer_syntax enc, dec;
		const char *want;
		size_t len;
	} c[] = {
		{ ATS_DER, ATS_BER, der, der_len },
		{ ATS_UNALIGNED_CANONICAL_PER, ATS_UNALIGNED_BASIC_PER,
			uper, uper_len },
		{ ATS_ALIGNED_CANONICAL_PER, ATS_ALIGNED_BASIC_PER,
			aper, aper_len },
		{ ATS_CANONICAL_OER, ATS_BASIC_OER, oer, oer_len },
		{ ATS_JER_MINIFIED, ATS_JER, jer, strlen(jer) },
	};
	void *p = 0;
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	size_t i;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &p, xer, strlen(xer));

	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, p, errbuf, &errlen) == 0);
	for(i = 0; i < sizeof(c) / sizeof(c[0]); i++) {
		void *q = 0;
		same(td, p, c[i].enc, c[i].want, c[i].len);
		rv = asn_decode(0, c[i].dec, td, &q, c[i].want, c[i].len);
		assert(rv.code == RC_OK && rv.consumed == c[i].len);
		same(td, q, ATS_DER, der, der_len);
		ASN_STRUCT_FREE(*td, q);
	}
	ASN_STRUCT_FREE(*td, p);
}
#define	S(lit)	lit, sizeof(lit) - 1
#define	VALUE(T, xer, jer, der, uper, aper, oer)	\
	value(&asn_DEF_##T, "<" #T ">" xer "</" #T ">", jer,	\
		S(der), S(uper), S(aper), S(oer))

/* The contents octets of 1.5: base 10 (X.690 8.5.8, 11.3.2) and base 2 (8.5.7) */
#define	B10	"\x07\x03" "15.E-1"
#define	B2	"\x03\x80\xff\x03"
/* a SEQUENCE OF one such value */
#define	L10	"\x01" B10
#define	L2	"\x01" B2
#define	OL10	"\x01\x01" B10
#define	OL2	"\x01\x01" B2

int
main(void) {
	VALUE(L, "<REAL>1.5</REAL>", "[1.5]",
		"\x30\x09\x09" B10, L10, L10, OL10);
	VALUE(Lref, "<R>1.5</R>", "[1.5]",
		"\x30\x09\x09" B10, L10, L10, OL10);
	VALUE(Lo, "<REAL>1.5</REAL>", "[1.5]",
		"\x31\x09\x09" B10, L10, L10, OL10);
	VALUE(Lm, "<l><REAL>1.5</REAL></l>", "{\"l\":[1.5]}",
		"\x30\x0b\xa0\x09\x09" B10, L10, L10, OL10);
	VALUE(Ls, "<SEQUENCE><r>1.5</r></SEQUENCE>", "[{\"r\":1.5}]",
		"\x30\x0b\x30\x09\x80" B10, L10, L10, OL10);
	VALUE(Ll, "<SEQUENCE_OF><REAL>1.5</REAL></SEQUENCE_OF>", "[[1.5]]",
		"\x30\x0b\x30\x09\x09" B10, "\x01" L10, "\x01" L10, "\x01\x01" OL10);
	VALUE(Lt, "<x>1.5</x>", "[1.5]",
		"\x30\x0b\xa3\x09\x09" B10, L10, L10, OL10);
	return 0;
}
