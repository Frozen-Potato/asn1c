/*
 * The id of an open type is a component of a [[ ]] extension addition group
 * of the component a that holds the open type, and the constraint reaches it
 * through a: "@a.id" (see 277-at-alt-group-id-OK.asn1; X.682 10.8, 10.9,
 * 10.14, X.680 25.14). It selects the type of the value in every syntax, as
 * "@..id" does, whether a is an alternative of a CHOICE or a component of a
 * SEQUENCE, the group comes after the open type or before it, and the path
 * has more steps.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Ch.h>
#include <ChDot.h>
#include <Sq.h>
#include <Two.h>
#include <Deep.h>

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
	asn_int_t id;

	for(id = 1; id <= 2; id++) {
		Ch_t ch;
		ChDot_t chd;
		Sq_t sq;
		Two_t two;
		Deep_t deep;

		memset(&ch, 0, sizeof(ch));
		ch.present = Ch_PR_a;
		SET_V(ch.choice.a.s.v, Ch__a__s__v, id);
		ch.choice.a.ext1 = (struct Ch__a__ext1 *)calloc(1, sizeof(*ch.choice.a.ext1));
		ch.choice.a.ext1->id = id;
		roundtrip(&asn_DEF_Ch, &ch);
		ASN_STRUCT_RESET(asn_DEF_Ch, &ch);

		memset(&chd, 0, sizeof(chd));
		chd.present = ChDot_PR_a;
		SET_V(chd.choice.a.s.v, ChDot__a__s__v, id);
		chd.choice.a.ext1 = (struct ChDot__a__ext1 *)calloc(1, sizeof(*chd.choice.a.ext1));
		chd.choice.a.ext1->id = id;
		roundtrip(&asn_DEF_ChDot, &chd);
		ASN_STRUCT_RESET(asn_DEF_ChDot, &chd);

		memset(&sq, 0, sizeof(sq));
		SET_V(sq.a.s.v, Sq__a__s__v, id);
		sq.a.ext1 = (struct Sq__a__ext1 *)calloc(1, sizeof(*sq.a.ext1));
		sq.a.ext1->id = id;
		roundtrip(&asn_DEF_Sq, &sq);
		ASN_STRUCT_RESET(asn_DEF_Sq, &sq);

		memset(&two, 0, sizeof(two));
		two.a.ext1 = (struct Two__a__ext1 *)calloc(1, sizeof(*two.a.ext1));
		two.a.ext1->id = id;
		two.a.ext2 = (struct Two__a__ext2 *)calloc(1, sizeof(*two.a.ext2));
		SET_V(two.a.ext2->s.v, Two__a__ext2__s__v, id);
		roundtrip(&asn_DEF_Two, &two);
		ASN_STRUCT_RESET(asn_DEF_Two, &two);

		memset(&deep, 0, sizeof(deep));
		deep.a.b.x = 1;
		deep.a.b.ext1 = (struct Deep__a__b__ext1 *)calloc(1, sizeof(*deep.a.b.ext1));
		deep.a.b.ext1->id = id;
		SET_V(deep.a.s.v, Deep__a__s__v, id);
		roundtrip(&asn_DEF_Deep, &deep);
		ASN_STRUCT_RESET(asn_DEF_Deep, &deep);
	}

	printf("check-277: PASS\n");
	return 0;
}
