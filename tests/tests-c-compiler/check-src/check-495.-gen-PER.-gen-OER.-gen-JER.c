/*
 * Information object set with two objects of the same defined type and
 * different inline constraints. See 495-ioc-same-type-diff-constr-OK.asn1.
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
check_roundtrip(const Holder_t *src, enum asn_transfer_syntax syn) {
	uint8_t buf[512];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	Holder_t *dec = NULL;

	er = asn_encode_to_buffer(0, syn, &asn_DEF_Holder, src, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, syn, &asn_DEF_Holder, (void **)&dec, buf,
			(size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(dec != NULL);
	assert(asn_DEF_Holder.op->compare_struct(&asn_DEF_Holder, src, dec) == 0);
	ASN_STRUCT_FREE(asn_DEF_Holder, dec);
}

static void
check_all_codecs(const Holder_t *src) {
	check_roundtrip(src, ATS_DER);
	check_roundtrip(src, ATS_CANONICAL_OER);
	check_roundtrip(src, ATS_UNALIGNED_CANONICAL_PER);
	check_roundtrip(src, ATS_ALIGNED_CANONICAL_PER);
	check_roundtrip(src, ATS_CANONICAL_XER);
	check_roundtrip(src, ATS_JER);
}

int
main(void) {
	Holder_t h;

	memset(&h, 0, sizeof(h));
	h.id = 1;
	h.val.present = val_PR_Sub;
	h.val.choice.Sub.a = 7;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	check_all_codecs(&h);

	h.val.choice.Sub.a = 8;
	assert(chk(&asn_DEF_Holder, &h) != 0);

	memset(&h, 0, sizeof(h));
	h.id = 2;
	h.val.present = val_PR_Sub_2;
	h.val.choice.Sub_2.a = 8;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	check_all_codecs(&h);

	h.val.choice.Sub_2.a = 7;
	assert(chk(&asn_DEF_Holder, &h) != 0);

	return 0;
}
