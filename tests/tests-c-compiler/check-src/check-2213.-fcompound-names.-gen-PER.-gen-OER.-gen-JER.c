/*
 * A REAL component limited to base 10 by a value set inside an inner type
 * constraint, given as a value set parameter (X.683 9.7) or by name (a
 * contained subtype, X.680 51.3): it is encoded in base 10 (X.690 8.5.4),
 * KNOWN-ISSUES row 767; C double.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Va.h>
#include <Vc.h>
#include <Vu.h>
#include <Vi.h>
#include <Vinc.h>
#include <Vn.h>
#include <W1.h>
#include <W2.h>
#include <W3.h>
#include <W4.h>
#include <W5.h>
#include <W6.h>
#include <W7.h>
#include <Vshp.h>

static void
same(const asn_TYPE_descriptor_t *td, const void *p,
     enum asn_transfer_syntax ats, const void *want, size_t len) {
	unsigned char out[512];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, out, sizeof(out));
	if(er.encoded < 0 || (size_t)er.encoded != len || memcmp(out, want, len)) {
		ssize_t i;
		fprintf(stderr, "%s, syntax %d: %zd octets, not the expected %zu:",
			td->name, (int)ats, er.encoded, len);
		for(i = 0; i < er.encoded; i++) fprintf(stderr, " %02x", out[i]);
		fprintf(stderr, "\n");
		assert(!"encoding");
	}
}

/*
 * Read from XML text and checked; the DER is exactly the one given; so are
 * UPER, APER and OER where given; every syntax reads back the same value.
 */
static void
value(const asn_TYPE_descriptor_t *td, const char *xer,
      const char *der, size_t der_len, const char *per, size_t per_len,
      const char *oer, size_t oer_len) {
	const enum asn_transfer_syntax syn[][2] = {
		{ ATS_UNALIGNED_CANONICAL_PER, ATS_UNALIGNED_BASIC_PER },
		{ ATS_ALIGNED_CANONICAL_PER, ATS_ALIGNED_BASIC_PER },
		{ ATS_CANONICAL_OER, ATS_BASIC_OER },
		{ ATS_DER, ATS_BER },
		{ ATS_JER_MINIFIED, ATS_JER },
		{ ATS_CANONICAL_XER, ATS_BASIC_XER },
	};
	void *p = 0;
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	size_t i;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &p, xer, strlen(xer));

	if(rv.code != RC_OK)
		fprintf(stderr, "%s: cannot read %s\n", td->name, xer);
	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, p, errbuf, &errlen) == 0);
	same(td, p, ATS_DER, der, der_len);
	if(per) {
		same(td, p, ATS_UNALIGNED_CANONICAL_PER, per, per_len);
		same(td, p, ATS_ALIGNED_CANONICAL_PER, per, per_len);
	}
	if(oer)
		same(td, p, ATS_CANONICAL_OER, oer, oer_len);
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		unsigned char out[512];
		void *q = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syn[i][0], td, p,
			out, sizeof(out));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(out));
		rv = asn_decode(0, syn[i][1], td, &q, out, er.encoded);
		if(rv.code != RC_OK)
			fprintf(stderr, "%s, syntax %d: not read back\n",
				td->name, (int)syn[i][0]);
		assert(rv.code == RC_OK);
		same(td, q, ATS_DER, der, der_len);
		ASN_STRUCT_FREE(*td, q);
	}
	ASN_STRUCT_FREE(*td, p);
}
#define	S_(lit)	lit, sizeof(lit) - 1
#define	NONE	0, 0
#define	X_(T, xer)	&asn_DEF_##T, "<" #T ">" xer "</" #T ">"

#define	S_(lit)	lit, sizeof(lit) - 1
#define	NONE	0, 0

int
main() {
	value(&asn_DEF_Va, "<Va><r>1.5</r></Va>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Vc, "<Vc><Vshp><r>1.5</r></Vshp></Vc>",
		S_("\x30\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, S_("\x01\x01\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Vu, "<Vu><r>1.5</r></Vu>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Vi, "<Vi><r>1.5</r></Vi>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Vinc, "<Vinc><r>1.5</r></Vinc>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Vn, "<Vn><r>1.5</r></Vn>",
		S_("\x30\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_W1, "<W1><r>1.5</r></W1>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_W2, "<W2><s><r>1.5</r></s></W2>",
		S_("\x30\x0b\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_W3, "<W3><r>1.5</r></W3>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_W4, "<W4><s><r>1.5</r></s></W4>",
		S_("\x30\x0b\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_W5, "<W5><s><t><r>1.5</r></t></s></W5>",
		S_("\x30\x0d\xa0\x0b\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_W6, "<W6><Vshp><r>1.5</r></Vshp></W6>",
		S_("\x30\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_W7, "<W7><r>1.5</r></W7>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Vshp, "<Vshp><r>1.5</r></Vshp>",
		S_("\x30\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	return 0;
}
