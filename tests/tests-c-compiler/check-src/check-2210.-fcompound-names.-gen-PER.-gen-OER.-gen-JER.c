/*
 * A constraint on a reference to a SEQUENCE with root components after its
 * second extension marker leaves a REAL component base 10 values only: it is
 * encoded in base 10 in every syntax (X.680 51.8.9, X.690 8.5.4, X.691 15.1),
 * KNOWN-ISSUES row 766; C double.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Tq.h>
#include <Tqt.h>
#include <Tqc.h>
#include <Tqm.h>
#include <Tqgt.h>
#include <Tset.h>
#include <Tsett.h>
#include <Tpt.h>
#include <Tqs.h>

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
	/* the named types: base 2, as before */
	value(&asn_DEF_Tq, "<Tq><a>1.5</a><c>1.5</c></Tq>",
		S_("\x30\x0a\x80\x03\x80\xff\x03\x81\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Tset, "<Tset><a>1.5</a><c>1.5</c></Tset>",
		S_("\x31\x0a\x80\x03\x80\xff\x03\x81\x03\x80\xff\x03"),
		NONE, NONE);
	/* references: the textual table and that of PER and OER */
	value(&asn_DEF_Tqt, "<Tqt><a>1.5</a><c>1.5</c></Tqt>",
		S_("\x30\x12\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\x81\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, S_("\x00\x07\x03\x31\x35\x2e\x45\x2d\x31\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Tqc, "<Tqc><a>1.5</a><c>1.5</c></Tqc>",
		S_("\x30\x0e\x80\x03\x80\xff\x03\x81\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Tqm, "<Tqm><p><a>1.5</a><c>1.5</c></p><q><a>1.5</a><c>1.5</c></q><r><a>1.5</a><x>3</x><c>1.5</c></r></Tqm>",
		S_("\x30\x33\xa0\x12\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\x81\x07\x03\x31\x35\x2e\x45\x2d\x31\xa1\x0a\x80\x03\x80\xff\x03\x81\x03\x80\xff\x03\xa2\x11\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\x82\x01\x03\x81\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Tqgt, "<Tqgt><a>1.5</a><g>1.5</g><c>1.5</c></Tqgt>",
		S_("\x30\x17\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\x82\x07\x03\x31\x35\x2e\x45\x2d\x31\x81\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Tsett, "<Tsett><a>1.5</a><c>1.5</c></Tsett>",
		S_("\x31\x12\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\x81\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Tpt, "<Tpt><a>1.5</a><c>1.5</c></Tpt>",
		S_("\x30\x12\xa0\x05\x09\x03\x80\xff\x03\xa1\x09\x09\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Tqs, "<Tqs><Tq><a>1.5</a><c>1.5</c></Tq></Tqs>",
		S_("\x30\x10\x30\x0e\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\x81\x03\x80\xff\x03"),
		NONE, NONE);
	return 0;
}
