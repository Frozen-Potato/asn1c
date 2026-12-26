/*
 * A member or element typed by a class field whose type is the name of a REAL
 * type, with a constraint of its own which fixes the base 10
 * (X.680 51.8, 21.8, X.690 8.5.4), KNOWN-ISSUES row 750; C double.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <H.h>
#include <L.h>
#include <D.h>
#include <K.h>
#include <S.h>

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

/* Read from XML text, checked, encoded exactly so and read back the same */
static void
value(const asn_TYPE_descriptor_t *td, const char *xer,
      enum asn_transfer_syntax enc, enum asn_transfer_syntax dec,
      const char *want, size_t len) {
	void *p = 0, *q = 0;
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &p, xer, strlen(xer));

	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, p, errbuf, &errlen) == 0);
	same(td, p, enc, want, len);
	rv = asn_decode(0, dec, td, &q, want, len);
	assert(rv.code == RC_OK && rv.consumed == len);
	same(td, q, enc, want, len);
	ASN_STRUCT_FREE(*td, p);
	ASN_STRUCT_FREE(*td, q);
}
#define	S_(lit)	lit, sizeof(lit) - 1
#define	DER(T, xer, oct)	\
	value(&asn_DEF_##T, "<" #T ">" xer "</" #T ">", ATS_DER, ATS_BER, S_(oct))
#define	PER(T, xer, oct) do {	\
	value(&asn_DEF_##T, "<" #T ">" xer "</" #T ">",	\
		ATS_UNALIGNED_CANONICAL_PER, ATS_UNALIGNED_BASIC_PER, S_(oct)); \
	value(&asn_DEF_##T, "<" #T ">" xer "</" #T ">",	\
		ATS_ALIGNED_CANONICAL_PER, ATS_ALIGNED_BASIC_PER, S_(oct)); \
	} while(0)
#define	OER(T, xer, oct)	\
	value(&asn_DEF_##T, "<" #T ">" xer "</" #T ">", ATS_CANONICAL_OER,	\
		ATS_BASIC_OER, S_(oct))

#define	R2	"\x80\xff\x03"		/* 1.5, base 2 */
#define	R10	"\x03" "15.E-1"		/* 1.5, base 10 */

int
main() {
	DER(H, "<a>1.5</a><c>1.5</c><t>1.5</t><n>1.5</n><o>1.5</o>",
		"\x30\x2b" "\x09\x07" R10 "\x09\x03" R2
		"\xa7\x09" "\x09\x07" R10
		"\x09\x07" R10 "\x09\x07" R10);
	DER(L, "<Amount>1.5</Amount>", "\x30\x09" "\x09\x07" R10);
	DER(D, "1.5", "\x09\x07" R10);
	DER(K, "<a>1.5</a>", "\x80\x07" R10);
	DER(S, "<s><a>1.5</a></s>",
		"\x30\x0b\xa0\x09\x80\x07" R10);
	PER(D, "1.5", "\x07" R10);
	OER(D, "1.5", "\x07" R10);
	PER(L, "<Amount>1.5</Amount>", "\x01\x07" R10);
	OER(L, "<Amount>1.5</Amount>", "\x01\x01\x07" R10);
	PER(S, "<s><a>1.5</a></s>", "\x07" R10);

	return 0;
}
