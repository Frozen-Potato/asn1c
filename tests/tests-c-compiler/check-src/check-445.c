/*
 * A WITH COMPONENTS or WITH COMPONENT inside the constraint of a component
 * (X.680 51.8), at any depth. See 445-inner-nested-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <N1.h>
#include <N2.h>
#include <N3.h>
#include <N4.h>
#include <N5.h>
#include <N6.h>
#include <N7.h>
#include <N8.h>
#include <Holder.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	Mid_t m;
	In_t i1, i2, o1;
	asn_int_t y = 5, y9 = 9;
	N7_t n7;
	Mid_t m2;
	Holder_t h;

	memset(&m, 0, sizeof(m));
	memset(&i1, 0, sizeof(i1));
	memset(&i2, 0, sizeof(i2));
	memset(&o1, 0, sizeof(o1));

	m.ch.present = ch_PR_p;
	m.ch.choice.p.x = 7;

	/* N1: inn has y */
	m.inn.x = 1;
	assert(chk(&asn_DEF_N1, &m) != 0);
	m.inn.y = &y;
	assert(chk(&asn_DEF_N1, &m) == 0);

	/* N2: inn.x in 1..3, opt present with y = 5 */
	assert(chk(&asn_DEF_N2, &m) == 0);	/* opt absent: satisfied (51.8.9) */
	o1.x = 0; o1.y = &y;
	m.opt = &o1;
	assert(chk(&asn_DEF_N2, &m) == 0);
	m.inn.x = 4;
	assert(chk(&asn_DEF_N2, &m) != 0);
	m.inn.x = 3;
	y9 = 9;
	o1.y = &y9;
	assert(chk(&asn_DEF_N2, &m) != 0);
	o1.y = &y;
	assert(chk(&asn_DEF_N2, &m) == 0);
	m.opt = NULL;

	/* N3: every element of lst has y */
	assert(chk(&asn_DEF_N3, &m) == 0);	/* no element */
	i1.x = 1;
	assert(asn_sequence_add(&m.lst.list, &i1) == 0);
	assert(chk(&asn_DEF_N3, &m) != 0);
	i1.y = &y;
	assert(chk(&asn_DEF_N3, &m) == 0);
	i2.x = 2;
	assert(asn_sequence_add(&m.lst.list, &i2) == 0);
	assert(chk(&asn_DEF_N3, &m) != 0);
	i2.y = &y;
	assert(chk(&asn_DEF_N3, &m) == 0);

	/* N5: size 1..2, every x is 1 */
	assert(chk(&asn_DEF_N5, &m) != 0);	/* x is 2 in the second */
	i2.x = 1;
	assert(chk(&asn_DEF_N5, &m) == 0);
	assert(asn_sequence_add(&m.lst.list, &i2) == 0);
	assert(chk(&asn_DEF_N5, &m) != 0);	/* three */
	asn_sequence_del(&m.lst.list, 2, 0);
	asn_sequence_del(&m.lst.list, 1, 0);
	assert(chk(&asn_DEF_N5, &m) == 0);	/* one */
	asn_sequence_del(&m.lst.list, 0, 0);
	assert(chk(&asn_DEF_N5, &m) != 0);	/* none */
	free(m.lst.list.array);
	memset(&m.lst, 0, sizeof(m.lst));

	/* N4: the alternative p has x = 7 (q is not allowed) */
	m.ch.present = ch_PR_q;
	assert(chk(&asn_DEF_N4, &m) != 0);
	m.ch.present = ch_PR_p;
	assert(chk(&asn_DEF_N4, &m) == 0);
	m.ch.choice.p.x = 6;
	assert(chk(&asn_DEF_N4, &m) != 0);

	/* N6: inn is (y present with 1) or (x is 9) */
	m.inn.x = 5;
	m.inn.y = NULL;
	assert(chk(&asn_DEF_N6, &m) != 0);
	m.inn.x = 9;
	assert(chk(&asn_DEF_N6, &m) == 0);
	m.inn.x = 5;
	y9 = 1;
	m.inn.y = &y9;
	assert(chk(&asn_DEF_N6, &m) == 0);
	y9 = 2;
	assert(chk(&asn_DEF_N6, &m) != 0);
	m.inn.x = 9;
	assert(chk(&asn_DEF_N6, &m) == 0);	/* the other part */
	m.inn.y = NULL;

	/* N7: every element has inn.y */
	memset(&n7, 0, sizeof(n7));
	memset(&m2, 0, sizeof(m2));
	m2.ch.present = ch_PR_q;
	assert(chk(&asn_DEF_N7, &n7) == 0);
	assert(asn_sequence_add(&n7.list, &m2) == 0);
	assert(chk(&asn_DEF_N7, &n7) != 0);
	m2.inn.y = &y;
	assert(chk(&asn_DEF_N7, &n7) == 0);
	free(n7.list.array);

	/* N8: the parent N1 (inn has y) and inn.x = 2 */
	memset(&m2, 0, sizeof(m2));
	m2.ch.present = ch_PR_q;
	m2.inn.x = 2;
	assert(chk(&asn_DEF_N8, &m2) != 0);	/* no y: the parent's */
	m2.inn.y = &y;
	assert(chk(&asn_DEF_N8, &m2) == 0);
	m2.inn.x = 3;
	assert(chk(&asn_DEF_N8, &m2) != 0);

	/* Holder */
	memset(&h, 0, sizeof(h));
	h.m.ch.present = ch_PR_q;
	h.m.inn.x = 1;
	h.m.inn.y = &y;			/* 5, not 4 */
	h.n.z.x = 1;
	h.n.z.y = &y;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	y9 = 4;
	h.m.inn.y = &y9;
	assert(chk(&asn_DEF_Holder, &h) == 0);
	h.n.z.y = NULL;
	assert(chk(&asn_DEF_Holder, &h) != 0);
	h.n.z.y = &y;
	{
		In_t e;
		asn_int_t six = 6;
		memset(&e, 0, sizeof(e));
		e.x = 6;
		assert(asn_sequence_add(&h.o.list, &e) == 0);
		assert(chk(&asn_DEF_Holder, &h) == 0);
		e.y = &six;
		assert(chk(&asn_DEF_Holder, &h) != 0);	/* y is ABSENT */
		e.y = NULL;
		e.x = 5;
		assert(chk(&asn_DEF_Holder, &h) != 0);
		free(h.o.list.array);
	}

	printf("Done\n");
	return 0;
}
