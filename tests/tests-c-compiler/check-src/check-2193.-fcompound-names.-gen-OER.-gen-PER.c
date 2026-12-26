/*
 * asn_random_fill() leaves out an OPTIONAL extension addition also in front
 * of a present one, but a mandatory one only where the version of the value
 * ends (X.680 25.15; KNOWN-ISSUES row 764).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <Seq.h>
#include <Unordered.h>

int
main(void) {
	int b_left_out = 0;
	int set_b_left_out = 0;
	int i;

	for(i = 0; i < 4000; i++) {
		Seq_t *s = 0;
		Unordered_t *u = 0;

		assert(!asn_random_fill(&asn_DEF_Seq, (void **)&s, 100));
		if(s->d || s->ext1) assert(s->c);
		if(s->g) assert(s->c && s->ext1);
		if(s->c && !s->b) b_left_out++;
		ASN_STRUCT_FREE(asn_DEF_Seq, s);

		assert(!asn_random_fill(&asn_DEF_Unordered, (void **)&u, 100));
		if(u->c && !u->b) set_b_left_out++;
		ASN_STRUCT_FREE(asn_DEF_Unordered, u);
	}
	assert(b_left_out && set_b_left_out);
	return 0;
}
