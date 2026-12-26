/*
 * A REAL component which an inner type constraint of the type holding it
 * leaves base 10 values only is encoded in base 10 (X.690 8.5.4, KNOWN-ISSUES
 * row 575); C double.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <D.h>
#include <Nest.h>
#include <Refm.h>
#include <Tagm.h>
#include <Sett.h>
#include <Ch.h>
#include <Uni.h>
#include <Ext.h>
#include <Exc.h>
#include <Grp.h>
#include <Def.h>
#include <Par.h>
#include <Fld.h>
#include <Umix.h>
#include <Uone.h>
#include <Co.h>
#include <Plain.h>
#include <Opt.h>
#include <Imp.h>
#include <ChA.h>
#include <ChP.h>
#include <Part.h>
#include <Mand.h>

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
	VALUE(D, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x09\x80" B10, B10, B10, B10);
	VALUE(Refm, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x09\x80" B10, B10, B10, B10);
	VALUE(Uni, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x09\x80" B10, B10, B10, B10);
	/* extensible: base 10, and in JER as for an own constraint */
	VALUE(Ext, "<r>1.5</r>", "{\"r\":{\"base10Value\":1.5}}",
		"\x30\x09\x80" B10, B10, B10, B10);
	VALUE(Par, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x0b\xa0\x09\x09" B10, B10, B10, B10);
	VALUE(Fld, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x09\x80" B10, B10, B10, B10);
	VALUE(Nest, "<s><r>1.5</r></s>", "{\"s\":{\"r\":1.5}}",
		"\x30\x0b\xa0\x09\x80" B10, B10, B10, B10);
	VALUE(Tagm, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x0b\xa7\x09\x09" B10, B10, B10, B10);
	VALUE(Sett, "<r>1.5</r>", "{\"r\":1.5}",
		"\x31\x09\x80" B10, B10, B10, B10);
	VALUE(Ch, "<r>1.5</r>", "{\"r\":1.5}",
		"\x80" B10, "\x03\x81\x98\x9a\x97\x22\x96\x98\x80", "\x00" B10, "\x80" B10);
	VALUE(Exc, "<r>1.5</r><b><true/></b>", "{\"r\":1.5,\"b\":true}",
		"\x30\x0c\x80" B10 "\x81\x01\xff", B10 "\x80", B10 "\x80", B10 "\xff");
	VALUE(Grp, "<a><true/></a><r>1.5</r>", "{\"a\":true,\"r\":1.5}",
		"\x30\x0c\x80\x01\xff\x81" B10, "\xc0\x42\x01\xc0\xcc\x4d\x4b\x91\x4b\x4c\x40", "\xc0\x40\x08" B10, "\x80\xff\x02\x07\x80\x08" B10);
	VALUE(Def, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x09\x80" B10, "\x83\x81\x98\x9a\x97\x22\x96\x98\x80", "\x80" B10, "\x80" B10);
	VALUE(Umix, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x05\x80" B2, B2, B2, B2);
	VALUE(Uone, "<r>1.5</r><b><true/></b>", "{\"r\":1.5,\"b\":true}",
		"\x30\x08\x80" B2 "\x81\x01\xff", B2 "\x80", B2 "\x80", B2 "\xff");
	VALUE(Co, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x05\x80" B2, B2, B2, B2);
	VALUE(Plain, "<r>1.5</r>", "{\"r\":1.5}",
		"\x30\x05\x80" B2, B2, B2, B2);
	VALUE(Opt, "<r>1.5</r><b><true/></b>", "{\"r\":1.5,\"b\":true}",
		"\x30\x0c\x80" B10 "\x81\x01\xff", "\x83\x81\x98\x9a\x97\x22\x96\x98\xc0", "\x80" B10 "\x80", "\x80" B10 "\xff");
	VALUE(Imp, "<r>1.5</r><b><true/></b>", "{\"r\":1.5,\"b\":true}",
		"\x30\x0c\x80" B10 "\x81\x01\xff", "\x83\x81\x98\x9a\x97\x22\x96\x98\xc0", "\x80" B10 "\x80", "\x80" B10 "\xff");
	VALUE(ChA, "<r>1.5</r>", "{\"r\":1.5}",
		"\x80" B10, "\x03\x81\x98\x9a\x97\x22\x96\x98\x80", "\x00" B10, "\x80" B10);
	VALUE(ChP, "<r>1.5</r>", "{\"r\":1.5}",
		"\x80" B10, "\x03\x81\x98\x9a\x97\x22\x96\x98\x80", "\x00" B10, "\x80" B10);
	VALUE(Part, "<r>1.5</r><b><true/></b>", "{\"r\":1.5,\"b\":true}",
		"\x30\x08\x80" B2 "\x81\x01\xff", "\x81\xc0\x7f\x81\xc0", "\x80" B2 "\x80", "\x80" B2 "\xff");
	VALUE(Mand, "<r>1.5</r><b><true/></b>", "{\"r\":1.5,\"b\":true}",
		"\x30\x08\x80" B2 "\x81\x01\xff", B2 "\x80", B2 "\x80", B2 "\xff");
	{	/* the DEFAULT value is not written, and read back as 4.5 */
		void *p = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_DER, &asn_DEF_Def,
			&p, "\x30\x00", 2);
		assert(rv.code == RC_OK);
		same(&asn_DEF_Def, p, ATS_DER, "\x30\x00", 2);
		same(&asn_DEF_Def, p, ATS_JER_MINIFIED, S("{}"));
		ASN_STRUCT_FREE(asn_DEF_Def, p);
	}
	return 0;
}
