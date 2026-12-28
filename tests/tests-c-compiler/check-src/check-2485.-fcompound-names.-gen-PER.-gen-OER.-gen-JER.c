/*
 * 2485: several lists in the objects of one set, the element of each a class
 * field whose type is written in the class (X.681 14.1): every alternative
 * goes round in all encodings.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <asn_random_fill.h>
#include <T.h>

static void
round_trip(const T_t *t, enum asn_transfer_syntax syntax) {
	static unsigned char buf[65536], again[65536];
	T_t *back = 0;
	asn_enc_rval_t er, er2;
	asn_dec_rval_t dr;

	er = asn_encode_to_buffer(0, syntax, &asn_DEF_T, t, buf, sizeof(buf));
	if(!(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(buf))) { fprintf(stderr, "syntax %d alt %d ret %d\n", syntax, t->value.present, (int)er.encoded); asn_fprint(stderr, &asn_DEF_T, t); }
	assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(buf));
	dr = asn_decode(0, syntax, &asn_DEF_T, (void **)&back, buf, er.encoded);
	assert(dr.code == RC_OK);
	er2 = asn_encode_to_buffer(0, syntax, &asn_DEF_T, back, again,
		sizeof(again));
	assert(er2.encoded == er.encoded && !memcmp(buf, again, er.encoded));
	ASN_STRUCT_FREE(asn_DEF_T, back);
}

int
main(void) {
	static const enum asn_transfer_syntax syntaxes[] = {
		ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_XER, ATS_JER };
	int seen[16] = { 0 };
	int i, k;

	for(i = 0; i < 4000; i++) {
		T_t *t = 0;
		if(asn_random_fill(&asn_DEF_T, (void **)&t, 64) == 0
		&& asn_check_constraints(&asn_DEF_T, t, 0, 0) == 0) {
			seen[t->value.present]++;
			for(k = 0; k < 6; k++) round_trip(t, syntaxes[k]);
		}
		ASN_STRUCT_FREE(asn_DEF_T, t);
	}
	/* one alternative for each of the six types */
	for(k = 1; k <= 6; k++) assert(seen[k]);
	return 0;
}
