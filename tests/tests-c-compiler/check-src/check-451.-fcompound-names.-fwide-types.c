/*
 * Unions, EXCEPT and DEFAULT components of X.680 51.8 with -fwide-types:
 * INTEGER beyond 64 bits, permitted alphabets, a DEFAULT. See
 * 451-inner-phase3-wide-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <BU.h>
#include <SU.h>
#include <SS.h>
#include <WD.h>
#include <WD2.h>
#include <WX.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
str(OCTET_STRING_t *s, const char *t) {
	s->buf = (uint8_t *)(uintptr_t)t;
	s->size = strlen(t);
}

int
main(void) {
	W_t w;
	INTEGER_t n;
	IA5String_t s, t;
	/* 2^64 + 2 and 2^64 + 9 */
	static uint8_t two64p2[] = { 0x01, 0, 0, 0, 0, 0, 0, 0, 2 };
	static uint8_t two64p9[] = { 0x01, 0, 0, 0, 0, 0, 0, 0, 9 };
	uint8_t one = 1, two = 2;

	memset(&w, 0, sizeof(w));
	memset(&n, 0, sizeof(n)); memset(&s, 0, sizeof(s));
	memset(&t, 0, sizeof(t));

	/* BU: big is in 2^64..2^64+4, or 1 (and is there) */
	assert(chk(&asn_DEF_BU, &w) != 0);
	w.big = &n;
	n.buf = two64p2; n.size = sizeof(two64p2);
	assert(chk(&asn_DEF_BU, &w) == 0);
	n.buf = two64p9; n.size = sizeof(two64p9);
	assert(chk(&asn_DEF_BU, &w) != 0);
	n.buf = &one; n.size = 1;
	assert(chk(&asn_DEF_BU, &w) == 0);
	n.buf = &two;
	assert(chk(&asn_DEF_BU, &w) != 0);
	w.big = NULL;

	/* SU: s is abc-letters, or t is xyz-letters (present) */
	assert(chk(&asn_DEF_SU, &w) != 0);
	str(&s, "abc");
	w.s = &s;
	assert(chk(&asn_DEF_SU, &w) == 0);
	str(&s, "abd");
	assert(chk(&asn_DEF_SU, &w) != 0);
	str(&t, "xyz");
	w.t = &t;
	assert(chk(&asn_DEF_SU, &w) == 0);
	str(&t, "xyza");
	assert(chk(&asn_DEF_SU, &w) != 0);
	w.s = NULL; w.t = NULL;

	/* SS: both alphabets */
	str(&s, "cab"); str(&t, "bca");
	w.s = &s; w.t = &t;
	assert(chk(&asn_DEF_SS, &w) == 0);
	str(&t, "bcx");
	assert(chk(&asn_DEF_SS, &w) != 0);
	str(&t, "bca"); str(&s, "xca");
	assert(chk(&asn_DEF_SS, &w) != 0);
	w.s = NULL; w.t = NULL;

	/* the absent DEFAULT: 1234567890123 */
	assert(chk(&asn_DEF_WD, &w) != 0);
	assert(chk(&asn_DEF_WD2, &w) == 0);
	assert(chk(&asn_DEF_WX, &w) == 0);
	w.big = &n;
	n.buf = &one; n.size = 1;
	assert(chk(&asn_DEF_WX, &w) != 0);	/* EXCEPT big is 1 */
	n.buf = &two;
	assert(chk(&asn_DEF_WX, &w) == 0);
	w.big = NULL;

	printf("check-451 done\n");
	return 0;
}
