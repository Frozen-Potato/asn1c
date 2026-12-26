/*
 * A constraint on a class field member (CL.&f) whose field type is constructed,
 * which leaves a REAL component base 10 values only: it is encoded in base 10
 * (X.681 14.3, X.680 51.8.9, X.690 8.5.4), KNOWN-ISSUES row 767; C double.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Ftwo.h>
#include <Fqf.h>
#include <Fqe.h>
#include <Fsq.h>
#include <Ftop.h>
#include <Fcon.h>
#include <Fhold.h>
#include <Fch.h>
#include <Fop.h>
#include <Fhd.h>
#include <Fhdt.h>
#include <Fnode.h>
#include <Fshp.h>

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
	value(&asn_DEF_Ftwo, "<Ftwo><f><r>1.5</r></f><g><r>1.5</r></g><h><r>1.5</r></h><i><r>1.5</r></i><j><r>1.5</r></j><k><r>1.5</r></k><m><r>1.5</r></m></Ftwo>",
		S_("\x30\x41\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\xa1\x05\x80\x03\x80\xff\x03\xa2\x05\x80\x03\x80\xff\x03\xa3\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\xa4\x05\x80\x03\x80\xff\x03\xa5\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\xa6\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Fqf, "<Fqf><q><a>1.5</a><c>1.5</c></q></Fqf>",
		S_("\x30\x14\xa0\x12\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\x81\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Fqe, "<Fqe><Fq><a>1.5</a><c>1.5</c></Fq></Fqe>",
		S_("\x30\x10\x30\x0e\x80\x03\x80\xff\x03\x81\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Fsq, "<Fsq><Fshp><r>1.5</r></Fshp></Fsq>",
		S_("\x30\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, S_("\x01\x01\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Ftop, "<Ftop><r>1.5</r></Ftop>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Fcon, "<Fcon><r>1.5</r></Fcon>",
		S_("\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"), S_("\x07\x03\x31\x35\x2e\x45\x2d\x31"));
	value(&asn_DEF_Fhold, "<Fhold><f><r>1.5</r></f></Fhold>",
		S_("\x30\x0b\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Fch, "<Fch><f><r>1.5</r></f></Fch>",
		S_("\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Fop, "<Fop><f><r>1.5</r></f><i><r>1.5</r></i></Fop>",
		S_("\x30\x16\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\xa1\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Fhd, "<Fhd><f><r>1.5</r></f><a>1.5</a><s><r>1.5</r></s></Fhd>",
		S_("\x30\x13\xa0\x05\x80\x03\x80\xff\x03\x81\x03\x80\xff\x03\xa2\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Fhdt, "<Fhdt><f><r>1.5</r></f><a>1.5</a><s><r>1.5</r></s></Fhdt>",
		S_("\x30\x1b\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\x81\x07\x03\x31\x35\x2e\x45\x2d\x31\xa2\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Fnode, "<Fnode><f><r>1.5</r></f><next><f><r>1.5</r></f><next><f><r>1.5</r></f></next></next></Fnode>",
		S_("\x30\x21\xa0\x05\x80\x03\x80\xff\x03\xa1\x18\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31\xa1\x0b\xa0\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Fshp, "<Fshp><r>1.5</r></Fshp>",
		S_("\x30\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	return 0;
}
