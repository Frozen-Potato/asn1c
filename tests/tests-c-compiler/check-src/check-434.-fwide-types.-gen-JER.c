/*
 * The JER decoder reads back the JSON number that the encoder writes for a
 * base 2 REAL of any size (X.697 23.3): a binary exponent of 10^5 either way,
 * a mantissa of thousands of octets, a value of more than 53 bits that lies
 * within a double. The value read is the same base 2 value. A text that is
 * no base 2 value (a number that is not a dyadic fraction beyond a double)
 * or whose binary value would be out of proportion with its text is refused,
 * not read. See 434-real-jer-base2-any-size-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Big.h>

static REAL_t *
mk(int neg, long long e, const uint8_t *m, size_t n) {
	REAL_t *r = calloc(1, sizeof(*r));
	uint8_t hdr[16];
	size_t h = 0, el = 1, i;

	assert(r);
	while(el < 8) {
		long long lim = 1LL << (8 * el - 1);
		if(e >= -lim && e < lim) break;
		el++;
	}
	hdr[h++] = (uint8_t)(0x80 | (neg ? 0x40 : 0) | (el <= 3 ? el - 1 : 3));
	if(el > 3) hdr[h++] = (uint8_t)el;
	for(i = 0; i < el; i++)
		hdr[h++] = (uint8_t)(((unsigned long long)e >> (8 * (el - 1 - i))) & 0xff);
	r->buf = malloc(h + n + 1);
	assert(r->buf);
	memcpy(r->buf, hdr, h);
	memcpy(r->buf + h, m, n);
	r->buf[h + n] = 0;
	r->size = h + n;
	return r;
}

static void
roundtrip(const REAL_t *r, enum asn_transfer_syntax ats) {
	asn_encode_to_new_buffer_result_t e =
		asn_encode_to_new_buffer(0, ats, &asn_DEF_Big, r);
	REAL_t *back = 0;
	asn_dec_rval_t rv;

	assert(e.buffer && e.result.encoded > 0);
	rv = asn_decode(0, ATS_JER, &asn_DEF_Big, (void **)&back, e.buffer,
	                (size_t)e.result.encoded);
	assert(rv.code == RC_OK);
	assert(asn_REAL_is_base2(back));
	assert(REAL_compare(&asn_DEF_Big, r, back) == 0);
	ASN_STRUCT_FREE(asn_DEF_Big, back);
	free(e.buffer);
}

/* a JSON text decoded: the value or NULL */
static REAL_t *
decode(const char *text, asn_dec_rval_t *rv) {
	REAL_t *back = 0;
	*rv = asn_decode(0, ATS_JER, &asn_DEF_Big, (void **)&back, text, strlen(text));
	if(rv->code != RC_OK) {
		ASN_STRUCT_FREE(asn_DEF_Big, back);
		return NULL;
	}
	return back;
}

/* the JER text of a value */
static char *
text_of(const REAL_t *r) {
	asn_encode_to_new_buffer_result_t e =
		asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, &asn_DEF_Big, r);
	assert(e.buffer);
	return e.buffer;
}

int
main(void) {
	static const long long exps[] = {
		5, -5, 1023, 1024, -1074, -1075, 1100, -1100, 40000, -40000,
		40001, -40001, 100000, -100000, 300000, -300000
	};
	static const size_t lens[] = { 1, 2, 7, 8, 20, 130 };
	size_t i, j;
	uint8_t m[4096];
	REAL_t *r, *v;
	asn_dec_rval_t rv;
	char *t;

	for(i = 0; i < sizeof(m); i++) m[i] = (uint8_t)(i * 37 + 11);
	for(i = 0; i < sizeof(exps) / sizeof(exps[0]); i++) {
		for(j = 0; j < sizeof(lens) / sizeof(lens[0]); j++) {
			uint8_t mm[130];
			size_t n = lens[j];
			memcpy(mm, m, n);
			mm[0] = (uint8_t)(mm[0] | 0x80);
			mm[n - 1] = (uint8_t)(mm[n - 1] | 1);
			r = mk((int)((i + j) & 1), exps[i], mm, n);
			roundtrip(r, ATS_JER);
			roundtrip(r, ATS_JER_MINIFIED);
			ASN_STRUCT_FREE(asn_DEF_Big, r);
		}
	}

	/* a mantissa of 3000 octets, and a long one with a huge exponent */
	m[0] |= 0x80;
	m[2999] |= 1;
	r = mk(0, -123456, m, 3000);
	roundtrip(r, ATS_JER);
	ASN_STRUCT_FREE(asn_DEF_Big, r);
	r = mk(1, 77777, m, 3000);
	roundtrip(r, ATS_JER);
	ASN_STRUCT_FREE(asn_DEF_Big, r);

	/* more than 53 bits, within the range of a double: exact, not the double */
	{
		static const uint8_t b54[] = { 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01 };
		r = mk(0, 0, b54, sizeof(b54));	/* 2^53 + 1 */
		t = text_of(r);
		assert(strcmp(t, "9007199254740993.0") == 0);
		free(t);
		roundtrip(r, ATS_JER);
		ASN_STRUCT_FREE(asn_DEF_Big, r);
	}

	/* a text of trailing zeros: 10^1000 is 5^1000 x 2^1000 */
	v = decode("1e1000", &rv);
	assert(v && asn_REAL_is_base2(v));
	t = text_of(v);
	assert(strcmp(t, "1e1000") == 0);
	free(t);
	ASN_STRUCT_FREE(asn_DEF_Big, v);
	v = decode("-2.5e400", &rv);
	assert(v && asn_REAL_is_base2(v));
	ASN_STRUCT_FREE(asn_DEF_Big, v);
	/* 2^-1100 written out, a dyadic fraction beyond a double */
	r = mk(0, -1100, (const uint8_t *)"\x01", 1);
	t = text_of(r);
	v = decode(t, &rv);
	assert(v && REAL_compare(&asn_DEF_Big, r, v) == 0);
	free(t);
	ASN_STRUCT_FREE(asn_DEF_Big, v);
	ASN_STRUCT_FREE(asn_DEF_Big, r);

	/* no base 2 value: 10^-400 is no dyadic fraction */
	assert(decode("1e-400", &rv) == NULL);
	assert(decode("3.3e-500", &rv) == NULL);
	/* out of proportion with its text (the work is bounded by the text) */
	assert(decode("1e99999999999", &rv) == NULL);
	assert(decode("1e100000000", &rv) == NULL);
	assert(decode("1e-99999999999", &rv) == NULL);
	assert(decode("9e99999999999999999999999999", &rv) == NULL);

	/* a double stays the double it was */
	v = decode("1.7976931348623157e308", &rv);
	assert(v);
	t = text_of(v);
	assert(strcmp(t, "1.7976931348623157e308") == 0);
	free(t);
	ASN_STRUCT_FREE(asn_DEF_Big, v);
	v = decode("0.30000000000000004", &rv);
	assert(v);
	ASN_STRUCT_FREE(asn_DEF_Big, v);
	return 0;
}
