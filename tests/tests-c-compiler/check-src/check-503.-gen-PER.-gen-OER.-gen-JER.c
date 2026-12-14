/*
 * Unparenthesized SIZE in SEQUENCE OF / SET OF (X.680 49.5, 51.5).
 * See 503-seqof-unparen-size-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <LUnparen.h>
#include <LParen.h>
#include <TUnparen.h>
#include <TParen.h>
#include <WUnparen.h>
#include <WParen.h>
#include <STUnparen.h>

static void
check_roundtrip(const asn_TYPE_descriptor_t *td, const void *sptr,
		enum asn_transfer_syntax syntax) {
	uint8_t buf[256];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	void *dec = NULL;

	er = asn_encode_to_buffer(0, syntax, td, sptr, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, syntax, td, &dec, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(dec != NULL);
	assert(asn_check_constraints(td, dec, 0, 0) == 0);
	ASN_STRUCT_FREE(*td, dec);
}

int
main(void) {
	asn_int_t v1 = 1, v2 = 2, v5 = 5;
	TUnparen_t tu;
	TParen_t tp;
	WUnparen_t wu;
	STUnparen_t stu;
	uint8_t bu[128], bp[128];
	asn_enc_rval_t eru, erp;

	memset(&tu, 0, sizeof(tu));
	memset(&tp, 0, sizeof(tp));
	{
		asn_int_t *arr[] = { &v1, &v2 };
		assert(ASN_SEQUENCE_ADD(&tu.list, arr[0]) == 0);
		assert(ASN_SEQUENCE_ADD(&tu.list, arr[1]) == 0);
		assert(ASN_SEQUENCE_ADD(&tp.list, arr[0]) == 0);
		assert(ASN_SEQUENCE_ADD(&tp.list, arr[1]) == 0);
	}
	assert(asn_check_constraints(&asn_DEF_TUnparen, &tu, 0, 0) == 0);
	assert(asn_check_constraints(&asn_DEF_TParen, &tp, 0, 0) == 0);

	/* Identical UPER, OER, JER encodings for both forms */
	eru = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_TUnparen, &tu, bu, sizeof(bu));
	erp = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_TParen, &tp, bp, sizeof(bp));
	assert(eru.encoded > 0 && eru.encoded == erp.encoded);
	assert(memcmp(bu, bp, (size_t)eru.encoded) == 0);

	check_roundtrip(&asn_DEF_TUnparen, &tu, ATS_UNALIGNED_BASIC_PER);
	check_roundtrip(&asn_DEF_TUnparen, &tu, ATS_BASIC_OER);
	check_roundtrip(&asn_DEF_TUnparen, &tu, ATS_JER);

	/* Wrong size rejected */
	assert(ASN_SEQUENCE_ADD(&tu.list, &v1) == 0);
	assert(asn_check_constraints(&asn_DEF_TUnparen, &tu, 0, 0) != 0);

	/* WUnparen: element value constraint */
	memset(&wu, 0, sizeof(wu));
	assert(ASN_SEQUENCE_ADD(&wu.list, &v2) == 0);
	assert(asn_check_constraints(&asn_DEF_WUnparen, &wu, 0, 0) == 0);
	assert(ASN_SEQUENCE_ADD(&wu.list, &v5) == 0);
	assert(asn_check_constraints(&asn_DEF_WUnparen, &wu, 0, 0) != 0);

	/* STUnparen: SET SIZE (1..4) OF INTEGER further constrained to SIZE (2) */
	memset(&stu, 0, sizeof(stu));
	assert(ASN_SET_ADD(&stu.list, &v1) == 0);
	assert(ASN_SET_ADD(&stu.list, &v2) == 0);
	assert(asn_check_constraints(&asn_DEF_STUnparen, &stu, 0, 0) == 0);
	check_roundtrip(&asn_DEF_STUnparen, &stu, ATS_UNALIGNED_BASIC_PER);

	tu.list.count = 0;
	tp.list.count = 0;
	wu.list.count = 0;
	stu.list.count = 0;
	ASN_STRUCT_RESET(asn_DEF_TUnparen, &tu);
	ASN_STRUCT_RESET(asn_DEF_TParen, &tp);
	ASN_STRUCT_RESET(asn_DEF_WUnparen, &wu);
	ASN_STRUCT_RESET(asn_DEF_STUnparen, &stu);
	return 0;
}
