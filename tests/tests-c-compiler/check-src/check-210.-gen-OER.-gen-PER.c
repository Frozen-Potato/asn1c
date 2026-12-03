/*
 * A component relation constraint on a component that is not the open type
 * ({S}{@id} on a field of the class that holds a value): the component must
 * be the value of the same field in the row the referenced component selects
 * (X.682 10.19, 10.20). asn_check_constraints() refuses another value. A key
 * that is in no row of an extensible set cannot be checked and is accepted,
 * like the open type of such a key; an absent OPTIONAL component is not
 * checked (see 210-ioc-crit-check-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <F.h>
#include <FX.h>
#include <FO.h>
#include <Msg.h>

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen);
}

static void
check_f(void) {
	F_t f;

	memset(&f, 0, sizeof(f));
	f.id = 1;
	f.crit = Crit_reject;
	f.v.present = v_PR_BOOLEAN;
	f.v.choice.BOOLEAN = 1;
	assert(check(&asn_DEF_F, &f) == 0);	/* the row of id 1 */

	f.crit = Crit_ignore;
	assert(check(&asn_DEF_F, &f) != 0);	/* not the crit of id 1 */

	f.id = 2;
	f.v.present = v_PR_INTEGER_0_9_;
	f.v.choice.INTEGER_0_9_ = 5;
	assert(check(&asn_DEF_F, &f) == 0);	/* the row of id 2 */
	f.crit = Crit_reject;
	assert(check(&asn_DEF_F, &f) != 0);
}

static void
check_fx(void) {
	FX_t f;

	memset(&f, 0, sizeof(f));
	f.id = 2;
	f.crit = Crit_ignore;
	f.vx.present = vx_PR_INTEGER_0_9_;
	f.vx.choice.INTEGER_0_9_ = 3;
	assert(check(&asn_DEF_FX, &f) == 0);
	f.crit = Crit_reject;
	assert(check(&asn_DEF_FX, &f) != 0);

	/* Id 7 is in no object of the extensible set: no row to compare with */
	f.id = 7;
	f.crit = Crit_reject;
	f.vx.present = vx_PR_BOOLEAN;
	f.vx.choice.BOOLEAN = 1;
	assert(check(&asn_DEF_FX, &f) == 0);
	f.crit = Crit_ignore;
	assert(check(&asn_DEF_FX, &f) == 0);
}

static void
check_fo(void) {
	FO_t f;
	Crit_t crit = Crit_ignore;

	memset(&f, 0, sizeof(f));
	f.id = 1;
	f.crit = 0;				/* OPTIONAL, absent */
	f.vo.present = vo_PR_BOOLEAN;
	f.vo.choice.BOOLEAN = 1;
	assert(check(&asn_DEF_FO, &f) == 0);

	f.crit = &crit;				/* present: must be reject */
	assert(check(&asn_DEF_FO, &f) != 0);
	crit = Crit_reject;
	assert(check(&asn_DEF_FO, &f) == 0);
}

static FX_t *
mk_fx(asn_int_t id, Crit_t crit) {
	FX_t *f = (FX_t *)calloc(1, sizeof(*f));
	assert(f);
	f->id = id;
	f->crit = crit;
	if(id == 2) {
		f->vx.present = vx_PR_INTEGER_0_9_;
		f->vx.choice.INTEGER_0_9_ = 4;
	} else {
		f->vx.present = vx_PR_BOOLEAN;
		f->vx.choice.BOOLEAN = 1;
	}
	return f;
}

static void
check_msg(void) {
	Msg_t m;
	FX_t *a, *b;

	memset(&m, 0, sizeof(m));
	m.n = 3;
	a = mk_fx(1, Crit_reject);
	b = mk_fx(2, Crit_ignore);
	assert(ASN_SEQUENCE_ADD(&m.ies.list, a) == 0);
	assert(ASN_SEQUENCE_ADD(&m.ies.list, b) == 0);
	assert(check(&asn_DEF_Msg, &m) == 0);

	b->crit = Crit_reject;			/* wrong in the second IE */
	assert(check(&asn_DEF_Msg, &m) != 0);
	b->crit = Crit_ignore;
	assert(check(&asn_DEF_Msg, &m) == 0);

	a->crit = Crit_ignore;			/* wrong in the first IE */
	assert(check(&asn_DEF_Msg, &m) != 0);

	ASN_STRUCT_RESET(asn_DEF_Msg, &m);
}

int
main(void) {
	check_f();
	check_fx();
	check_fo();
	check_msg();
	return 0;
}
