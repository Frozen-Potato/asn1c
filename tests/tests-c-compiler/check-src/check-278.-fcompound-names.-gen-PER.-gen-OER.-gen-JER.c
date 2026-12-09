/*
 * Ids of different object sets in one SEQUENCE or SET: each id is checked
 * against the set of its own table constraint (see 278-two-id-sets-OK.asn1;
 * X.682 10.3-10.6, X.681 12.8, 12.9), an open type is selected through the
 * set its constraint names, and every value round-trips in every syntax.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Two.h>
#include <TwoSet.h>
#include <TwoOpt.h>
#include <Mixed.h>
#include <MixedRev.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_CANONICAL_OER, ATS_JER
};
#define NSYN (sizeof(syntaxes) / sizeof(syntaxes[0]))

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

/* the value encodes and decodes to an equal value in every syntax */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;
	assert(check(td, st) == 0);
	for(i = 0; i < NSYN; i++) {
		void *back = 0;
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syntaxes[i], td, st);
		asn_dec_rval_t rv;
		assert(r.buffer);
		rv = asn_decode(0, syntaxes[i], td, &back, r.buffer,
		                (size_t)r.result.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/* the open type `v` holds a BOOLEAN for id 1, an INTEGER for id 2 */
#define SET_V(v, PFX, id)                                                  \
	do {                                                                   \
		if((id) == 1) {                                                    \
			(v).present = PFX##_PR_BOOLEAN;                                \
			(v).choice.BOOLEAN = 1;                                        \
		} else {                                                           \
			(v).present = PFX##_PR_INTEGER_0_255_;                         \
			(v).choice.INTEGER_0_255_ = 77;                                \
		}                                                                  \
	} while(0)

int
main(void) {
	asn_int_t a, b;

	/* S1 has the ids 1 and 2, S2 has 5 and 6 */
	for(a = 0; a <= 7; a++) {
		for(b = 0; b <= 7; b++) {
			int ok1 = (a == 1 || a == 2);
			int ok2 = (b == 5 || b == 6);
			Two_t two;
			TwoSet_t set;
			TwoOpt_t opt;
			asn_int_t oa = a;

			memset(&two, 0, sizeof(two));
			two.a = a;
			two.b = b;
			assert((check(&asn_DEF_Two, &two) == 0) == (ok1 && ok2));
			if(ok1 && ok2) roundtrip(&asn_DEF_Two, &two);

			memset(&set, 0, sizeof(set));
			set.a = a;
			set.b = b;
			assert((check(&asn_DEF_TwoSet, &set) == 0) == (ok1 && ok2));
			if(ok1 && ok2) roundtrip(&asn_DEF_TwoSet, &set);

			/* c has an extensible set: any id; a is optional */
			memset(&opt, 0, sizeof(opt));
			opt.a = &oa;
			opt.b = b;
			opt.c = a + 100;
			assert((check(&asn_DEF_TwoOpt, &opt) == 0) == (ok1 && ok2));
			if(ok1 && ok2) roundtrip(&asn_DEF_TwoOpt, &opt);
			opt.a = 0;
			assert((check(&asn_DEF_TwoOpt, &opt) == 0) == ok2);
			if(ok2) roundtrip(&asn_DEF_TwoOpt, &opt);
		}
	}

	/* a is in S2, code is in S1 and selects v */
	for(a = 4; a <= 7; a++) {
		asn_int_t code;
		for(code = 0; code <= 3; code++) {
			int ok = (a == 5 || a == 6) && (code == 1 || code == 2);
			Mixed_t m;
			MixedRev_t r;

			memset(&m, 0, sizeof(m));
			m.a = a;
			m.code = code;
			SET_V(m.v, Mixed__v, code);
			assert((check(&asn_DEF_Mixed, &m) == 0) == ok);
			if(ok) roundtrip(&asn_DEF_Mixed, &m);

			memset(&r, 0, sizeof(r));
			r.a = a;
			r.code = code;
			SET_V(r.v, MixedRev__v, code);
			assert((check(&asn_DEF_MixedRev, &r) == 0) == ok);
			if(ok) roundtrip(&asn_DEF_MixedRev, &r);
		}
	}

	printf("check-278 done\n");
	return 0;
}
