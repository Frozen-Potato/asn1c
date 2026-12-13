/*
 * A type generated with -fno-constraints has no constraint function: the slot
 * of every descriptor and member is empty and asn_check_constraints()
 * succeeds (no constraint is checked) instead of calling it, for every kind
 * of type, also with members and elements, and the codecs decode values that
 * a constraint would refuse. See 456-no-constraints-check-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Num.h>
#include <Str.h>
#include <Oct.h>
#include <Enu.h>
#include <Seq.h>
#include <Set.h>
#include <Ch.h>
#include <List.h>
#include <Bag.h>
#include <Nest.h>
#include <Msg.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

/* every codec writes the value and reads it back, and the result checks */
static void
rounds(const asn_TYPE_descriptor_t *td, const void *p) {
	static const enum asn_transfer_syntax syn[] = {
		ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_UNALIGNED_BASIC_PER,
		ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER, ATS_JER
	};
	size_t i;
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		void *out = 0;
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(0, syn[i], td, p);
		asn_dec_rval_t rv;
		assert(er.buffer && er.result.encoded > 0);
		rv = asn_decode(0, syn[i], td, &out, er.buffer,
				(size_t)er.result.encoded);
		assert(rv.code == RC_OK);
		assert(chk(td, out) == 0);
		ASN_STRUCT_FREE(*td, out);
		free(er.buffer);
	}
}

int
main(void) {
	asn_int_t five = 5, one = 1;
	Num_t num = 9;
	Str_t str;
	Oct_t oct;
	Seq_t seq;
	Set_t set;
	Ch_t ch;
	List_t list;
	Bag_t bag;
	Nest_t nest;
	Msg_t msg;
	Enu_t enu = 7;
	Str_t e1;

	/* every slot is empty */
	assert(asn_DEF_Num.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_Str.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_Seq.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_Ch.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_Msg.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_Seq.elements[0].encoding_constraints.general_constraints
	       == 0);

	/* a value that every constraint refuses is accepted */
	assert(chk(&asn_DEF_Num, &num) == 0);
	assert(chk(&asn_DEF_Enu, &enu) == 0);
	memset(&str, 0, sizeof(str));
	str.buf = (uint8_t *)"ABCDEF";
	str.size = 6;
	assert(chk(&asn_DEF_Str, &str) == 0);
	memset(&oct, 0, sizeof(oct));
	oct.buf = (uint8_t *)"abcdef";
	oct.size = 6;
	assert(chk(&asn_DEF_Oct, &oct) == 0);

	memset(&seq, 0, sizeof(seq));
	seq.a = five;
	assert(chk(&asn_DEF_Seq, &seq) == 0);
	seq.b = &str;
	seq.c = &num;
	assert(chk(&asn_DEF_Seq, &seq) == 0);

	memset(&set, 0, sizeof(set));
	set.a = 7;
	set.b = 8;
	set.c = &str;
	assert(chk(&asn_DEF_Set, &set) == 0);

	memset(&ch, 0, sizeof(ch));
	ch.present = Ch_PR_a;
	ch.choice.a = 9;
	assert(chk(&asn_DEF_Ch, &ch) == 0);
	ch.present = Ch_PR_c;
	ch.choice.c = str;
	assert(chk(&asn_DEF_Ch, &ch) == 0);
	ch.present = Ch_PR_b;
	ch.choice.b = seq;
	assert(chk(&asn_DEF_Ch, &ch) == 0);

	memset(&list, 0, sizeof(list));
	assert(chk(&asn_DEF_List, &list) == 0);	/* empty, SIZE (1..2) */
	assert(asn_sequence_add(&list.list, &num) == 0);
	assert(asn_sequence_add(&list.list, &num) == 0);
	assert(asn_sequence_add(&list.list, &num) == 0);
	assert(chk(&asn_DEF_List, &list) == 0);

	memset(&bag, 0, sizeof(bag));
	assert(asn_set_add(&bag.list, &seq) == 0);
	assert(chk(&asn_DEF_Bag, &bag) == 0);

	memset(&nest, 0, sizeof(nest));
	nest.s = seq;
	nest.ch = ch;
	nest.l = list;
	assert(chk(&asn_DEF_Nest, &nest) == 0);

	memset(&msg, 0, sizeof(msg));
	msg.id = one;
	assert(chk(&asn_DEF_Msg, &msg) == 0);

	/* the codecs, with a value that the alphabet of the member would refuse */
	{
		Seq_t s2;
		Str_t sv;
		memset(&s2, 0, sizeof(s2));
		memset(&sv, 0, sizeof(sv));
		sv.buf = (uint8_t *)"QRSTUV";
		sv.size = 6;
		/* in the range PER sends, which -fno-constraints keeps (X.691
		 * 10.5); the alphabet of a UTF8String is not PER-visible */
		s2.a = 2;
		s2.b = &sv;
		rounds(&asn_DEF_Seq, &s2);
	}
	(void)e1;

	asn_set_empty(&list.list);
	asn_set_empty(&bag.list);
	printf("check-456 done\n");
	return 0;
}
