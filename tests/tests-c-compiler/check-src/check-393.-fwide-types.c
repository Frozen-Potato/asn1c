/*
 * With -fwide-types a REAL DEFAULT { mantissa M, base 2, exponent E } is the
 * exact base 2 value, also beyond a double or with more bits than a double
 * holds (it was PLUS-INFINITY, or the rounded double), and a DEFAULT
 * { mantissa 1, base 10, exponent 400 } is 1E400: DER omits a member exactly
 * when it is that value (X.680 21.3, 21.5; X.690 11.5). See
 * 393-real-default-binary-exact-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>

#include <asn_application.h>
#include <Rec.h>

static void
set_octets(REAL_t *r, const uint8_t *o, size_t n) {
	free(r->buf);
	r->buf = malloc(n + 1);
	assert(r->buf);
	memcpy(r->buf, o, n);
	r->size = n;
}

static size_t
der_size(const Rec_t *rec, uint8_t *der, size_t n) {
	asn_enc_rval_t er = der_encode_to_buffer(&asn_DEF_Rec, rec, der, n);
	assert(er.encoded >= 2);
	return (size_t)er.encoded;
}

int
main(void) {
	/* 2^70 + 1 and 2^70 as base 2 values (X.690 8.5.7) */
	static const uint8_t two70p1[] = { 0x80, 0x00, 0x40, 0, 0, 0, 0, 0, 0, 0, 1 };
	static const uint8_t two70[] = { 0x80, 0x00, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 };
	Rec_t *rec = 0;
	const char *empty = "<Rec></Rec>";
	asn_dec_rval_t rv;
	uint8_t der[256];
	REAL_t v;

	rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_Rec, (void **)&rec, empty,
	                strlen(empty));
	assert(rv.code == RC_OK && rec && rec->a && rec->b && rec->c && rec->d);
	assert(asn_REAL_is_base2(rec->a) && asn_REAL_is_base2(rec->b));
	assert(asn_REAL_equals_decimal(rec->c, "1E400"));
	/* all defaults: nothing encoded */
	assert(der_size(rec, der, sizeof(der)) == 2);

	/* a: 2^5000, a base 2 value beyond a double */
	assert(rec->a->size == 4 && rec->a->buf[0] == 0x81 && rec->a->buf[1] == 0x13
	       && rec->a->buf[2] == 0x88 && rec->a->buf[3] == 0x01);
	/* PLUS-INFINITY is another value: it is written (it was the default) */
	assert(asn_double2REAL(rec->a, HUGE_VAL) == 0);
	assert(der_size(rec, der, sizeof(der)) > 2);
	/* 2^5000 written with an even mantissa (8.5.7) is the same value */
	{
		static const uint8_t even[] = { 0x81, 0x13, 0x87, 0x02 };
		set_octets(rec->a, even, sizeof(even));
		assert(der_size(rec, der, sizeof(der)) == 2);
	}

	/* b: 2^70 + 1 is not 2^70, which a double rounds to */
	set_octets(rec->b, two70p1, sizeof(two70p1));
	assert(der_size(rec, der, sizeof(der)) == 2);
	set_octets(rec->b, two70, sizeof(two70));
	assert(der_size(rec, der, sizeof(der)) > 2);
	assert(asn_double2REAL(rec->b, 1180591620717411303424.0) == 0);
	assert(der_size(rec, der, sizeof(der)) > 2);
	set_octets(rec->b, two70p1, sizeof(two70p1));
	assert(der_size(rec, der, sizeof(der)) == 2);

	/* c: the base 10 value 1E400 is omitted, PLUS-INFINITY is written */
	assert(asn_REAL_set_decimal(rec->c, "1E400", 5) == 0);
	assert(der_size(rec, der, sizeof(der)) == 2);
	assert(asn_REAL_set_decimal(rec->c, "1E401", 5) == 0);
	assert(der_size(rec, der, sizeof(der)) > 2);
	assert(asn_REAL_set_decimal(rec->c, "1E400", 5) == 0);
	assert(der_size(rec, der, sizeof(der)) == 2);
	memset(&v, 0, sizeof(v));
	assert(asn_double2REAL(&v, HUGE_VAL) == 0);
	free(rec->c->buf);
	*rec->c = v;
	assert(der_size(rec, der, sizeof(der)) > 2);

	/* d: -3 x 2^-2000 */
	assert(rec->d->buf[0] == 0xc1);
	ASN_STRUCT_FREE(asn_DEF_Rec, rec);
	return 0;
}
