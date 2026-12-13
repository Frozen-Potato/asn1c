/*
 * WITH COMPONENT (X.680 51.8.4) on a SEQUENCE OF and a SET OF: the elements
 * are checked against the constraint, together with the SIZE of the list,
 * as an alias, as a member and as a type written in place. See
 * 427-inner-sequence-of-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SmallInts.h>
#include <ShortNames.h>
#include <AbcNames.h>
#include <Flags.h>
#include <Direct.h>
#include <Holder.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	SmallInts_t si;
	ShortNames_t sn;
	AbcNames_t an;
	Flags_t fl;
	Direct_t di;
	Holder_t h;
	asn_int_t a = 1, b = 3, c = 4;
	IA5String_t s1, s2, s4;
	BOOLEAN_t t = 1, f = 0;

	memset(&si, 0, sizeof(si));
	assert(chk(&asn_DEF_SmallInts, &si) == 0);	/* no element */
	assert(asn_sequence_add(&si.list, &a) == 0);
	assert(asn_sequence_add(&si.list, &b) == 0);
	assert(chk(&asn_DEF_SmallInts, &si) == 0);
	assert(asn_sequence_add(&si.list, &c) == 0);
	assert(chk(&asn_DEF_SmallInts, &si) != 0);
	asn_sequence_del(&si.list, 2, 0);
	assert(chk(&asn_DEF_SmallInts, &si) == 0);
	asn_set_empty(&si.list);	/* only the array is freed */
	free(si.list.array);

	memset(&s1, 0, sizeof(s1)); memset(&s2, 0, sizeof(s2));
	memset(&s4, 0, sizeof(s4));
	s1.buf = (uint8_t *)"a"; s1.size = 1;
	s2.buf = (uint8_t *)"ab"; s2.size = 2;
	s4.buf = (uint8_t *)"abcd"; s4.size = 4;
	memset(&sn, 0, sizeof(sn));
	assert(chk(&asn_DEF_ShortNames, &sn) != 0);	/* SIZE (1..2) */
	assert(asn_set_add(&sn.list, &s2) == 0);
	assert(chk(&asn_DEF_ShortNames, &sn) == 0);
	assert(asn_set_add(&sn.list, &s1) == 0);
	assert(chk(&asn_DEF_ShortNames, &sn) != 0);	/* an element's SIZE */
	asn_set_del(&sn.list, 1, 0);
	assert(asn_set_add(&sn.list, &s2) == 0);
	assert(chk(&asn_DEF_ShortNames, &sn) == 0);
	assert(asn_set_add(&sn.list, &s2) == 0);
	assert(chk(&asn_DEF_ShortNames, &sn) != 0);	/* three elements */
	free(sn.list.array);

	memset(&an, 0, sizeof(an));
	assert(asn_set_add(&an.list, &s2) == 0);
	assert(chk(&asn_DEF_AbcNames, &an) == 0);
	assert(asn_set_add(&an.list, &s4) == 0);
	assert(chk(&asn_DEF_AbcNames, &an) != 0);	/* d is not in a..c */
	free(an.list.array);

	memset(&fl, 0, sizeof(fl));
	assert(asn_sequence_add(&fl.list, &t) == 0);
	assert(chk(&asn_DEF_Flags, &fl) == 0);
	assert(asn_sequence_add(&fl.list, &f) == 0);
	assert(chk(&asn_DEF_Flags, &fl) != 0);
	free(fl.list.array);

	memset(&di, 0, sizeof(di));
	assert(asn_sequence_add(&di.list, &a) == 0);
	assert(chk(&asn_DEF_Direct, &di) == 0);
	assert(asn_sequence_add(&di.list, &c) == 0);
	assert(chk(&asn_DEF_Direct, &di) != 0);
	free(di.list.array);

	memset(&h, 0, sizeof(h));
	{
		asn_int_t five = 5, six = 6, seven = 7, eight = 8;
		assert(asn_sequence_add(&h.l.list, &five) == 0);
		assert(asn_sequence_add(&h.l.list, &six) == 0);
		assert(asn_sequence_add(&h.m.list, &seven) == 0);
		assert(chk(&asn_DEF_Holder, &h) == 0);
		assert(asn_sequence_add(&h.m.list, &eight) == 0);
		assert(chk(&asn_DEF_Holder, &h) != 0);
		asn_sequence_del(&h.m.list, 1, 0);
		assert(chk(&asn_DEF_Holder, &h) == 0);
		assert(asn_sequence_add(&h.l.list, &seven) == 0);
		assert(chk(&asn_DEF_Holder, &h) != 0);
	}
	free(h.l.list.array);
	free(h.m.list.array);

	printf("check-427 done\n");
	return 0;
}
