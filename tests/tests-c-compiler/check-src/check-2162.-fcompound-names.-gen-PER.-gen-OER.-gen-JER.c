/*
 * A constraint on a reference to a named type which leaves a REAL component
 * base 10 values only: the values of the reference have it in base 10
 * (X.690 8.5.4, X.691 15.1), those of the named type in base 2 as before,
 * KNOWN-ISSUES row 575; C double.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>
#include <U.h>
#include <S.h>
#include <H.h>
#include <M.h>
#include <L.h>
#include <Lt.h>
#include <St.h>
#include <Deep.h>
#include <Ct.h>
#include <Sc.h>
#include <Pt.h>
#include <Imp.h>
#include <Rt.h>
#include <Szm.h>
#include <Ls.h>
#include <Sz.h>
#include <Pc.h>
#include <Qc.h>
#include <Rn.h>
#include <Dt.h>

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

#define	R2	"\x80\xff\x03"		/* 1.5, base 2 */
#define	R10	"\x03" "15.E-1"		/* 1.5, base 10 */
#define	RR	"<r>1.5</r>"

int
main() {
	/* the named type itself: as before */
	value(X_(S, RR), S_("\x30\x05\x80\x03" R2), S_("\x03" R2), S_("\x03" R2));
	/* a type defined as a constrained reference, and a name of that */
	value(X_(T, RR), S_("\x30\x09\x80\x07" R10), S_("\x07" R10), S_("\x07" R10));
	value(X_(U, RR), S_("\x30\x09\x80\x07" R10), S_("\x07" R10), S_("\x07" R10));
	value(X_(Imp, RR), S_("\x30\x09\x80\x07" R10), S_("\x07" R10), S_("\x07" R10));
	/* members */
	value(X_(H, "<s>" RR "</s>"), S_("\x30\x0b\xa0\x09\x80\x07" R10),
		S_("\x07" R10), S_("\x07" R10));
	value(X_(M, "<a>" RR "</a><p>" RR "</p><q>" RR "</q><e>" RR "</e>"),
		S_("\x30\x2a" "\x30\x09\x80\x07" R10 "\x30\x05\x80\x03" R2
		   "\x30\x09\x80\x07" R10 "\xa7\x0b\x30\x09\x80\x07" R10),
		S_("\x07" R10 "\x03" R2 "\x07" R10 "\x07" R10),
		S_("\x07" R10 "\x03" R2 "\x07" R10 "\x07" R10));
	/* lists */
	value(X_(L, "<S>" RR "</S>"), S_("\x30\x0b\x30\x09\x80\x07" R10),
		S_("\x01\x07" R10), S_("\x01\x01\x07" R10));
	value(X_(Ls, "<S>" RR "</S>"), S_("\x30\x07\x30\x05\x80\x03" R2),
		S_("\x01\x03" R2), S_("\x01\x01\x03" R2));
	value(X_(Lt, "<S>" RR "</S>"), S_("\x30\x0b\x30\x09\x80\x07" R10),
		S_("\x01\x07" R10), S_("\x01\x01\x07" R10));
	value(X_(St, "<REAL>1.5</REAL>"), S_("\x31\x09\x09\x07" R10),
		S_("\x01\x07" R10), S_("\x01\x01\x07" R10));
	/* a named type and a type written in place inside a named type */
	value(X_(Deep, "<s>" RR "</s><w>" RR "</w><n>1.5</n>"),
		S_("\x30\x1b\xa0\x09\x80\x07" R10 "\xa1\x09\x80\x07" R10
		   "\x82\x03" R2),
		S_("\x07" R10 "\x07" R10 "\x03" R2),
		S_("\x07" R10 "\x07" R10 "\x03" R2));
	/* CHOICE, SET */
	value(X_(Ct, RR), S_("\x80\x07" R10), NONE, NONE);
	value(X_(Sc, "<c>" RR "</c><d>" RR "</d>"),
		S_("\x30\x16\xa0\x09\x80\x07" R10 "\xa1\x09\x80\x07" R10),
		NONE, NONE);
	/* a parameterized type, a type which refers to itself */
	value(X_(Pt, RR "<i>5</i>"),
		S_("\x30\x0c\x80\x07" R10 "\x81\x01\x05"), NONE, NONE);
	value(X_(Rt, RR "<next>" RR "</next>"),
		S_("\x30\x10\x80\x07" R10 "\xa1\x05\x80\x03" R2), NONE, NONE);
	/* the named type's size stays with the member */
	value(X_(Szm, "<l><S>" RR "</S></l>"),
		S_("\x30\x0d\xa0\x0b\x30\x09\x80\x07" R10), NONE, NONE);
	value(X_(Sz, "<S>" RR "</S>"), S_("\x30\x07\x30\x05\x80\x03" R2),
		NONE, NONE);
	/* types written in place in named types, recursion, DEFAULT */
	value(X_(Pc, "<SEQUENCE>" RR "</SEQUENCE>"),
		S_("\x30\x0b\x30\x09\x80\x07" R10), NONE, NONE);
	value(X_(Qc, "<SEQUENCE>" RR "</SEQUENCE>"),
		S_("\x30\x0b\x30\x09\x80\x07" R10), NONE, NONE);
	value(X_(Rn, "<n><n>" RR "</n>" RR "</n>" RR),
		S_("\x30\x1b\xa0\x14\xa0\x09\x81\x07" R10 "\x81\x07" R10
		   "\x81\x03" R2), NONE, NONE);
	value(X_(Dt, "<d>2.5</d><x>1.5</x>"),
		S_("\x30\x12\x81\x07\x03" "25.E-1" "\x82\x07" R10), NONE, NONE);

	return 0;
}
