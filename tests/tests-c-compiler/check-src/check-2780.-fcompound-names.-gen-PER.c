/*
 * Open types whose settings are instances of parameterized types
 * (2780-open-type-instance-OK.asn1, X.683 9.2).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <asn_random_fill.h>

/* The value passes and comes back from each encoding */
static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st) {
	static const enum asn_transfer_syntax syntaxes[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_CANONICAL_XER };
	size_t i;
	for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
		unsigned char buf[512];
		void *back = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], td,
						st, buf, sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		assert(asn_decode(0, syntaxes[i], td, &back, buf, er.encoded)
			       .code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
}

int
main(void) {
	int i, seen = 0;
	for(i = 0; i < 500; i++) {
		void *st = 0;
		if(asn_random_fill(&asn_DEF_T, &st, 100)) continue;
		assert(asn_check_constraints(&asn_DEF_T, st, 0, 0) == 0);
		round_trip(&asn_DEF_T, st);
		ASN_STRUCT_FREE(asn_DEF_T, st);
		seen++;
	}
	assert(seen > 100);
	return 0;
}
