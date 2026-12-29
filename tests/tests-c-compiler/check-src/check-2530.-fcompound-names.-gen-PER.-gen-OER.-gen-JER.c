/*
 * 2530: a tag written before another tag (X.680 31.2.1). The bytes are those
 * of the same types written with a name for every inner tagged type.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>
#include <HT.h>
#include <S.h>
#include <HS.h>
#include <L.h>
#include <O.h>
#include <C.h>
#include <Z.h>
#include <R.h>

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
			assert(len == len2 && memcmp(buf, buf2, len) == 0);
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

#define	CHECK(t, h, s)	check(&asn_DEF_##t, h, s, sizeof(s) - 1)
#define	REFUSED(t, s)	refused(&asn_DEF_##t, s, sizeof(s) - 1)

int
main(void) {
	CHECK(T, &asn_DEF_HT, "\xa9\x05\xaa\x03\x02\x01\x05");
	REFUSED(T, "\xa9\x03\x02\x01\x05");
	REFUSED(T, "\xaa\x03\x02\x01\x05");

	/* every member; then without "b" and with "c" at its DEFAULT */
	CHECK(S, &asn_DEF_HS, "\x30\x25"
		"\xa1\x05\xa2\x03\x02\x01\x01"
		"\xa3\x05\xa4\x03\x02\x01\x02"
		"\xa5\x05\xa6\x03\x02\x01\x03"
		"\xa7\x07\xa8\x05\xab\x03\x01\x01\xff"
		"\xac\x05\xad\x03\x02\x01\x04");
	CHECK(S, &asn_DEF_HS, "\x30\x16"
		"\xa1\x05\xa2\x03\x02\x01\x01"
		"\xa7\x07\xa8\x05\xab\x03\x01\x01\x00"
		"\xac\x04\xad\x02\x05\x00");
	REFUSED(S, "\x30\x14"
		"\xa1\x03\x02\x01\x01"
		"\xa7\x07\xa8\x05\xab\x03\x01\x01\x00"
		"\xac\x04\xad\x02\x05\x00");

	CHECK(L, 0, "\x30\x0e\xa3\x05\xa4\x03\x01\x01\xff"
		"\xa3\x05\xa4\x03\x01\x01\x00");
	CHECK(O, 0, "\x31\x07\xa3\x05\xa4\x03\x01\x01\xff");
	REFUSED(L, "\x30\x05\xa3\x03\x01\x01\xff");

	CHECK(C, 0, "\xa2\x05\xa1\x03\x02\x01\x05");
	CHECK(C, 0, "\xa1\x04\xa5\x02\x05\x00");

	/* the order of a SET is that of the outermost tags (X.690 10.3) */
	CHECK(Z, 0, "\x31\x0e\xa1\x05\xa9\x03\x02\x01\x02"
		"\xa5\x05\xa0\x03\x02\x01\x01");

	CHECK(R, 0, "\x30\x0c\x02\x01\x01\xa1\x07\xa2\x05\x30\x03\x02\x01\x02");
	return 0;
}
