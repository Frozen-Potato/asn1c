/*
 * KNOWN-ISSUES rows 775 and 745: names inside an imported CHOICE value, and a
 * DEFAULT naming a value of an identical CHOICE type.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>

static const enum asn_transfer_syntax rules[] = {
	ATS_DER, ATS_BER, ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_OER,
	ATS_CANONICAL_OER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER
};

static void
encodes(const T_t *t, enum asn_transfer_syntax rule, const void *want,
		size_t size) {
	unsigned char buf[2048];
	asn_enc_rval_t er = asn_encode_to_buffer(0, rule, &asn_DEF_T, t, buf,
		sizeof(buf));
	assert(er.encoded == (ssize_t)size && !memcmp(buf, want, size));
}

static void
round_trips(const T_t *t, const unsigned char *der, size_t der_size) {
	unsigned char buf[2048];
	size_t i;

	for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
		T_t *back = 0;
		asn_dec_rval_t rv;
		asn_enc_rval_t er = asn_encode_to_buffer(0, rules[i], &asn_DEF_T,
			t, buf, sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded < sizeof(buf));
		rv = asn_decode(0, rules[i], &asn_DEF_T, (void **)&back, buf,
			er.encoded);
		assert(rv.code == RC_OK);
		encodes(back, ATS_DER, der, der_size);
		ASN_STRUCT_FREE(asn_DEF_T, back);
	}
}

int
main(void) {
	/* every member absent, z is [6] */
	static const unsigned char absent[] = { 0x30, 0x02, 0x86, 0x00 };
	static const unsigned char absent_uper[] = { 0x00 };
	static const unsigned char absent_oer[] = { 0x00 };
	/* m1 = t : { a 9 } is not the DEFAULT { a 5 } */
	static const unsigned char nine[] = { 0x30, 0x09, 0xa0, 0x05, 0xa0, 0x03,
		0x80, 0x01, 0x09, 0x86, 0x00 };
	static const unsigned char nine_uper[] = { 0x80, 0x01, 0x09 };
	static const unsigned char nine_oer[] = { 0x80, 0x80, 0x01, 0x09 };
	T_t *t = 0;
	asn_dec_rval_t rv;
	unsigned char jer[256];
	asn_enc_rval_t er;

	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, absent,
		sizeof(absent));
	assert(rv.code == RC_OK);
	/* x is 5 in the module which wrote d1, d2 and d6, 7 where g is */
	assert(t->m1 && t->m1->present == C_PR_t && t->m1->choice.t.a == 5);
	assert(t->m2 && t->m2->present == D_PR_u
		&& t->m2->choice.u.present == C_PR_t
		&& t->m2->choice.u.choice.t.a == 5);
	assert(t->m3 && t->m3->present == C_PR_t && t->m3->choice.t.a == 7);
	assert(t->m4 && t->m4->present == E_PR_l
		&& t->m4->choice.l.list.count == 2
		&& *t->m4->choice.l.list.array[0] == 5
		&& *t->m4->choice.l.list.array[1] == 5);
	assert(t->m5 && t->m5->present == Own_PR_t && t->m5->choice.t.a == 5);
	assert(t->m6 && t->m6->present == Own_PR_t && t->m6->choice.t.a == 5);

	encodes(t, ATS_DER, absent, sizeof(absent));
	encodes(t, ATS_UNALIGNED_BASIC_PER, absent_uper, sizeof(absent_uper));
	encodes(t, ATS_CANONICAL_OER, absent_oer, sizeof(absent_oer));
	er = asn_encode_to_buffer(0, ATS_JER_MINIFIED, &asn_DEF_T, t, jer,
		sizeof(jer));
	assert(er.encoded > 0 && (size_t)er.encoded < sizeof(jer));
	jer[er.encoded] = 0;
	assert(!strstr((char *)jer, "\"m1\"") && !strstr((char *)jer, "\"m6\""));
	round_trips(t, absent, sizeof(absent));

	t->m1->choice.t.a = 9;
	encodes(t, ATS_DER, nine, sizeof(nine));
	encodes(t, ATS_UNALIGNED_BASIC_PER, nine_uper, sizeof(nine_uper));
	encodes(t, ATS_CANONICAL_OER, nine_oer, sizeof(nine_oer));
	round_trips(t, nine, sizeof(nine));

	ASN_STRUCT_FREE(asn_DEF_T, t);
	printf("OK\n");
	return 0;
}
