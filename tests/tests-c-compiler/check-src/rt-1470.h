/*
 * Random values of a type through every codec (DER, UPER, APER, OER, XER,
 * JER): the decoded value must print as the original (canonical XER) and
 * satisfy the constraints. Returns the number of values that round-tripped.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <asn_random_fill.h>

static int
rt_values(asn_TYPE_descriptor_t *td, int seeds) {
	static char buf[1 << 15], x1[1 << 15], x2[1 << 15];
	static const struct {
		enum asn_transfer_syntax enc, dec;
	} cs[] = {
		{ ATS_DER, ATS_BER },
		{ ATS_UNALIGNED_CANONICAL_PER, ATS_UNALIGNED_CANONICAL_PER },
		{ ATS_ALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER },
		{ ATS_CANONICAL_OER, ATS_CANONICAL_OER },
		{ ATS_CANONICAL_XER, ATS_CANONICAL_XER },
		{ ATS_JER, ATS_JER }
	};
	int seed, c, done = 0;

	for(seed = 0; seed < seeds; seed++) {
		void *st = NULL;
		asn_enc_rval_t er;

		srand((unsigned)seed);
		if(asn_random_fill(td, &st, 6) != 0
		   || asn_check_constraints(td, st, NULL, NULL) != 0) {
			if(st) ASN_STRUCT_FREE(*td, st);
			continue;
		}
		er = asn_encode_to_buffer(NULL, ATS_CANONICAL_XER, td, st, x1,
					  sizeof(x1) - 1);
		assert(er.encoded > 0);
		x1[er.encoded] = '\0';
		for(c = 0; c < 6; c++) {
			void *back = NULL;
			asn_dec_rval_t rv;
			er = asn_encode_to_buffer(NULL, cs[c].enc, td, st, buf,
						  sizeof(buf));
			assert(er.encoded > 0);
			rv = asn_decode(NULL, cs[c].dec, td, &back, buf,
					(size_t)er.encoded);
			assert(rv.code == RC_OK);
			assert(asn_check_constraints(td, back, NULL, NULL) == 0);
			er = asn_encode_to_buffer(NULL, ATS_CANONICAL_XER, td,
						  back, x2, sizeof(x2) - 1);
			assert(er.encoded > 0);
			x2[er.encoded] = '\0';
			assert(strcmp(x1, x2) == 0);
			ASN_STRUCT_FREE(*td, back);
		}
		ASN_STRUCT_FREE(*td, st);
		done++;
	}
	return done;
}
