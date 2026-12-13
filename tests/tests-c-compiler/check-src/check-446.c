/*
 * The value of an absent component with a DEFAULT is the default (X.680
 * 25.12): a WITH COMPONENTS value constraint (X.680 51.8.9) is checked
 * against it. See 446-inner-default-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <D1.h>
#include <D2.h>
#include <D3.h>
#include <D4.h>
#include <D5.h>
#include <D6.h>
#include <D7.h>
#include <D8.h>
#include <N1.h>
#include <Own.h>
#include <G1.h>
#include <G2.h>
#include <L1.h>
#include <L2.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	D_t d;
	asn_int_t a2 = 2, a7 = 7;
	BOOLEAN_t bf = 0;
	IA5String_t s3;
	OCTET_STRING_t o3;
	asn_int_t ev = e_u;
	N_t n;
	Own_t own;
	G_t g;
	L_t l;

	/* every component absent: the defaults are a 5, b TRUE, s "ab",
	 * e v, o '0102'H */
	memset(&d, 0, sizeof(d));
	assert(chk(&asn_DEF_D1, &d) == 0);	/* 5 is in 1..9 */
	assert(chk(&asn_DEF_D2, &d) != 0);	/* 5 is not in 1..3 */
	assert(chk(&asn_DEF_D3, &d) != 0);	/* TRUE is not FALSE */
	assert(chk(&asn_DEF_D4, &d) != 0);	/* "ab" is not of size 3 */
	assert(chk(&asn_DEF_D5, &d) != 0);	/* v is not u or w */
	assert(chk(&asn_DEF_D6, &d) == 0);	/* the size is 2 */
	assert(chk(&asn_DEF_D7, &d) != 0);
	assert(chk(&asn_DEF_D8, &d) != 0);	/* neither */

	/* present: the value they have */
	d.a = &a2;
	assert(chk(&asn_DEF_D2, &d) == 0);
	assert(chk(&asn_DEF_D8, &d) == 0);
	d.a = &a7;
	assert(chk(&asn_DEF_D2, &d) != 0);
	d.a = NULL;
	d.b = &bf;
	assert(chk(&asn_DEF_D3, &d) == 0);
	assert(chk(&asn_DEF_D8, &d) == 0);
	d.b = NULL;
	memset(&s3, 0, sizeof(s3));
	s3.buf = (uint8_t *)"abc"; s3.size = 3;
	d.s = &s3;
	assert(chk(&asn_DEF_D4, &d) == 0);
	d.s = NULL;
	d.e = &ev;
	assert(chk(&asn_DEF_D5, &d) == 0);
	d.e = NULL;
	memset(&o3, 0, sizeof(o3));
	o3.buf = (uint8_t *)"abc"; o3.size = 3;
	d.o = &o3;
	assert(chk(&asn_DEF_D7, &d) == 0);
	assert(chk(&asn_DEF_D6, &d) != 0);
	d.o = NULL;

	/* nested */
	memset(&n, 0, sizeof(n));
	assert(chk(&asn_DEF_N1, &n) != 0);	/* d.a is the default 5 */
	n.d.a = &a2;
	assert(chk(&asn_DEF_N1, &n) == 0);

	/* in the type itself */
	memset(&own, 0, sizeof(own));
	assert(chk(&asn_DEF_Own, &own) != 0);
	own.a = &a2;
	assert(chk(&asn_DEF_Own, &own) == 0);

	/* the group is absent: g has its default 5, h (OPTIONAL) is absent */
	memset(&g, 0, sizeof(g));
	assert(chk(&asn_DEF_G1, &g) != 0);	/* 5 is not in 1..3 */
	assert(chk(&asn_DEF_G2, &g) == 0);	/* 5 is in 1..9 */

	/* the elements of a list */
	memset(&l, 0, sizeof(l));
	memset(&d, 0, sizeof(d));
	assert(asn_sequence_add(&l.list, &d) == 0);
	assert(chk(&asn_DEF_L1, &l) == 0);
	assert(chk(&asn_DEF_L2, &l) != 0);
	d.a = &a2;
	assert(chk(&asn_DEF_L2, &l) == 0);
	free(l.list.array);

	printf("Done\n");
	return 0;
}
