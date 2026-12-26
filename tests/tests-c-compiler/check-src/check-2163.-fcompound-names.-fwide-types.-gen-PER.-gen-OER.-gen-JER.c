/*
 * A constraint on a reference to a named type which fixes the base of a REAL
 * component: a realnumber of the reference is the value of that base
 * (X.680 51.8, 21.8, X.690 8.5.4), KNOWN-ISSUES row 575; -fwide-types.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <S.h>
#include <T.h>
#include <Ten.h>
#include <H.h>
#include <L.h>
#include <M.h>
#include <N.h>
#include <Nt.h>
#include <F.h>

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

static void
value(const asn_TYPE_descriptor_t *td, const char *xer, const char *jer,
      const char *der, size_t der_len) {
	const enum asn_transfer_syntax syn[][2] = {
		{ ATS_UNALIGNED_CANONICAL_PER, ATS_UNALIGNED_BASIC_PER },
		{ ATS_ALIGNED_CANONICAL_PER, ATS_ALIGNED_BASIC_PER },
		{ ATS_CANONICAL_OER, ATS_BASIC_OER },
		{ ATS_DER, ATS_BER },
	};
	void *p = 0;
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	size_t i;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &p, xer, strlen(xer));

	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, p, errbuf, &errlen) == 0);
	same(td, p, ATS_DER, der, der_len);
	if(jer)
		same(td, p, ATS_JER_MINIFIED, jer, strlen(jer));
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		unsigned char out[512];
		void *q = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syn[i][0], td, p,
			out, sizeof(out));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(out));
		rv = asn_decode(0, syn[i][1], td, &q, out, er.encoded);
		assert(rv.code == RC_OK);
		same(td, q, ATS_DER, der, der_len);
		ASN_STRUCT_FREE(*td, q);
	}
	ASN_STRUCT_FREE(*td, p);
}
#define	S_(lit)	lit, sizeof(lit) - 1
#define	X_(T, xer)	&asn_DEF_##T, "<" #T ">" xer "</" #T ">"

#define	R2	"\x80\xff\x03"		/* 1.5, base 2 */
#define	R10	"\x03" "15.E-1"		/* 1.5, base 10 */
#define	RR	"<r>1.5</r>"

int
main() {
	value(X_(S, RR), 0, S_("\x30\x09\x80\x07" R10));
	value(X_(T, RR), 0, S_("\x30\x05\x80\x03" R2));
	value(X_(Ten, RR), "{\"r\":1.5}", S_("\x30\x09\x80\x07" R10));
	value(X_(H, "<s>" RR "</s>"), 0, S_("\x30\x07\xa0\x05\x80\x03" R2));
	value(X_(L, "<S>" RR "</S>"), 0, S_("\x30\x07\x30\x05\x80\x03" R2));
	value(X_(M, "<a>" RR "</a><p>" RR "</p><b>" RR "</b>"), 0,
		S_("\x30\x1d" "\xa0\x05\x80\x03" R2 "\xa1\x09\x80\x07" R10
		   "\xa2\x09\x80\x07" R10));
	value(X_(N, RR), 0, S_("\x30\x09\x80\x07" R10));
	value(X_(Nt, RR), 0, S_("\x30\x05\x80\x03" R2));
	value(X_(F, "<s><a>1.5</a></s>"), 0, S_("\x30\x07\xa0\x05\x80\x03" R2));

	return 0;
}
