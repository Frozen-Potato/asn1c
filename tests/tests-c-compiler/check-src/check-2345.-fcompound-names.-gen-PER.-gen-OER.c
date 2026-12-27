#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <A.h>
#include <N.h>
#include <C.h>
#include <E.h>
#include <F.h>
#include <T.h>

static int
good(const asn_TYPE_descriptor_t *td, const void *value) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(td, value, err, &len) == 0;
}

int
main(void) {
	/* n is 3 in the owner's I, v is 8 where the constraint is written */
	A_t a;
	N_t n;
	C_t c;
	E_t e;
	F_t f;
	T_t t;
	B_t one;
	B_t *ones[1];
	long element = 3;
	void *elements[1];

	memset(&a, 0, sizeof(a));
	a.e = 3;
	a.x = 8;
	assert(good(&asn_DEF_A, &a));
	a.e = 5;
	assert(!good(&asn_DEF_A, &a));
	a.e = 3;
	a.x = 2;
	assert(!good(&asn_DEF_A, &a));

	memset(&n, 0, sizeof(n));
	memset(&one, 0, sizeof(one));
	ones[0] = &one;
	n.c.e = 3;
	n.l.list.array = ones;
	n.l.list.count = 1;
	one.e = 8;
	assert(good(&asn_DEF_N, &n));
	one.e = 3;
	assert(good(&asn_DEF_N, &n));
	one.e = 5;
	assert(!good(&asn_DEF_N, &n));
	one.e = 3;
	n.c.e = 5;
	assert(!good(&asn_DEF_N, &n));

	memset(&c, 0, sizeof(c));
	c.present = CH_PR_a;
	c.choice.a = 3;
	assert(good(&asn_DEF_C, &c));
	c.choice.a = 5;
	assert(!good(&asn_DEF_C, &c));
	c.present = CH_PR_b;
	c.choice.b = 8;
	assert(good(&asn_DEF_C, &c));

	memset(&e, 0, sizeof(e));
	(void)element;
	{
		/* the element type is I */
		ModuleInnerIdentifierOwner2345_I_t i = 3;
		elements[0] = &i;
		e.list.array = (void *)elements;
		e.list.count = 1;
		assert(good(&asn_DEF_E, &e));
		i = 5;
		assert(!good(&asn_DEF_E, &e));
	}

	memset(&f, 0, sizeof(f));
	f.f = 1;	/* n of the owner's En */
	f.g = 8;
	assert(good(&asn_DEF_F, &f));
	f.f = 0;
	assert(!good(&asn_DEF_F, &f));

	memset(&t, 0, sizeof(t));
	t.a.e = 3;
	t.a.x = 7;
	assert(good(&asn_DEF_T, &t));
	t.a.e = 7;
	assert(!good(&asn_DEF_T, &t));

	return 0;
}
