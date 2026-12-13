/*
 * Empty parts in unions, intersections, EXCEPT, and extension additions/roots
 * (X.680 49.7, 50.5, 50.11, J.4.4; X.691 13.1). See 492-empty-parts-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <IUnion.h>
#include <RUnion.h>
#include <IOpenUnion.h>
#include <IExtEmptyAdd.h>
#include <IIsectUnion.h>
#include <IExc.h>
#include <IEmptyRoot.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
check_roundtrip(const asn_TYPE_descriptor_t *td, const void *src,
		enum asn_transfer_syntax syn) {
	uint8_t buf[256];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	void *dec = NULL;

	er = asn_encode_to_buffer(0, syn, td, src, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, syn, td, &dec, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(dec != NULL);
	assert(td->op->compare_struct(td, src, dec) == 0);
	ASN_STRUCT_FREE(*td, dec);
}

static void
check_all_codecs(const asn_TYPE_descriptor_t *td, const void *src) {
	check_roundtrip(td, src, ATS_BER);
	check_roundtrip(td, src, ATS_DER);
	check_roundtrip(td, src, ATS_BASIC_OER);
	check_roundtrip(td, src, ATS_UNALIGNED_BASIC_PER);
	check_roundtrip(td, src, ATS_ALIGNED_BASIC_PER);
	check_roundtrip(td, src, ATS_BASIC_XER);
	check_roundtrip(td, src, ATS_JER);
}

int
main(void) {
	IUnion_t iu;
	RUnion_t ru;
	IOpenUnion_t iou;
	IExtEmptyAdd_t ieea;
	IIsectUnion_t iiu;
	IExc_t iexc;
	IEmptyRoot_t ier;
	uint8_t ubuf[16];
	asn_enc_rval_t er;

	iu = 7; assert(chk(&asn_DEF_IUnion, &iu) == 0);
	iu = 5; assert(chk(&asn_DEF_IUnion, &iu) != 0);

	ru = 1.0; assert(chk(&asn_DEF_RUnion, &ru) == 0);
	ru = 3.0; assert(chk(&asn_DEF_RUnion, &ru) != 0);

	iou = 7; assert(chk(&asn_DEF_IOpenUnion, &iou) == 0);
	iou = 1; assert(chk(&asn_DEF_IOpenUnion, &iou) != 0);

	ieea = 2; assert(chk(&asn_DEF_IExtEmptyAdd, &ieea) == 0);

	/* ((1..3 ^ 5..7) | 9) must accept only 9 */
	iiu = 9; assert(chk(&asn_DEF_IIsectUnion, &iiu) == 0);
	iiu = 2; assert(chk(&asn_DEF_IIsectUnion, &iiu) != 0);
	iiu = 6; assert(chk(&asn_DEF_IIsectUnion, &iiu) != 0);
	iiu = 0; assert(chk(&asn_DEF_IIsectUnion, &iiu) != 0);

	/* (1..10) EXCEPT (2..3) must refuse 2 and 3 */
	iexc = 1; assert(chk(&asn_DEF_IExc, &iexc) == 0);
	iexc = 4; assert(chk(&asn_DEF_IExc, &iexc) == 0);
	iexc = 10; assert(chk(&asn_DEF_IExc, &iexc) == 0);
	iexc = 2; assert(chk(&asn_DEF_IExc, &iexc) != 0);
	iexc = 3; assert(chk(&asn_DEF_IExc, &iexc) != 0);
	iexc = 0; assert(chk(&asn_DEF_IExc, &iexc) != 0);
	iexc = 11; assert(chk(&asn_DEF_IExc, &iexc) != 0);

	/* INTEGER (5..2, ..., 5): UPER encoding of 5 is 80 82 80 (X.691 13.1) */
	ier = 5;
	assert(chk(&asn_DEF_IEmptyRoot, &ier) == 0);
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER,
				  &asn_DEF_IEmptyRoot, &ier,
				  ubuf, sizeof(ubuf));
	assert(er.encoded == 3);
	assert(ubuf[0] == 0x80 && ubuf[1] == 0x82 && ubuf[2] == 0x80);

	iu = 7;
	check_all_codecs(&asn_DEF_IUnion, &iu);
	iiu = 9;
	check_all_codecs(&asn_DEF_IIsectUnion, &iiu);
	ier = 5;
	check_all_codecs(&asn_DEF_IEmptyRoot, &ier);

	return 0;
}
