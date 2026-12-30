/*
 * Random filling makes every alternative of a CHOICE in which an open type
 * takes its id through the CHOICE (see 2622-outer-choice-id-filled-OK.asn1),
 * with matching ids (X.682 10.10 a).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <A.h>
#include <C.h>

int
main() {
	unsigned seen = 0;
	int i;
	for(i = 0; i < 300; i++) {
		C_t *c = 0;
		A_t *a = 0;
		asn_encode_to_new_buffer_result_t r;
		void *back = 0;
		asn_dec_rval_t rv;

		assert(!asn_random_fill(&asn_DEF_C, (void **)&c, 200));
		assert(!asn_check_constraints(&asn_DEF_C, c, 0, 0));
		seen |= 1u << c->present;
		ASN_STRUCT_FREE(asn_DEF_C, c);

		assert(!asn_random_fill(&asn_DEF_A, (void **)&a, 400));
		assert(!asn_check_constraints(&asn_DEF_A, a, 0, 0));
		r = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER,
					     &asn_DEF_A, a);
		assert(r.buffer);
		rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_A, &back,
				r.buffer, (size_t)r.result.encoded);
		assert(rv.code == RC_OK);
		assert(!asn_DEF_A.op->compare_struct(&asn_DEF_A, a, back));
		free(r.buffer);
		ASN_STRUCT_FREE(asn_DEF_A, a);
		ASN_STRUCT_FREE(asn_DEF_A, back);
	}
	/* one, lst, opt, ch and two */
	assert(seen == (2 | 4 | 8 | 16 | 32));
	return 0;
}
