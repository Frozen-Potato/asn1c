/*
 * A decoder of an older version of an extensible SEQUENCE or SET skips every
 * extension addition it does not know, not only the first one (X.691 19.7:
 * one bit of the bit-map for each addition of the sender's version; 19.9:
 * each present addition is an open type field). The value of the newer
 * version (three additions, one of them a [[ ]] group) is encoded in APER,
 * UPER and OER and decoded as the older version: all the bytes are consumed
 * and the root component is equal. See 243-extension-additions-skip-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <V1.h>
#include <W1.h>
#include <V2.h>
#include <S1.h>
#include <S2.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER
};
#define	NSYNTAXES	(sizeof(syntaxes) / sizeof(syntaxes[0]))

/* Encode st (of td) and decode it as the older version old_td. */
static void *
cross(const asn_TYPE_descriptor_t *td, const void *st,
      const asn_TYPE_descriptor_t *old_td, enum asn_transfer_syntax ats,
      int want_ok) {
	uint8_t buf[256];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, st, buf, sizeof(buf));
	void *back = 0;
	asn_dec_rval_t dr;

	assert(er.encoded > 0);
	dr = asn_decode(0, ats, old_td, &back, buf, (size_t)er.encoded);
	if(!want_ok) {
		return back;
	}
	if(dr.code != RC_OK || dr.consumed != (size_t)er.encoded) {
		fprintf(stderr, "%s as %s, syntax %d: code %d consumed %d of %d\n",
			td->name, old_td->name, (int)ats, (int)dr.code,
			(int)dr.consumed, (int)er.encoded);
		exit(EXIT_FAILURE);
	}
	return back;
}

static void
fill_v2(V2_t *v, asn_int_t a) {
	memset(v, 0, sizeof(*v));
	v->a = a;
	v->b = calloc(1, sizeof(*v->b));
	v->c = calloc(1, sizeof(*v->c));
	v->ext1 = calloc(1, sizeof(*v->ext1));
	assert(v->b && v->c && v->ext1);
	*v->b = 1;
	assert(OCTET_STRING_fromBuf(v->c, "abcdef", 6) == 0);
	v->ext1->d = 123456;
	v->ext1->e = 1;
}

static void
fill_s2(S2_t *v, asn_int_t a) {
	memset(v, 0, sizeof(*v));
	v->a = a;
	v->b = calloc(1, sizeof(*v->b));
	v->c = calloc(1, sizeof(*v->c));
	v->ext1 = calloc(1, sizeof(*v->ext1));
	assert(v->b && v->c && v->ext1);
	*v->b = 1;
	assert(OCTET_STRING_fromBuf(v->c, "abcdef", 6) == 0);
	v->ext1->d = 123456;
	v->ext1->e = 1;
}

int
main(void) {
	static const asn_int_t avals[] = { 0, 5, -1, 1000, 70000 };
	size_t i, k;

	for(k = 0; k < sizeof(avals) / sizeof(avals[0]); k++) {
		for(i = 0; i < NSYNTAXES; i++) {
			V2_t v2;
			S2_t s2;
			V1_t *v1;
			W1_t *w1;
			S1_t *s1;

			fill_v2(&v2, avals[k]);
			v1 = (V1_t *)cross(&asn_DEF_V2, &v2, &asn_DEF_V1,
					   syntaxes[i], 1);
			assert(v1->a == avals[k]);
			ASN_STRUCT_FREE(asn_DEF_V1, v1);

			w1 = (W1_t *)cross(&asn_DEF_V2, &v2, &asn_DEF_W1,
					   syntaxes[i], 1);
			assert(w1->a == avals[k]);
			if(!w1->b || !*w1->b) {
				fprintf(stderr, "W1.b lost, syntax %d\n", (int)syntaxes[i]);
				exit(EXIT_FAILURE);
			}
			ASN_STRUCT_FREE(asn_DEF_W1, w1);
			ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_V2, &v2);

			fill_s2(&s2, avals[k]);
			s1 = (S1_t *)cross(&asn_DEF_S2, &s2, &asn_DEF_S1,
					   syntaxes[i], 1);
			assert(s1->a == avals[k]);
			ASN_STRUCT_FREE(asn_DEF_S1, s1);
			ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_S2, &s2);
		}
	}
	printf("PASS: extension additions unknown to the decoder are all skipped\n");
	return 0;
}
