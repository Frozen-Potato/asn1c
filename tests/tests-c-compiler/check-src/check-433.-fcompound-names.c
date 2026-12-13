/*
 * WITH COMPONENTS (X.680 51.8) on the element type of a SET OF and a
 * SEQUENCE OF (a defined type and a CHOICE written in place) and on a member
 * that refers to its own type. See 433-inner-elements-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Items.h>
#include <Choices.h>
#include <Rec.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	Items_t its;
	Choices_t chs;
	Rec_t r1, r2, r3;
	Item_t i1, i2;
	asn_int_t v = 1;
	Choices__Member c1;

	memset(&its, 0, sizeof(its));
	memset(&i1, 0, sizeof(i1));
	memset(&i2, 0, sizeof(i2));
	i1.k = 2;
	i1.v = &v;
	assert(asn_set_add(&its.list, &i1) == 0);
	assert(chk(&asn_DEF_Items, &its) == 0);
	i2.k = 3;
	assert(asn_set_add(&its.list, &i2) == 0);
	assert(chk(&asn_DEF_Items, &its) != 0);	/* v is absent */
	i2.v = &v;
	assert(chk(&asn_DEF_Items, &its) == 0);
	i2.k = 4;
	assert(chk(&asn_DEF_Items, &its) != 0);
	free(its.list.array);

	memset(&chs, 0, sizeof(chs));
	memset(&c1, 0, sizeof(c1));
	c1.present = Choices__Member_PR_p;
	assert(asn_sequence_add(&chs.list, &c1) == 0);
	assert(chk(&asn_DEF_Choices, &chs) == 0);
	c1.present = Choices__Member_PR_q;
	assert(chk(&asn_DEF_Choices, &chs) != 0);
	free(chs.list.array);

	memset(&r1, 0, sizeof(r1));
	memset(&r2, 0, sizeof(r2));
	memset(&r3, 0, sizeof(r3));
	r1.k = 50;
	assert(chk(&asn_DEF_Rec, &r1) == 0);
	r2.k = 2;
	r1.next = &r2;
	assert(chk(&asn_DEF_Rec, &r1) == 0);
	r2.k = 3;
	assert(chk(&asn_DEF_Rec, &r1) != 0);
	r2.k = 1;
	r3.k = 7;
	r2.next = &r3;
	assert(chk(&asn_DEF_Rec, &r1) != 0);	/* the next one of r2 */
	r3.k = 2;
	assert(chk(&asn_DEF_Rec, &r1) == 0);

	printf("check-433 done\n");
	return 0;
}
