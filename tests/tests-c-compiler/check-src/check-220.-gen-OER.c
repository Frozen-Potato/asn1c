/*
 * Without -fopen-type-unknown an id that the extensible set does not know
 * selects no alternative, so the alternative cannot be compared and the
 * value is allowed (X.681 14.10), as before. A known id is compared as for a
 * closed set.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <ESeq.h>
#include <ESet.h>

static int
valid(asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen);
}

int
main(void) {
	ESeq_t s;
	ESet_t t;

	memset(&s, 0, sizeof(s));
	s.eid = 2;
	s.eval.present = eval_PR_INTEGER_0_255_;
	s.eval.choice.INTEGER_0_255_ = 7;
	assert(valid(&asn_DEF_ESeq, &s) == 0);
	s.eval.present = eval_PR_BOOLEAN;
	assert(valid(&asn_DEF_ESeq, &s) == -1);
	s.eid = 9;
	assert(valid(&asn_DEF_ESeq, &s) == 0);

	memset(&t, 0, sizeof(t));
	t.xid = 1;
	t.xval.present = xval_PR_BOOLEAN;
	t.xval.choice.BOOLEAN = 1;
	ASN_SET_MKPRESENT(&t._presence_map, ESet_PR_xid);
	ASN_SET_MKPRESENT(&t._presence_map, ESet_PR_xval);
	assert(valid(&asn_DEF_ESet, &t) == 0);
	t.xval.present = xval_PR_INTEGER_0_255_;
	assert(valid(&asn_DEF_ESet, &t) == -1);
	t.xid = 9;
	assert(valid(&asn_DEF_ESet, &t) == 0);
	return 0;
}
