/*
 * Two components of one value field of a parameterized object set
 * (2782-value-field-components-OK.asn1, X.682 10.19).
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
	int a, b, c;
	for(a = 3; a < 7; a++) {
		for(b = 0; b < 8; b++) {
			for(c = 0; c < 8; c++) {
				T_t t;
				int v = a == 4 ? 2 : a == 5 ? 6 : -1;
				memset(&t, 0, sizeof(t));
				t.a = a;
				t.b = b;
				t.c = c;
				assert(!asn_check_constraints(&asn_DEF_T, &t,
							      0, 0)
				       == (b == v && c == v));
				if(b == v && c == v)
					round_trip(&asn_DEF_T, &t);
			}
		}
	}
	return 0;
}
