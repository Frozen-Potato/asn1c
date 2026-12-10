/*
 * An extensible object set next to a closed one in one SEQUENCE, with
 * -fopen-type-unknown (see 288-two-open-type-sets-OK.asn1): an id that the
 * extensible set E1 does not know keeps its open type as received (X.681
 * 12.9, 14.10) while the open type of the closed set S2 is still selected
 * through S2 (X.681 12.8: an id it does not know is refused). The id after
 * and before its open type; a known id works as before in every syntax.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <TwoExt.h>
#include <TwoExtRev.h>
#include <Two.h>

static uint8_t ab[] = "ab";

static const enum asn_transfer_syntax syn[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_UNALIGNED_BASIC_PER,
	ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER, ATS_JER
};

static uint8_t *
der(const asn_TYPE_descriptor_t *td, const void *st, size_t *len) {
	asn_encode_to_new_buffer_result_t r =
	    asn_encode_to_new_buffer(0, ATS_DER, td, st);
	assert(r.buffer && r.result.encoded > 0);
	*len = (size_t)r.result.encoded;
	return r.buffer;
}

/* the offset of the first two-byte tag and length `t`, `l` in buf */
static size_t
find(const uint8_t *buf, size_t len, uint8_t t, uint8_t l) {
	size_t i;
	for(i = 0; i + 2 < len; i++)
		if(buf[i] == t && buf[i + 1] == l) return i;
	assert(!"not found");
	return 0;
}

int
main(void) {
	TwoExt_t ext, *eb = 0;
	TwoExtRev_t rev, *rb = 0;
	uint8_t *buf, *again;
	size_t len, alen, i, k;
	asn_dec_rval_t rv;
	char err[200];
	size_t errlen = sizeof(err);

	memset(&ext, 0, sizeof(ext));
	ext.c1 = 1;
	ext.v1.present = TwoExt__v1_PR_BOOLEAN;
	ext.v1.choice.BOOLEAN = 1;
	ext.c2 = 6;
	ext.v2.present = TwoExt__v2_PR_UTF8String;
	ext.v2.choice.UTF8String.buf = ab;
	ext.v2.choice.UTF8String.size = 2;

	memset(&rev, 0, sizeof(rev));
	rev.c1 = 1;
	rev.v1.present = TwoExtRev__v1_PR_BOOLEAN;
	rev.v1.choice.BOOLEAN = 1;
	rev.c2 = 6;
	rev.v2.present = TwoExtRev__v2_PR_UTF8String;
	rev.v2.choice.UTF8String.buf = ab;
	rev.v2.choice.UTF8String.size = 2;

	/* known ids: every syntax */
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		asn_encode_to_new_buffer_result_t r =
		    asn_encode_to_new_buffer(0, syn[i], &asn_DEF_TwoExt, &ext);
		assert(r.buffer);
		rv = asn_decode(0, syn[i], &asn_DEF_TwoExt, (void **)&eb, r.buffer,
		                (size_t)r.result.encoded);
		assert(rv.code == RC_OK);
		assert(eb->v1.present == TwoExt__v1_PR_BOOLEAN);
		assert(eb->v2.present == TwoExt__v2_PR_UTF8String);
		assert(asn_DEF_TwoExt.op->compare_struct(&asn_DEF_TwoExt, &ext, eb)
		       == 0);
		ASN_STRUCT_FREE(asn_DEF_TwoExt, eb);
		eb = 0;
		free(r.buffer);
	}

	/* c1 = 9 is unknown to E1: v1 is kept as received */
	buf = der(&asn_DEF_TwoExt, &ext, &len);
	k = find(buf, len, 0x80, 0x01);
	buf[k + 2] = 9;
	rv = asn_decode(0, ATS_BER, &asn_DEF_TwoExt, (void **)&eb, buf, len);
	assert(rv.code == RC_OK);
	assert(eb->c1 == 9 && eb->c2 == 6);
	assert(eb->v1.present == TwoExt__v1_PR_unknown);
	assert(eb->v2.present == TwoExt__v2_PR_UTF8String);
	assert(eb->v2.choice.UTF8String.size == 2
	       && memcmp(eb->v2.choice.UTF8String.buf, "ab", 2) == 0);
	assert(asn_check_constraints(&asn_DEF_TwoExt, eb, err, &errlen) == 0);
	again = der(&asn_DEF_TwoExt, eb, &alen);
	assert(alen == len && memcmp(again, buf, len) == 0);
	free(again);
	ASN_STRUCT_FREE(asn_DEF_TwoExt, eb);
	eb = 0;

	/* c2 = 9 is unknown to the closed set S2: refused */
	buf[k + 2] = 1;
	k = find(buf, len, 0x82, 0x01);
	buf[k + 2] = 9;
	rv = asn_decode(0, ATS_BER, &asn_DEF_TwoExt, (void **)&eb, buf, len);
	assert(rv.code != RC_OK);
	if(eb) ASN_STRUCT_FREE(asn_DEF_TwoExt, eb);
	eb = 0;
	free(buf);

	/* the same with the open types before the ids */
	buf = der(&asn_DEF_TwoExtRev, &rev, &len);
	k = find(buf, len, 0x83, 0x01);
	buf[k + 2] = 9;
	rv = asn_decode(0, ATS_BER, &asn_DEF_TwoExtRev, (void **)&rb, buf, len);
	assert(rv.code == RC_OK);
	assert(rb->c1 == 9 && rb->c2 == 6);
	assert(rb->v1.present == TwoExtRev__v1_PR_unknown);
	assert(rb->v2.present == TwoExtRev__v2_PR_UTF8String);
	again = der(&asn_DEF_TwoExtRev, rb, &alen);
	assert(alen == len && memcmp(again, buf, len) == 0);
	free(again);
	ASN_STRUCT_FREE(asn_DEF_TwoExtRev, rb);
	rb = 0;
	buf[k + 2] = 1;
	k = find(buf, len, 0x81, 0x01);
	buf[k + 2] = 9;
	rv = asn_decode(0, ATS_BER, &asn_DEF_TwoExtRev, (void **)&rb, buf, len);
	assert(rv.code != RC_OK);
	if(rb) ASN_STRUCT_FREE(asn_DEF_TwoExtRev, rb);
	free(buf);

	printf("check-288 done\n");
	return 0;
}
