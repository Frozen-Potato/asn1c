/*
 * The permitted alphabet (FROM, X.680 51.7) of a UTF8String is checked on the
 * characters by asn_check_constraints(): alone, with SIZE (X.680 51.5: the
 * length counts characters), in unions, intersections and EXCEPT, with
 * characters beyond ASCII, in a component, in a SEQUENCE OF and as the inner
 * constraint of WITH COMPONENTS. See 454-utf8-from-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Alone.h>
#include <WithSize.h>
#include <Inter.h>
#include <Union.h>
#include <UnionOf.h>
#include <Except.h>
#include <Both.h>
#include <Wide.h>
#include <WideSize.h>
#include <Euro.h>
#include <Seq.h>
#include <List.h>
#include <Inner.h>
#include <Ch.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

/* the value of a string type: its text (not terminated) */
static int
str(const asn_TYPE_descriptor_t *td, const char *text) {
	UTF8String_t s;
	int r;
	s.buf = (uint8_t *)text;
	s.size = strlen(text);
	r = chk(td, &s);
	return r == 0;
}

int
main(void) {
	Seq_t seq;
	UTF8String_t y;
	List_t list;
	UTF8String_t e1, e2;
	UTF8String_t *pe;
	Inner_t in;
	Ch_t ch;

	/* alone */
	assert(str(&asn_DEF_Alone, "abc"));
	assert(str(&asn_DEF_Alone, ""));
	assert(!str(&asn_DEF_Alone, "abC"));
	assert(!str(&asn_DEF_Alone, "ab1"));
	assert(!str(&asn_DEF_Alone, "a\xc3\xa9"));	/* e acute */
	assert(!str(&asn_DEF_Alone, "a\xc3"));	/* broken */
	/* with SIZE: in both forms */
	assert(str(&asn_DEF_WithSize, "a"));
	assert(str(&asn_DEF_WithSize, "abc"));
	assert(!str(&asn_DEF_WithSize, ""));
	assert(!str(&asn_DEF_WithSize, "abcd"));
	assert(!str(&asn_DEF_WithSize, "aB"));
	assert(!str(&asn_DEF_WithSize, "a\xc3\xa9"));
	assert(str(&asn_DEF_Inter, "xyz"));
	assert(!str(&asn_DEF_Inter, "xyZ"));
	assert(!str(&asn_DEF_Inter, "wxyz"));
	/* unions, intersections, EXCEPT */
	assert(str(&asn_DEF_Union, "abxyz"));
	assert(!str(&asn_DEF_Union, "abd"));
	assert(str(&asn_DEF_UnionOf, "a0c2"));
	assert(!str(&asn_DEF_UnionOf, "a3"));
	assert(str(&asn_DEF_Except, "abd"));
	assert(!str(&asn_DEF_Except, "abc"));
	assert(str(&asn_DEF_Both, "mnz"));
	assert(!str(&asn_DEF_Both, "a"));
	/* the characters, not the bytes, are in the alphabet and in the SIZE */
	assert(str(&asn_DEF_Wide, "a\xc3\xa9\xc3\xbf"));	/* a, e acute, y diaeresis */
	assert(!str(&asn_DEF_Wide, "\xc3\xa8"));	/* e grave U+00E8 */
	assert(!str(&asn_DEF_Wide, "\xc4\x80"));	/* U+0100 */
	assert(str(&asn_DEF_WideSize, "\xc3\xa9\xc3\xa9"));	/* 2 characters, 4 bytes */
	assert(!str(&asn_DEF_WideSize, "\xc3\xa9"));
	assert(str(&asn_DEF_Euro, "a\xe2\x82\xac\xf0\x9f\x98\x80"));	/* U+20AC U+1F600 */
	assert(!str(&asn_DEF_Euro, "\xe2\x82\xad"));
	assert(!str(&asn_DEF_Euro, "b"));

	/* components */
	memset(&seq, 0, sizeof(seq));
	seq.x.buf = (uint8_t *)"abc";
	seq.x.size = 3;
	assert(chk(&asn_DEF_Seq, &seq) == 0);
	seq.x.buf = (uint8_t *)"aBc";
	assert(chk(&asn_DEF_Seq, &seq) != 0);
	seq.x.buf = (uint8_t *)"abc";
	y.buf = (uint8_t *)"ab";
	y.size = 2;
	seq.y = &y;
	assert(chk(&asn_DEF_Seq, &seq) == 0);
	y.buf = (uint8_t *)"abd";
	y.size = 3;
	assert(chk(&asn_DEF_Seq, &seq) != 0);	/* alphabet and SIZE */
	y.buf = (uint8_t *)"ad";
	y.size = 2;
	assert(chk(&asn_DEF_Seq, &seq) != 0);	/* alphabet only */
	y.buf = (uint8_t *)"ab";
	assert(chk(&asn_DEF_Seq, &seq) == 0);

	memset(&list, 0, sizeof(list));
	e1.buf = (uint8_t *)"abc";
	e1.size = 3;
	e2.buf = (uint8_t *)"cab";
	e2.size = 3;
	assert(asn_sequence_add(&list.list, &e1) == 0);
	assert(asn_sequence_add(&list.list, &e2) == 0);
	assert(chk(&asn_DEF_List, &list) == 0);
	pe = &e2;
	pe->buf = (uint8_t *)"cad";
	assert(chk(&asn_DEF_List, &list) != 0);

	/* WITH COMPONENTS: the inner constraint of the component */
	memset(&in, 0, sizeof(in));
	in.s.buf = (uint8_t *)"abcab";
	in.s.size = 5;
	assert(chk(&asn_DEF_Inner, &in) == 0);
	in.s.buf = (uint8_t *)"abcad";
	assert(chk(&asn_DEF_Inner, &in) != 0);
	in.s.buf = (uint8_t *)"abcabc";
	in.s.size = 6;
	assert(chk(&asn_DEF_Inner, &in) != 0);	/* SIZE */

	memset(&ch, 0, sizeof(ch));
	ch.present = Ch_PR_c;
	ch.choice.c.buf = (uint8_t *)"abc";
	ch.choice.c.size = 3;
	assert(chk(&asn_DEF_Ch, &ch) == 0);
	ch.choice.c.buf = (uint8_t *)"abd";
	assert(chk(&asn_DEF_Ch, &ch) != 0);

	asn_set_empty(&list.list);
	printf("check-454 done\n");
	return 0;
}
