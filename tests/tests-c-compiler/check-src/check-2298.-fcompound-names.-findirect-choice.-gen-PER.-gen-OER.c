/*
 * KNOWN-ISSUES row 834: a member or alternative of a defined type of a class
 * field (Plain ::= CL.&f) is declared with a struct tag which exists, so that
 * a Plain_t * is assigned without a cast. The octets are those of X.691
 * worked by hand.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <Uses2298.h>
#include <Alt2298.h>
#include <Many2298.h>
#include <Bag2298.h>
#include <PlainS2298.h>
#include <PlainI2298.h>
#include <Chain22298.h>
#include <Far2298.h>

static void
check(const void *st, enum asn_transfer_syntax syntax, const uint8_t *want) {
	uint8_t buf[16];
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, &asn_DEF_Uses2298, st,
											 buf, sizeof(buf));
	assert(er.encoded == 2);
	assert(!memcmp(buf, want, 2));
}

#define CHECK(u, a0, a1, u0, u1)                              \
	do {                                                      \
		static const uint8_t ap[] = {a0, a1}, up[] = {u0, u1}; \
		check(&u, ATS_ALIGNED_BASIC_PER, ap);                 \
		check(&u, ATS_UNALIGNED_BASIC_PER, up);               \
	} while(0)

int
main(void) {
	PlainS2298_t s;
	PlainI2298_t i;
	Chain22298_t h;
	Far2298_t f;
	Uses2298_t u;
	Alt2298_t alt;
	Bag2298_t bag;

	memset(&s, 0, sizeof(s));
	memset(&i, 0, sizeof(i));
	memset(&h, 0, sizeof(h));
	memset(&f, 0, sizeof(f));
	s.x = 5;
	i.q = 7;
	h.x = 5;
	f.x = 5;

	memset(&u, 0, sizeof(u));
	u.s = &s;
	CHECK(u, 0x80, 0x05, 0x80, 0x05);
	u.s = 0;
	u.i = &i;
	CHECK(u, 0x08, 0x07, 0x08, 0x0e);
	u.i = 0;
	u.h = &h;
	CHECK(u, 0x04, 0x05, 0x04, 0x05);
	u.h = 0;
	u.f = &f;
	CHECK(u, 0x02, 0x05, 0x02, 0x05);

	alt.choice.s = &s;
	alt.choice.i = &i;
	alt.choice.h = &h;
	alt.choice.f = &f;
	bag.s = &s;
	bag.f = &f;
	(void)bag;
	return 0;
}
