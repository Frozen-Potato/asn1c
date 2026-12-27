#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Pairs2262.h>
#include <Loads2262.h>

static const uint8_t pairs_UPER[] = { 0xFE, 0x8D, 0x20, 0x28 };
static const uint8_t pairs_APER[] = { 0xC0, 0x03, 0xE8, 0xD2, 0x00, 0x05 };
static const uint8_t pairs_OER[] = { 0x03, 0x03, 0xE8, 0x01, 0x02, 0x09, 0x00, 0x05 };
static const uint8_t pairs_DER[] = { 0x30, 0x13, 0x80, 0x01, 0x03, 0x81, 0x02, 0x03, 0xE8, 0x82, 0x01, 0x01, 0x83, 0x01, 0x02, 0x84, 0x01, 0x09, 0x85, 0x01, 0x05 };
static const uint8_t bodies_UPER[] = { 0x80, 0xDC, 0x90 };
static const uint8_t bodies_APER[] = { 0x80, 0x01, 0xB9, 0x20 };
static const uint8_t bodies_OER[] = { 0x01, 0x01, 0x01, 0x05, 0x64, 0xFF };
static const uint8_t bodies_DER[] = { 0x30, 0x12, 0xA0, 0x08, 0x80, 0x01, 0x01, 0xA1, 0x03, 0x02, 0x01, 0x05, 0xA1, 0x06, 0x80, 0x01, 0x64, 0x81, 0x01, 0xFF };

static void
check(const asn_TYPE_descriptor_t *td, const void *st,
      enum asn_transfer_syntax syntax, const uint8_t *exp, size_t size) {
	uint8_t buf[128];
	void *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	er = asn_encode_to_buffer(0, syntax, td, st, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)size);
	assert(memcmp(buf, exp, size) == 0);
	rv = asn_decode(0, syntax, td, &back, exp, size);
	assert(rv.code == RC_OK && rv.consumed == size);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, back);
}

/* The text syntaxes: a round trip */
static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st,
           enum asn_transfer_syntax syntax) {
	uint8_t buf[512];
	void *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	er = asn_encode_to_buffer(0, syntax, td, st, buf, sizeof(buf));
	assert(er.encoded > 0 && er.encoded < (ssize_t)sizeof(buf));
	rv = asn_decode(0, syntax, td, &back, buf, er.encoded);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, back);
}

#define ALL(td, st, n) do { \
	check(td, st, ATS_UNALIGNED_BASIC_PER, n##_UPER, sizeof(n##_UPER)); \
	check(td, st, ATS_ALIGNED_BASIC_PER, n##_APER, sizeof(n##_APER)); \
	check(td, st, ATS_BASIC_OER, n##_OER, sizeof(n##_OER)); \
	check(td, st, ATS_DER, n##_DER, sizeof(n##_DER)); \
	round_trip(td, st, ATS_BASIC_XER); \
	round_trip(td, st, ATS_JER); \
} while(0)

int
main(void) {
	Pairs2262_t pairs;
	Loads2262_t bodies;
	/* the two types of each name are different types of their own */
	Mod2262A_Key2262_t a = 3;
	Mod2262B_Key2262_t b = 1000;

	memset(&pairs, 0, sizeof(pairs));
	pairs.a = a;
	pairs.b = b;
	pairs.x = 1;
	pairs.y = 2;
	pairs.m = 9;
	pairs.n = 5;
	ALL(&asn_DEF_Pairs2262, &pairs, pairs);
	assert(&asn_DEF_Mod2262A_Key2262 != &asn_DEF_Mod2262B_Key2262);
	assert(&asn_DEF_Mod2262A_Hue2262 != &asn_DEF_Mod2262B_Hue2262);
	assert(&asn_DEF_Mod2262A_Blend2262 != &asn_DEF_Mod2262B_Blend2262);

	memset(&bodies, 0, sizeof(bodies));
	bodies.s.m = 1;
	{
		asn_int_t *p = malloc(sizeof(*p));
		assert(p);
		*p = 5;
		ASN_SEQUENCE_ADD(&bodies.s.l.list, p);
	}
	bodies.t.m = 100;
	bodies.t.n = 1;
	ALL(&asn_DEF_Loads2262, &bodies, bodies);
	ASN_STRUCT_RESET(asn_DEF_Loads2262, &bodies);

	printf("2262: OK\n");
	return 0;
}
