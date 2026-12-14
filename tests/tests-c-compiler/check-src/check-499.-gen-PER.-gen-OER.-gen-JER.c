/*
 * Empty inner value constraint on OPTIONAL component (X.680 49.7, 51.8.10.3 b)
 * and SEQUENCE OF WITH COMPONENT (empty list remains).
 * See 499-wcomps-empty-opt-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <OptPartial.h>
#include <OptKeyword.h>
#include <ChoicePartial.h>
#include <SeqOfEmpty.h>
#include <UnionEmpty.h>
#include <EmptyPart.h>
#include <AbsentEmpty.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	OptPartial_t op;
	OptKeyword_t ok;
	ChoicePartial_t cp;
	SeqOfEmpty_t so;
	UnionEmpty_t ue;
	EmptyPart_t ep;
	AbsentEmpty_t ae;
	asn_int_t val = 3;
	uint8_t buf[128];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	OptPartial_t *op_dec = NULL;

	/* OptPartial: accepts without a, refuses with a */
	memset(&op, 0, sizeof(op));
	op.b = 10;
	assert(chk(&asn_DEF_OptPartial, &op) == 0);
	op.a = &val;
	assert(chk(&asn_DEF_OptPartial, &op) != 0);

	/* OptKeyword: accepts without a, refuses with a */
	memset(&ok, 0, sizeof(ok));
	ok.b = 10;
	assert(chk(&asn_DEF_OptKeyword, &ok) == 0);
	ok.a = &val;
	assert(chk(&asn_DEF_OptKeyword, &ok) != 0);

	/* ChoicePartial: accepts b, refuses a */
	memset(&cp, 0, sizeof(cp));
	cp.present = ChoicePartial_PR_b;
	cp.choice.b = 1;
	assert(chk(&asn_DEF_ChoicePartial, &cp) == 0);
	cp.present = ChoicePartial_PR_a;
	cp.choice.a = 3;
	assert(chk(&asn_DEF_ChoicePartial, &cp) != 0);

	/* SeqOfEmpty: accepts empty list, refuses non-empty */
	memset(&so, 0, sizeof(so));
	assert(chk(&asn_DEF_SeqOfEmpty, &so) == 0);
	ASN_SEQUENCE_ADD(&so.list, &val);
	assert(chk(&asn_DEF_SeqOfEmpty, &so) != 0);
	so.list.count = 0;
	ASN_STRUCT_RESET(asn_DEF_SeqOfEmpty, &so);

	/* UnionEmpty: accepts a=1, refuses a=2 */
	memset(&ue, 0, sizeof(ue));
	ue.a = 1;
	assert(chk(&asn_DEF_UnionEmpty, &ue) == 0);
	ue.a = 2;
	assert(chk(&asn_DEF_UnionEmpty, &ue) != 0);

	/* EmptyPart: accepts a=7, refuses a=3 */
	memset(&ep, 0, sizeof(ep));
	ep.a = 7;
	assert(chk(&asn_DEF_EmptyPart, &ep) == 0);
	ep.a = 3;
	assert(chk(&asn_DEF_EmptyPart, &ep) != 0);

	/* AbsentEmpty: accepts without a, refuses with a */
	memset(&ae, 0, sizeof(ae));
	ae.b = 5;
	assert(chk(&asn_DEF_AbsentEmpty, &ae) == 0);
	ae.a = &val;
	assert(chk(&asn_DEF_AbsentEmpty, &ae) != 0);

	/* UPER round-trip on OptPartial without a */
	memset(&op, 0, sizeof(op));
	op.b = 42;
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER,
		&asn_DEF_OptPartial, &op, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, ATS_UNALIGNED_BASIC_PER,
		&asn_DEF_OptPartial, (void **)&op_dec, buf, er.encoded);
	assert(dr.code == RC_OK);
	assert(op_dec->a == NULL && op_dec->b == 42);
	ASN_STRUCT_FREE(asn_DEF_OptPartial, op_dec);

	return 0;
}
