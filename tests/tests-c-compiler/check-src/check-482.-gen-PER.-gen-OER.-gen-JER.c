/*
 * Verify inline constructed values and CHOICE values as ActualParameters
 * (X.683 9.5-9.6) generate working DEFAULTs and ValueSet constraints.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <TSeq.h>
#include <TSet.h>
#include <TSeqOf.h>
#include <TCh1.h>
#include <TCh2.h>
#include <TBits.h>
#include <TOid.h>
#include <TNest.h>
#include <TVS.h>
#include <TReal.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[256];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *src, void **dst) {
	static const enum asn_transfer_syntax syns[] = {
		ATS_DER,
		ATS_UNALIGNED_BASIC_PER,
		ATS_ALIGNED_BASIC_PER,
		ATS_BASIC_OER,
		ATS_BASIC_XER,
		ATS_JER
	};
	size_t i;

	assert(chk(td, src) == 0);
	for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
		uint8_t buf[256];
		asn_enc_rval_t er = asn_encode_to_buffer(0, syns[i], td, src, buf, sizeof(buf));
		asn_dec_rval_t dr;
		void *out = NULL;
		assert(er.encoded > 0);
		dr = asn_decode(0, syns[i], td, &out, buf, (size_t)er.encoded);
		assert(dr.code == RC_OK);
		assert(out != NULL);
		if(i == 0 && dst) {
			*dst = out;
		} else {
			ASN_STRUCT_FREE(*td, out);
		}
	}
}

int
main(void) {
	TSeq_t tseq;
	TSet_t tset;
	TSeqOf_t tseqof;
	TCh1_t tch1;
	TCh2_t tch2;
	TBits_t tbits;
	TOid_t toid;
	TNest_t tnest;
	TReal_t treal;
	TVS_t tvs;

	/* DEFAULTs are omitted on DER/PER/OER and filled/checked cleanly */
	memset(&tseq, 0, sizeof(tseq));
	roundtrip(&asn_DEF_TSeq, &tseq, NULL);

	memset(&tset, 0, sizeof(tset));
	roundtrip(&asn_DEF_TSet, &tset, NULL);

	memset(&tseqof, 0, sizeof(tseqof));
	roundtrip(&asn_DEF_TSeqOf, &tseqof, NULL);

	memset(&tch1, 0, sizeof(tch1));
	roundtrip(&asn_DEF_TCh1, &tch1, NULL);

	memset(&tch2, 0, sizeof(tch2));
	roundtrip(&asn_DEF_TCh2, &tch2, NULL);

	memset(&tbits, 0, sizeof(tbits));
	roundtrip(&asn_DEF_TBits, &tbits, NULL);

	memset(&toid, 0, sizeof(toid));
	roundtrip(&asn_DEF_TOid, &toid, NULL);

	memset(&tnest, 0, sizeof(tnest));
	roundtrip(&asn_DEF_TNest, &tnest, NULL);

	memset(&treal, 0, sizeof(treal));
	roundtrip(&asn_DEF_TReal, &treal, NULL);

	/* ValueSet { 1 | 2 } is still a ValueSet */
	tvs = 1;
	assert(chk(&asn_DEF_TVS, &tvs) == 0);
	tvs = 2;
	assert(chk(&asn_DEF_TVS, &tvs) == 0);
	tvs = 3;
	assert(chk(&asn_DEF_TVS, &tvs) != 0);

	return 0;
}
