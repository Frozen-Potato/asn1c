/*
 * The constraint check of a SEQUENCE and of a SET compares the alternative
 * of an open type with the one the id selects (X.682 10.12, 10.13). The
 * values that the decoders make pass; an id 1 (BOOLEAN) with an INTEGER
 * alternative does not. An id that the closed set does not have is refused (by
 * the key check).
 * With -fopen-type-unknown an id of the extensible set that no object has
 * selects the unknown alternative, and only that one (X.681 14.10).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <CSeq.h>
#include <CSet.h>
#include <OSeq.h>
#include <ESeq.h>
#include <ESet.h>

static int
valid(asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen);
}

static void
check_closed(void) {
	CSeq_t s;
	CSet_t t;
	OSeq_t *o;
	static const uint8_t der[] = { 0x30, 0x06, 0x80, 0x01, 0x02, 0xa1, 0x00 };
	static const uint8_t ok[] = {
		0x30, 0x08, 0x80, 0x01, 0x02, 0xa1, 0x03, 0x02, 0x01, 0x07
	};
	void *dec = 0;

	memset(&s, 0, sizeof(s));
	s.cid = 1;
	s.cval.present = cval_PR_BOOLEAN;
	s.cval.choice.BOOLEAN = 1;
	assert(valid(&asn_DEF_CSeq, &s) == 0);
	s.cval.present = cval_PR_INTEGER_0_255_;
	s.cval.choice.INTEGER_0_255_ = 7;
	assert(valid(&asn_DEF_CSeq, &s) == -1);
	s.cid = 2;
	assert(valid(&asn_DEF_CSeq, &s) == 0);
	s.cval.present = cval_PR_BOOLEAN;
	assert(valid(&asn_DEF_CSeq, &s) == -1);
	/* an id that no object has */
	s.cid = 9;
	s.cval.present = cval_PR_INTEGER_0_255_;
	assert(valid(&asn_DEF_CSeq, &s) == -1);
	s.cval.present = cval_PR_NOTHING;
	assert(valid(&asn_DEF_CSeq, &s) == -1);

	memset(&t, 0, sizeof(t));
	t.tid = 2;
	t.tval.present = tval_PR_INTEGER_0_255_;
	t.tval.choice.INTEGER_0_255_ = 7;
	ASN_SET_MKPRESENT(&t._presence_map, CSet_PR_tid);
	ASN_SET_MKPRESENT(&t._presence_map, CSet_PR_tval);
	assert(valid(&asn_DEF_CSet, &t) == 0);
	t.tid = 1;
	assert(valid(&asn_DEF_CSet, &t) == -1);
	t.tval.present = tval_PR_BOOLEAN;
	assert(valid(&asn_DEF_CSet, &t) == 0);
	t.tid = 2;
	assert(valid(&asn_DEF_CSet, &t) == -1);

	/* a decoded value passes */
	(void)der;
	{
		asn_dec_rval_t rv = asn_decode(0, ATS_BER, &asn_DEF_CSeq, &dec, ok,
		                               sizeof(ok));
		assert(rv.code == RC_OK);
		assert(valid(&asn_DEF_CSeq, dec) == 0);
		ASN_STRUCT_FREE(asn_DEF_CSeq, dec);
	}

	/* an OPTIONAL open type: absent passes, present is compared */
	o = (OSeq_t *)calloc(1, sizeof(*o));
	assert(o);
	o->oid = 1;
	assert(valid(&asn_DEF_OSeq, o) == 0);
	o->oval = (struct oval *)calloc(1, sizeof(*o->oval));
	assert(o->oval);
	o->oval->present = oval_PR_INTEGER_0_255_;
	o->oval->choice.INTEGER_0_255_ = 7;
	assert(valid(&asn_DEF_OSeq, o) == -1);
	o->oval->present = oval_PR_BOOLEAN;
	o->oval->choice.BOOLEAN = 1;
	assert(valid(&asn_DEF_OSeq, o) == 0);
	o->oid = 2;
	assert(valid(&asn_DEF_OSeq, o) == -1);
	ASN_STRUCT_FREE(asn_DEF_OSeq, o);
}

static void
check_extensible(void) {
	ESeq_t s;
	ESet_t t;
	char *unk = (char *)"\x01";

	memset(&s, 0, sizeof(s));
	s.eid = 2;
	s.eval.present = eval_PR_INTEGER_0_255_;
	s.eval.choice.INTEGER_0_255_ = 7;
	assert(valid(&asn_DEF_ESeq, &s) == 0);
	s.eval.present = eval_PR_BOOLEAN;
	assert(valid(&asn_DEF_ESeq, &s) == -1);

	/* an id the set does not know: the unknown alternative, only */
	s.eid = 9;
	s.eval.present = eval_PR_unknown;
	s.eval.choice.unknown.codec = OPEN_TYPE_RAW_BER;
	s.eval.choice.unknown.raw.buf = (uint8_t *)unk;
	s.eval.choice.unknown.raw.size = 1;
	assert(valid(&asn_DEF_ESeq, &s) == 0);
	s.eval.present = eval_PR_BOOLEAN;
	s.eval.choice.BOOLEAN = 1;
	assert(valid(&asn_DEF_ESeq, &s) == -1);
	/* the unknown alternative for an id the set knows */
	s.eid = 1;
	s.eval.present = eval_PR_unknown;
	s.eval.choice.unknown.codec = OPEN_TYPE_RAW_BER;
	s.eval.choice.unknown.raw.buf = (uint8_t *)unk;
	s.eval.choice.unknown.raw.size = 1;
	assert(valid(&asn_DEF_ESeq, &s) == -1);

	memset(&t, 0, sizeof(t));
	t.xid = 9;
	t.xval.present = xval_PR_unknown;
	t.xval.choice.unknown.codec = OPEN_TYPE_RAW_BER;
	t.xval.choice.unknown.raw.buf = (uint8_t *)unk;
	t.xval.choice.unknown.raw.size = 1;
	ASN_SET_MKPRESENT(&t._presence_map, ESet_PR_xid);
	ASN_SET_MKPRESENT(&t._presence_map, ESet_PR_xval);
	assert(valid(&asn_DEF_ESet, &t) == 0);
	t.xid = 2;
	assert(valid(&asn_DEF_ESet, &t) == -1);
	t.xval.present = xval_PR_INTEGER_0_255_;
	t.xval.choice.INTEGER_0_255_ = 7;
	assert(valid(&asn_DEF_ESet, &t) == 0);
	t.xid = 1;
	assert(valid(&asn_DEF_ESet, &t) == -1);
}

int
main(void) {
	check_closed();
	check_extensible();
	return 0;
}
