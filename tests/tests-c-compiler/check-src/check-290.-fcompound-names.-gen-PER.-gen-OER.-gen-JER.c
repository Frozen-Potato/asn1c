/*
 * Information object sets defined by set arithmetic (see
 * 290-object-set-arithmetic-OK.asn1; X.681 12.3, X.680 50.2, 50.9, X.681
 * 12.5): a table constraint accepts the ids that the computed set has and
 * no others, an extensible result accepts any id, and a value of the
 * accepted ids round-trips in every syntax.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <TI.h>
#include <TE.h>
#include <TU.h>
#include <TN.h>
#include <TP.h>
#include <TR.h>
#include <TQ.h>
#include <TH.h>
#include <TT.h>
#include <TK.h>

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

/* the id is one of the n ids in the list */
static int
in(asn_int_t id, const asn_int_t *list, size_t n) {
	size_t i;
	for(i = 0; i < n; i++)
		if(list[i] == id) return 1;
	return 0;
}

#define IDS(a) a, sizeof(a) / sizeof(a[0])

#define CHECK_ID(T, ids, any)                                           \
	do {                                                                   \
		asn_int_t id;                                                      \
		for(id = 0; id <= 22; id++) {                                      \
			T##_t t;                                                       \
			int ok = (any) || in(id, IDS(ids));                              \
			memset(&t, 0, sizeof(t));                                      \
			t.id = id;                                                     \
			assert((check(&asn_DEF_##T, &t) == 0) == ok);                  \
			if(ok) roundtrip(&asn_DEF_##T, &t);                            \
		}                                                                  \
	} while(0)

int
main(void) {
	asn_int_t id;
	static const asn_int_t si[] = { 2 };
	static const asn_int_t se[] = { 1, 3 };
	static const asn_int_t su[] = { 1, 2, 3, 4, 5, 9, 20 };
	static const asn_int_t sn[] = { 1, 3, 4 };
	static const asn_int_t sp[] = { 2, 4 };
	static const asn_int_t sr[] = { 1, 3 };

	CHECK_ID(TI, si, 0);
	CHECK_ID(TU, su, 0);
	CHECK_ID(TP, sp, 0);
	CHECK_ID(TR, sr, 0);
	/* the extensible results refuse nothing */
	CHECK_ID(TQ, si, 1);
	CHECK_ID(TH, si, 1);
	CHECK_ID(TT, si, 1);
	CHECK_ID(TK, si, 1);

	/* the open type is selected through the computed set: every id of
	 * SE and SN has a BOOLEAN */
	for(id = 0; id <= 6; id++) {
		TE_t e;
		TN_t n;
		int oke = in(id, IDS(se));
		int okn = in(id, IDS(sn));

		memset(&e, 0, sizeof(e));
		e.id = id;
		e.v.present = TE__v_PR_BOOLEAN;
		e.v.choice.BOOLEAN = 1;
		assert((check(&asn_DEF_TE, &e) == 0) == oke);
		if(oke) roundtrip(&asn_DEF_TE, &e);

		memset(&n, 0, sizeof(n));
		n.id = id;
		n.v.present = TN__v_PR_BOOLEAN;
		n.v.choice.BOOLEAN = 1;
		assert((check(&asn_DEF_TN, &n) == 0) == okn);
		if(okn) roundtrip(&asn_DEF_TN, &n);
	}

	printf("check-290 done\n");
	return 0;
}
