/*
 * A constraint on the type written in an object of an object set which leaves a
 * REAL component base 10 values only: the open type value is encoded in base
 * 10 (X.680 51.8.9, X.690 8.5.4), the type named is encoded as before,
 * KNOWN-ISSUES row 765; C double.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Om.h>
#include <Om2.h>
#include <Om3.h>
#include <Om4.h>
#include <Oshp.h>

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
	value(&asn_DEF_Om, "<Om><id>1</id><v><Oshp><r>1.5</r></Oshp></v></Om>",
		S_("\x30\x0c\x80\x01\x01\xa1\x07\x30\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Om, "<Om><id>2</id><v><Oshp_2><r>1.5</r></Oshp_2></v></Om>",
		S_("\x30\x10\x80\x01\x02\xa1\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om, "<Om><id>3</id><v><SEQUENCE><r>1.5</r></SEQUENCE></v></Om>",
		S_("\x30\x10\x80\x01\x03\xa1\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om, "<Om><id>4</id><v><Oshp_2><r>1.5</r></Oshp_2></v></Om>",
		S_("\x30\x10\x80\x01\x04\xa1\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om, "<Om><id>5</id><v><Oshp_3><r>1.5</r></Oshp_3></v></Om>",
		S_("\x30\x0c\x80\x01\x05\xa1\x07\x30\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Om, "<Om><id>6</id><v><Oq><a>1.5</a><c>1.5</c></Oq></v></Om>",
		S_("\x30\x15\x80\x01\x06\xa1\x10\x30\x0e\x80\x03\x80\xff\x03\x81\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om, "<Om><id>7</id><v><SEQUENCE_OF><Oshp><r>1.5</r></Oshp></SEQUENCE_OF></v></Om>",
		S_("\x30\x12\x80\x01\x07\xa1\x0d\x30\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om, "<Om><id>8</id><v><Oshp_4><r>1.5</r></Oshp_4></v></Om>",
		S_("\x30\x10\x80\x01\x08\xa1\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om, "<Om><id>9</id><v><REAL>1.5</REAL></v></Om>",
		S_("\x30\x0e\x80\x01\x09\xa1\x09\x09\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om2, "<Om2><id>1</id><v><Oshp><r>1.5</r></Oshp></v></Om2>",
		S_("\x30\x10\x80\x01\x01\xa1\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om2, "<Om2><id>2</id><v><Oshp_2><r>1.5</r></Oshp_2></v></Om2>",
		S_("\x30\x0c\x80\x01\x02\xa1\x07\x30\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Om3, "<Om3><id>1</id><v><Oshp><r>1.5</r></Oshp></v></Om3>",
		S_("\x30\x10\x80\x01\x01\xa1\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Om3, "<Om3><id>2</id><v><Oshp_2><r>1.5</r></Oshp_2></v></Om3>",
		S_("\x30\x0c\x80\x01\x02\xa1\x07\x30\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	value(&asn_DEF_Om4, "<Om4><Ot><id>1</id><v><Oshp><r>1.5</r></Oshp></v></Ot></Om4>",
		S_("\x30\x12\x30\x10\x80\x01\x01\xa1\x0b\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31"),
		NONE, NONE);
	value(&asn_DEF_Oshp, "<Oshp><r>1.5</r></Oshp>",
		S_("\x30\x05\x80\x03\x80\xff\x03"),
		NONE, NONE);
	return 0;
}
