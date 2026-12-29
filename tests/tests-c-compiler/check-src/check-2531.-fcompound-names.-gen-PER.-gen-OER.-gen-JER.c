/*
 * 2531: tags before tags in IMPLICIT and AUTOMATIC TAGS, around dummies and
 * on obj.&Type (X.680 31.2, X.681 14). Random values: the bytes are those of
 * the same types written by hand.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <D.h>
#include <HD.h>
#include <PI.h>
#include <PT.h>
#include <HPT.h>
#include <PV.h>
#include <Q.h>
#include <HQ.h>
#include <R.h>
#include <HR.h>
#include <QL.h>
#include <HQL.h>
#include <Sel.h>
#include <HSel.h>
#include <K.h>
#include <HK.h>
#include <Y.h>
#include <HY.h>
#include <F.h>
#include <G.h>
#include <Li.h>
#include <Ls.h>
#include <Named.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER, ATS_BER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER, ATS_CANONICAL_XER,
#ifdef	ASN_ENABLE_JER_SUPPORT
	ATS_JER_MINIFIED,
#endif
};
#define	SYNTAXES	(sizeof(syntaxes) / sizeof(syntaxes[0]))

/* The XML without the element of the outermost type, which is its name */
static void
inside(unsigned char *buf, ssize_t *len) {
	unsigned char *a = memchr(buf, '>', *len);
	ssize_t end = *len - 1;
	while(end > 0 && buf[end] != '<') end--;
	if(a && end > a - buf) {
		*len = end - (a - buf) - 1;
		memmove(buf, a + 1, *len);
	}
}

/*
 * Decodes the DER, encodes it back and reads every other encoding of it
 * again. With "hand", its encodings are those of the other type.
 */
static void
check(const asn_TYPE_descriptor_t *td, const asn_TYPE_descriptor_t *hand,
      const char *der, size_t der_len) {
	void *st = 0, *st2 = 0;
	size_t k;

	assert(asn_decode(0, ATS_BER, td, &st, der, der_len).code == RC_OK);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	if(hand)
		assert(asn_decode(0, ATS_BER, hand, &st2, der, der_len).code
		       == RC_OK);
	for(k = 0; k < SYNTAXES; k++) {
		unsigned char buf[32768], buf2[32768];
		void *copy = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[k], td,
			st, buf, sizeof(buf));
		ssize_t len = er.encoded;
		assert(len > 0 && (size_t)len <= sizeof(buf));
		if(syntaxes[k] == ATS_DER)
			assert((size_t)len == der_len
			       && memcmp(buf, der, der_len) == 0);
		assert(asn_decode(0, syntaxes[k], td, &copy, buf, len).code
		       == RC_OK);
		assert(td->op->compare_struct(td, st, copy) == 0);
		ASN_STRUCT_FREE(*td, copy);
		if(hand) {
			ssize_t len2 = asn_encode_to_buffer(0, syntaxes[k],
				hand, st2, buf2, sizeof(buf2)).encoded;
			assert(len2 > 0 && (size_t)len2 <= sizeof(buf2));
			if(syntaxes[k] == ATS_CANONICAL_XER) {
				inside(buf, &len);
				inside(buf2, &len2);
			}
			/* (the element of QL has the name of the actual
			 * parameter in XML, as without a second tag) */
			if(!(td == &asn_DEF_QL
			     && syntaxes[k] == ATS_CANONICAL_XER))
				assert(len == len2
				       && memcmp(buf, buf2, len) == 0);
		}
	}
	ASN_STRUCT_FREE(*td, st);
	if(hand) ASN_STRUCT_FREE(*hand, st2);
}

/* BER which does not have both tags */
static void
refused(const asn_TYPE_descriptor_t *td, const char *ber, size_t len) {
	void *st = 0;
	assert(asn_decode(0, ATS_BER, td, &st, ber, len).code != RC_OK);
	ASN_STRUCT_FREE(*td, st);
}

/* Random values of "td": their encodings, and those of "hand" for them */
static void
random_values(const asn_TYPE_descriptor_t *td,
	      const asn_TYPE_descriptor_t *hand) {
	int i, done = 0;
	for(i = 0; i < 100; i++) {
		void *st = 0;
		unsigned char der[32768];
		asn_enc_rval_t er;
		if(asn_random_fill(td, &st, 60) != 0
		   || asn_check_constraints(td, st, 0, 0) != 0) {
			ASN_STRUCT_FREE(*td, st);
			continue;
		}
		er = asn_encode_to_buffer(0, ATS_DER, td, st, der,
			sizeof(der));
		ASN_STRUCT_FREE(*td, st);
		assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(der));
		check(td, hand, (const char *)der, er.encoded);
		done++;
	}
	assert(done > 50);
}

#define	PAIR(t, h)	random_values(&asn_DEF_##t, &asn_DEF_##h)
#define	ALONE(t)	random_values(&asn_DEF_##t, 0)
#define	CHECK(t, s)	check(&asn_DEF_##t, 0, s, sizeof(s) - 1)

int
main(void) {
#ifdef	_WIN32
	srand(2531);
#else
	srandom(2531);
#endif
	PAIR(D, HD);
	PAIR(PT, HPT);
	PAIR(Q, HQ);
	PAIR(R, HR);
	PAIR(QL, HQL);
	PAIR(Sel, HSel);
	PAIR(K, HK);
	PAIR(Y, HY);
	ALONE(PI);
	ALONE(PV);
	ALONE(F);
	ALONE(G);
	ALONE(Li);
	ALONE(Ls);
	ALONE(Named);

	/* [1] around [2], IMPLICIT on the SEQUENCE and the ENUMERATED */
	CHECK(Named, "\xa1\x05\xa2\x03\x02\x01\x05");
	CHECK(Li, "\x30\x07\xa1\x05\xa2\x03\x02\x01\x05");
	CHECK(G, "\xa5\x03\x86\x01\x01");
	CHECK(G, "\xa7\x07\xa8\x05\xa5\x03\x86\x01\x01");
	/* a dummy: [1] is EXPLICIT around the actual's [4] */
	CHECK(PT, "\x30\x0c\xa1\x03\x84\x01\x05"
		"\xa2\x05\xa3\x03\x84\x01\x06");
	return 0;
}
