/*
 * Inline constrained types inside an information object set, including
 * Sub (WITH COMPONENTS { a (7..7) }), INTEGER (1..5), IA5String (SIZE (1..3)),
 * and SEQUENCE (SIZE (2)) OF X. See 491-ioc-inline-wcomps-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Holder.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
check_roundtrip(const asn_TYPE_descriptor_t *td, const void *src,
		enum asn_transfer_syntax syn) {
	uint8_t buf[1024];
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
	check_roundtrip(td, src, ATS_DER);
	check_roundtrip(td, src, ATS_CANONICAL_OER);
	check_roundtrip(td, src, ATS_UNALIGNED_CANONICAL_PER);
	check_roundtrip(td, src, ATS_ALIGNED_CANONICAL_PER);
	check_roundtrip(td, src, ATS_CANONICAL_XER);
	check_roundtrip(td, src, ATS_JER);
}

int
main(void) {
	Holder_t h;
	IA5String_t bstr = { (uint8_t *)"ok", 2 };
	X_t x1 = 10, x2 = 20;

	/* ID 1: INTEGER (1..5) */
	memset(&h, 0, sizeof(h));
	h.id = 1;
	h.val.present = val_PR_INTEGER_1_5_;
	h.val.choice.INTEGER_1_5_ = 3;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	check_all_codecs(&asn_DEF_Holder, &h);
	h.val.choice.INTEGER_1_5_ = 9;
	assert(chk(&asn_DEF_Holder, &h) != 0);

	/* ID 2: Sub (WITH COMPONENTS { a (7..7) }) - full spec requires b ABSENT */
	memset(&h, 0, sizeof(h));
	h.id = 2;
	h.val.present = val_PR_Sub;
	h.val.choice.Sub.a = 7;
	h.val.choice.Sub.b = NULL;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	check_all_codecs(&asn_DEF_Holder, &h);
	h.val.choice.Sub.a = 8;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	h.val.choice.Sub.a = 7;
	h.val.choice.Sub.b = &bstr;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	h.val.choice.Sub.b = NULL;

	/* ID 3: IA5String (SIZE (1..3)) */
	memset(&h, 0, sizeof(h));
	h.id = 3;
	h.val.present = val_PR_IA5String_SIZE_1_3_;
	h.val.choice.IA5String_SIZE_1_3_.buf = (uint8_t *)"ab";
	h.val.choice.IA5String_SIZE_1_3_.size = 2;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	check_all_codecs(&asn_DEF_Holder, &h);
	h.val.choice.IA5String_SIZE_1_3_.buf = (uint8_t *)"abcd";
	h.val.choice.IA5String_SIZE_1_3_.size = 4;
	assert(chk(&asn_DEF_Holder, &h) != 0);

	/* ID 4: SEQUENCE (SIZE (2)) OF X */
	memset(&h, 0, sizeof(h));
	h.id = 4;
	h.val.present = val_PR_SEQUENCE_SIZE_2_OF_X;
	assert(ASN_SEQUENCE_ADD(&h.val.choice.SEQUENCE_SIZE_2_OF_X.list, &x1) == 0);
	assert(ASN_SEQUENCE_ADD(&h.val.choice.SEQUENCE_SIZE_2_OF_X.list, &x2) == 0);
	assert(chk(&asn_DEF_Holder, &h) == 0);
	check_all_codecs(&asn_DEF_Holder, &h);
	h.val.choice.SEQUENCE_SIZE_2_OF_X.list.count = 1;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	h.val.choice.SEQUENCE_SIZE_2_OF_X.list.count = 0;
	ASN_STRUCT_RESET(asn_DEF_Holder, &h);

	return 0;
}
