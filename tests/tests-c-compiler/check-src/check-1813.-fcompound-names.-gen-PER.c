/*
 * The SET decoder of UPER and APER sets open types aside until the member
 * that selects their types is in, and kept that list when decoding failed in
 * the extension additions' bitmap: a leak per such message. LeakSanitizer
 * (the test is built with it where the compiler has it) reports it.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <S.h>

static enum asn_dec_rval_code_e
decode(enum asn_transfer_syntax syntax, const uint8_t *buf, size_t size) {
	void *st = 0;
	uint8_t *exact = (uint8_t *)malloc(size ? size : 1);
	asn_dec_rval_t rv;
	assert(exact);
	memcpy(exact, buf, size);
	rv = asn_decode(0, syntax, &asn_DEF_S, &st, exact, size);
	free(exact);
	ASN_STRUCT_FREE(asn_DEF_S, st);
	return rv.code;
}

static void
check(enum asn_transfer_syntax syntax) {
	S_t s;
	BOOLEAN_t e = 1;
	uint8_t good[32], bad[32];
	asn_enc_rval_t er;
	size_t n, at;
	unsigned v;

	memset(&s, 0, sizeof(s));
	s.id = 1;
	s.v.present = S__v_PR_BOOLEAN;
	s.v.choice.BOOLEAN = 1;
	s.e = &e;
	ASN_SET_MKPRESENT((char *)&s._presence_map, S_PR_id);
	ASN_SET_MKPRESENT((char *)&s._presence_map, S_PR_v);
	ASN_SET_MKPRESENT((char *)&s._presence_map, S_PR_e);
	er = asn_encode_to_buffer(0, syntax, &asn_DEF_S, &s, good, sizeof(good));
	assert(er.encoded > 3 && (size_t)er.encoded <= sizeof(good));
	n = (size_t)er.encoded;

	assert(decode(syntax, good, n) == RC_OK);
	for(at = 0; at < n; at++) {
		assert(decode(syntax, good, at) != RC_OK);
		for(v = 0; v < 256; v++) {
			memcpy(bad, good, n);
			bad[at] = (uint8_t)v;
			(void)decode(syntax, bad, n);
		}
	}
}

int
main(void) {
	check(ATS_UNALIGNED_BASIC_PER);
	check(ATS_ALIGNED_BASIC_PER);
	printf("OK\n");
	return 0;
}
