/*
 * The id of an open type is a component typed by a defined type that is a
 * class field with a table constraint (Top ::= CL.&id ({S})): it selects the
 * type of the value as a component written CL.&id does (see
 * 279-defined-type-id-OK.asn1; X.682 10.3-10.6, 10.12) and is checked against
 * the set. Every value round-trips in every syntax.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <ViaTop.h>
#include <ViaTopRev.h>
#include <ViaTopSet.h>
#include <ViaAlias.h>
#include <ViaTopOpt.h>
#include <ViaCh.h>
#include <ViaAt.h>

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

	/* the set has the ids 1 and 2 */
	for(id = 0; id <= 3; id++) {
		int ok = (id == 1 || id == 2);
		ViaTop_t t;
		ViaTopRev_t rev;
		ViaTopSet_t set;
		ViaAlias_t al;
		ViaTopOpt_t opt;
		ViaCh_t ch;
		ViaAt_t at;

		memset(&t, 0, sizeof(t));
		t.code = id;
		SET_V(t.v, ViaTop__v, id);
		assert((check(&asn_DEF_ViaTop, &t) == 0) == ok);
		if(ok) roundtrip(&asn_DEF_ViaTop, &t);

		memset(&rev, 0, sizeof(rev));
		rev.code = id;
		SET_V(rev.v, ViaTopRev__v, id);
		assert((check(&asn_DEF_ViaTopRev, &rev) == 0) == ok);
		if(ok) roundtrip(&asn_DEF_ViaTopRev, &rev);

		memset(&set, 0, sizeof(set));
		set.code = id;
		SET_V(set.v, ViaTopSet__v, id);
		assert((check(&asn_DEF_ViaTopSet, &set) == 0) == ok);
		if(ok) roundtrip(&asn_DEF_ViaTopSet, &set);

		memset(&al, 0, sizeof(al));
		al.code = id;
		SET_V(al.v, ViaAlias__v, id);
		assert((check(&asn_DEF_ViaAlias, &al) == 0) == ok);
		if(ok) roundtrip(&asn_DEF_ViaAlias, &al);

		memset(&opt, 0, sizeof(opt));
		assert(check(&asn_DEF_ViaTopOpt, &opt) == 0);
		roundtrip(&asn_DEF_ViaTopOpt, &opt);
		{
			Top_t c = id;
			opt.code = &c;
			opt.v = (struct ViaTopOpt__v *)calloc(1, sizeof(*opt.v));
			SET_V(*opt.v, ViaTopOpt__v, id);
			assert((check(&asn_DEF_ViaTopOpt, &opt) == 0) == ok);
			if(ok) roundtrip(&asn_DEF_ViaTopOpt, &opt);
			opt.code = 0;
			ASN_STRUCT_RESET(asn_DEF_ViaTopOpt, &opt);
		}

		memset(&ch, 0, sizeof(ch));
		ch.present = ViaCh_PR_a;
		ch.choice.a.code = id;
		SET_V(ch.choice.a.v, ViaCh__a__v, id);
		assert((check(&asn_DEF_ViaCh, &ch) == 0) == ok);
		if(ok) roundtrip(&asn_DEF_ViaCh, &ch);
		memset(&ch, 0, sizeof(ch));
		ch.present = ViaCh_PR_b;
		ch.choice.b = id;
		assert((check(&asn_DEF_ViaCh, &ch) == 0) == ok);
		if(ok) roundtrip(&asn_DEF_ViaCh, &ch);

		memset(&at, 0, sizeof(at));
		at.a.code = id;
		SET_V(at.v, ViaAt__v, id);
		assert((check(&asn_DEF_ViaAt, &at) == 0) == ok);
		if(ok) roundtrip(&asn_DEF_ViaAt, &at);
	}

	printf("check-279 done\n");
	return 0;
}
