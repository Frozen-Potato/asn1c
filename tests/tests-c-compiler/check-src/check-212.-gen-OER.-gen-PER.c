/*
 * The key component of a table constraint, id C.&id ({S}) (a simple table
 * constraint, X.682 10.6 b), must be the &id of an object of {S}.
 * asn_check_constraints() refuses another value when the set is not
 * extensible; an extensible set allows any value. An absent OPTIONAL key is
 * not checked. SET_constraint() applies the component relation check as
 * SEQUENCE_constraint() does (see 212-ioc-key-check-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <K.h>
#include <KX.h>
#include <KO.h>
#include <F.h>
#include <FX.h>
#include <T.h>
#include <Msg.h>

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen);
}

static void
check_k(void) {
	K_t k;
	KX_t kx;
	KO_t ko;
	asn_int_t id;

	memset(&k, 0, sizeof(k));
	k.id = 1;
	assert(check(&asn_DEF_K, &k) == 0);
	k.id = 2;
	assert(check(&asn_DEF_K, &k) == 0);
	k.id = 3;				/* in no object of {S} */
	assert(check(&asn_DEF_K, &k) != 0);
	k.id = 0;
	assert(check(&asn_DEF_K, &k) != 0);
	k.id = 300;				/* also out of its own range */
	assert(check(&asn_DEF_K, &k) != 0);

	memset(&kx, 0, sizeof(kx));
	for(kx.id = 0; kx.id < 6; kx.id++)	/* extensible: any value */
		assert(check(&asn_DEF_KX, &kx) == 0);

	memset(&ko, 0, sizeof(ko));
	ko.n = 1;
	assert(check(&asn_DEF_KO, &ko) == 0);	/* absent key */
	id = 9;
	ko.id = &id;
	assert(check(&asn_DEF_KO, &ko) != 0);
	id = 2;
	assert(check(&asn_DEF_KO, &ko) == 0);
}

static void
check_f(void) {
	F_t f;
	FX_t fx;

	memset(&f, 0, sizeof(f));
	f.id = 1;
	f.crit = Crit_reject;
	f.v.present = v_PR_BOOLEAN;
	f.v.choice.BOOLEAN = 1;
	assert(check(&asn_DEF_F, &f) == 0);
	f.id = 5;
	assert(check(&asn_DEF_F, &f) != 0);	/* unknown key */

	memset(&fx, 0, sizeof(fx));
	fx.id = 5;
	fx.vx.present = vx_PR_BOOLEAN;
	fx.vx.choice.BOOLEAN = 1;
	assert(check(&asn_DEF_FX, &fx) == 0);	/* extensible */
}

static F_t *
mk_f(asn_int_t id) {
	F_t *f = (F_t *)calloc(1, sizeof(*f));
	assert(f);
	f->id = id;
	f->crit = id == 2 ? Crit_ignore : Crit_reject;
	if(id == 2) {
		f->v.present = v_PR_INTEGER_0_9_;
		f->v.choice.INTEGER_0_9_ = 4;
	} else {
		f->v.present = v_PR_BOOLEAN;
		f->v.choice.BOOLEAN = 1;
	}
	return f;
}

static void
check_msg(void) {
	Msg_t m;
	F_t *a, *b;

	memset(&m, 0, sizeof(m));
	m.n = 3;
	a = mk_f(1);
	b = mk_f(2);
	assert(ASN_SEQUENCE_ADD(&m.ies.list, a) == 0);
	assert(ASN_SEQUENCE_ADD(&m.ies.list, b) == 0);
	assert(check(&asn_DEF_Msg, &m) == 0);

	b->id = 1;				/* a key of the set, wrong crit */
	assert(check(&asn_DEF_Msg, &m) != 0);
	b->id = 2;
	assert(check(&asn_DEF_Msg, &m) == 0);

	a->id = 9;				/* no object has it, in the first IE */
	assert(check(&asn_DEF_Msg, &m) != 0);
	a->id = 1;
	b->id = 9;				/* ... in the second IE */
	assert(check(&asn_DEF_Msg, &m) != 0);
	b->id = 2;
	assert(check(&asn_DEF_Msg, &m) == 0);

	ASN_STRUCT_RESET(asn_DEF_Msg, &m);
}

/* The component relation check of SET: tcrit must be the crit of tid's row */
static asn_type_selector_result_t
select_tcrit(const asn_TYPE_descriptor_t *td, const void *sptr) {
	static const Crit_t reject = Crit_reject;
	static const Crit_t ignore = Crit_ignore;
	asn_type_selector_result_t result = {0, 0, 0, 0};
	const T_t *t = (const T_t *)sptr;

	(void)td;
	result.type_descriptor = &asn_DEF_Crit;
	if(t->tid == 1) result.value_sptr = &reject;
	if(t->tid == 2) result.value_sptr = &ignore;
	return result;
}

static void
check_set(void) {
	T_t t;
	asn_TYPE_member_t *elm = &asn_DEF_T.elements[1];

	assert(strcmp(elm->name, "tcrit") == 0);
	elm->type_selector = select_tcrit;

	memset(&t, 0, sizeof(t));
	t.tid = 1;
	t.tcrit = Crit_reject;
	assert(check(&asn_DEF_T, &t) == 0);
	t.tcrit = Crit_ignore;			/* not the crit of tid 1 */
	assert(check(&asn_DEF_T, &t) != 0);
	t.tid = 2;
	assert(check(&asn_DEF_T, &t) == 0);
	t.tcrit = Crit_reject;
	assert(check(&asn_DEF_T, &t) != 0);
	t.tid = 7;				/* no row: not checked */
	assert(check(&asn_DEF_T, &t) == 0);

	elm->type_selector = 0;
}

int
main(void) {
	check_k();
	check_f();
	check_msg();
	check_set();
	return 0;
}
