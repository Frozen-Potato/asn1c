/*
 * Instances of a parameterized type which names a class field have their own
 * C types and their own ranges. The octets are made by hand (X.691, X.696).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>
#include <U.h>
#include <Q7.h>
#include <Q300.h>
#include <Q7b.h>
#include <E1.h>
#include <E2.h>
#include <S7.h>
#include <S50.h>
#include <R1.h>

/*
 * a=5, b=200, c=3, d=7, e={x 6}, f={x 33}
 * UPER: preamble 11, a 101, b 011001000, c 011, d 000000111, e 0000110,
 * f 0100001 (WITH COMPONENTS is not PER-visible: 7 bits, 0..100). APER: b and
 * d take two octets on an octet boundary (X.691 11.5.7). OER: preamble C0,
 * then one or two octets each.
 */
static const uint8_t uper[] = { 0xeb, 0x21, 0x81, 0xc3, 0x21 };
static const uint8_t aper[] = { 0xe8, 0x00, 0xc8, 0x60, 0x00, 0x07, 0x0c, 0x84 };
static const uint8_t oer[] = { 0xc0, 0x05, 0x00, 0xc8, 0x03, 0x00, 0x07,
							   0x06, 0x21 };

static void
round_trip(T_t *t, enum asn_transfer_syntax syntax, const uint8_t *want,
		   size_t want_size) {
	uint8_t buf[64];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	T_t *back = 0;

	er = asn_encode_to_buffer(0, syntax, &asn_DEF_T, t, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)want_size);
	assert(!memcmp(buf, want, want_size));
	rv = asn_decode(0, syntax, &asn_DEF_T, (void **)&back, buf, want_size);
	assert(rv.code == RC_OK && rv.consumed == want_size);
	assert(!asn_DEF_T.op->compare_struct(&asn_DEF_T, t, back));
	ASN_STRUCT_FREE(asn_DEF_T, back);
}

static int
valid(const asn_TYPE_descriptor_t *td, const void *sptr) {
	return asn_check_constraints(td, sptr, 0, 0) == 0;
}

int
main(void) {
	Q7_t c = 3;
	Q300_t d = 7;
	Q7b_t q = 8;
	Q300_t big = 300;
	R1_t r = 9;
	E1_t e1 = 1;	/* green */
	E2_t e2 = 2;	/* blue */
	S7_t s7;
	S50_t s50;
	T_t t;

	memset(&t, 0, sizeof(t));
	t.a = 5;
	t.b = 200;
	t.c = &c;
	t.d = &d;
	t.e.x = 6;
	t.f.x = 33;
	assert(valid(&asn_DEF_T, &t));
	round_trip(&t, ATS_UNALIGNED_BASIC_PER, uper, sizeof(uper));
	round_trip(&t, ATS_ALIGNED_BASIC_PER, aper, sizeof(aper));
	round_trip(&t, ATS_BASIC_OER, oer, sizeof(oer));

	assert(!valid(&asn_DEF_Q7b, &q));
	assert(!valid(&asn_DEF_Q7, &q));
	assert(valid(&asn_DEF_Q300, &q));
	assert(valid(&asn_DEF_Q300, &big));
	big = 301;
	assert(!valid(&asn_DEF_Q300, &big));
	assert(valid(&asn_DEF_R1, &r));
	r = 10;
	assert(!valid(&asn_DEF_R1, &r));
	assert(valid(&asn_DEF_E1, &e1));
	assert(!valid(&asn_DEF_E1, &e2));
	assert(valid(&asn_DEF_E2, &e2));
	assert(!valid(&asn_DEF_E2, &e1));
	memset(&s7, 0, sizeof(s7));
	memset(&s50, 0, sizeof(s50));
	/* the inner constraint of each instance (X.680 51.8.2) */
	s7.x = 7;
	s50.x = 50;
	assert(valid(&asn_DEF_S7, &s7));
	assert(valid(&asn_DEF_S50, &s50));
	s7.x = 8;
	s50.x = 51;
	assert(!valid(&asn_DEF_S7, &s7));
	assert(!valid(&asn_DEF_S50, &s50));
	return 0;
}
