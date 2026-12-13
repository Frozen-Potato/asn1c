/*
 * WITH COMPONENTS and WITH COMPONENT in parameterized definitions: the
 * instances are checked with their actual parameters. See
 * 447-inner-parameterized-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <I1.h>
#include <I2.h>
#include <I3.h>
#include <I4.h>
#include <I5.h>
#include <I6.h>
#include <H.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	S_t s;
	W1_P0_t w1;
	I4_t i4;
	asn_int_t e3 = 3, e5 = 5, e1 = 1, e2 = 2, e4 = 4;
	asn_int_t b = 1;
	BOOLEAN_t c = 1;
	W6_P0_t w6;

	memset(&w1, 0, sizeof(w1));
	w1.a = 3;
	assert(chk(&asn_DEF_I1, &w1) == 0);
	w1.a = 4;
	assert(chk(&asn_DEF_I1, &w1) != 0);

	memset(&s, 0, sizeof(s));
	s.a = 3;
	assert(chk(&asn_DEF_I2, &s) == 0);
	s.a = 6;
	assert(chk(&asn_DEF_I2, &s) != 0);

	assert(chk(&asn_DEF_I3, &s) != 0);
	s.b = &b;
	assert(chk(&asn_DEF_I3, &s) == 0);
	s.b = NULL;

	memset(&i4, 0, sizeof(i4));
	assert(chk(&asn_DEF_I4, &i4) != 0);	/* size 1..3 */
	assert(asn_sequence_add(&i4.list, &e3) == 0);
	assert(chk(&asn_DEF_I4, &i4) == 0);
	assert(asn_sequence_add(&i4.list, &e5) == 0);
	assert(chk(&asn_DEF_I4, &i4) != 0);	/* 5 is not in 2..4 */
	free(i4.list.array);
	(void)e1; (void)e2; (void)e4;

	/* I5: a is 9, or c is present */
	s.a = 1;
	assert(chk(&asn_DEF_I5, &s) != 0);
	s.a = 9;
	assert(chk(&asn_DEF_I5, &s) == 0);
	s.a = 1;
	s.c = &c;
	assert(chk(&asn_DEF_I5, &s) == 0);
	s.c = NULL;

	/* I6: m.a is 2 */
	memset(&w6, 0, sizeof(w6));
	w6.m.a = 2;
	assert(chk(&asn_DEF_I6, &w6) == 0);
	w6.m.a = 3;
	assert(chk(&asn_DEF_I6, &w6) != 0);

	/* in place, with other actual parameters */
	{
		H_t h;
		asn_int_t e8 = 8;
		memset(&h, 0, sizeof(h));
		h.p.a = 4;
		h.q.a = 6;
		assert(asn_sequence_add(&h.r.list, &e8) == 0);
		assert(chk(&asn_DEF_H, &h) == 0);
		h.p.a = 3;
		assert(chk(&asn_DEF_H, &h) != 0);
		h.p.a = 4;
		h.q.a = 8;
		assert(chk(&asn_DEF_H, &h) != 0);
		h.q.a = 7;
		e8 = 10;
		assert(chk(&asn_DEF_H, &h) != 0);
		e8 = 9;
		assert(chk(&asn_DEF_H, &h) == 0);
		free(h.r.list.array);
	}

	printf("Done\n");
	return 0;
}
