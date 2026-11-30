/*
 * INTEGER constraints at and beyond the 64-bit limits:
 *  - UPER/APER of INTEGER (0..18446744073709551615);
 *  - value checks of the lowest signed 64-bit bound and of values >= 2^63.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <string.h>
#include <assert.h>
#include <limits.h>

#include <U64.h>
#include <Neg64.h>
#include <S64.h>
#include <OCTET_STRING.h>

#define	NELEM(a)	(sizeof(a) / sizeof((a)[0]))

typedef asn_enc_rval_t (*enc_f)(const asn_TYPE_descriptor_t *, const void *,
                                void *, size_t);

static asn_enc_rval_t
oer_enc(const asn_TYPE_descriptor_t *td, const void *p, void *b, size_t s) {
	return oer_encode_to_buffer(td, 0, p, b, s);
}
static asn_enc_rval_t
uper_enc(const asn_TYPE_descriptor_t *td, const void *p, void *b, size_t s) {
	return uper_encode_to_buffer(td, 0, p, b, s);
}
static asn_enc_rval_t
aper_enc(const asn_TYPE_descriptor_t *td, const void *p, void *b, size_t s) {
	return aper_encode_to_buffer(td, 0, p, b, s);
}

/* Encode `value`, compare the bytes, decode back and compare the value */
static void
roundtrip_u(const asn_TYPE_descriptor_t *td, enc_f enc, const char *syntax,
            int unrebased, uint64_t value, const char *expect,
            size_t expect_len) {
	uint8_t buf[32];
	INTEGER_t in, *out = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	uintmax_t back = 0;

	memset(&in, 0, sizeof(in));
	assert(asn_uint642INTEGER(&in, value) == 0);

	memset(buf, 0, sizeof(buf));
	er = enc(td, &in, buf, sizeof(buf));
	fprintf(stderr, "%s %s %llu: encoded %zd bits/bytes\n", td->name, syntax,
	        (unsigned long long)value, (ssize_t)er.encoded);
	assert(er.encoded > 0);
	if(expect) {
		size_t n = unrebased ? (size_t)(er.encoded + 7) / 8
		                     : (size_t)er.encoded;
		assert(n == expect_len);
		assert(memcmp(buf, expect, expect_len) == 0);
	}

	if(!strcmp(syntax, "OER"))
		dr = oer_decode(0, td, (void **)&out, buf, sizeof(buf));
	else if(!strcmp(syntax, "UPER"))
		dr = uper_decode_complete(0, td, (void **)&out, buf, sizeof(buf));
	else
		dr = aper_decode_complete(0, td, (void **)&out, buf, sizeof(buf));
	assert(dr.code == RC_OK);
	assert(asn_INTEGER2umax(out, &back) == 0);
	assert(back == (uintmax_t)value);
	assert(asn_check_constraints(td, out, 0, 0) == 0);
	ASN_STRUCT_FREE(*td, out);
	ASN_STRUCT_RESET(*td, &in);
}

int
main() {
	static const uint64_t vals[] = {
		0, 5, 255, 0x80000000ull, 0x7fffffffffffffffull,
		0x8000000000000000ull, 0x8000000000000005ull,
		0xffffffffffffffffull
	};
	size_t i;
	uint8_t buf[32];
	INTEGER_t v;
	asn_enc_rval_t er;

	/* U64: every value round-trips in all three syntaxes. */
	for(i = 0; i < NELEM(vals); i++) {
		roundtrip_u(&asn_DEF_U64, oer_enc, "OER", 0, vals[i], 0, 0);
		roundtrip_u(&asn_DEF_U64, uper_enc, "UPER", 1, vals[i], 0, 0);
		roundtrip_u(&asn_DEF_U64, aper_enc, "APER", 1, vals[i], 0, 0);
	}
	/* Known wire forms */
	roundtrip_u(&asn_DEF_U64, oer_enc, "OER", 0, 5,
	            "\x00\x00\x00\x00\x00\x00\x00\x05", 8);
	roundtrip_u(&asn_DEF_U64, uper_enc, "UPER", 1, 5,
	            "\x00\x00\x00\x00\x00\x00\x00\x05", 8);
	roundtrip_u(&asn_DEF_U64, uper_enc, "UPER", 1, 0xffffffffffffffffull,
	            "\xff\xff\xff\xff\xff\xff\xff\xff", 8);
	roundtrip_u(&asn_DEF_U64, aper_enc, "APER", 1, 5, "\x00\x05", 2);
	roundtrip_u(&asn_DEF_U64, aper_enc, "APER", 1, 0x8000000000000005ull,
	            "\xe0\x80\x00\x00\x00\x00\x00\x00\x05", 9);

	/* A negative value is not in (0..2^64-1), whatever its low bits. */
	memset(&v, 0, sizeof(v));
	assert(asn_int642INTEGER(&v, -1) == 0);
	assert(uper_encode_to_buffer(&asn_DEF_U64, 0, &v, buf, sizeof(buf))
	           .encoded == -1);
	assert(aper_encode_to_buffer(&asn_DEF_U64, 0, &v, buf, sizeof(buf))
	           .encoded == -1);
	ASN_STRUCT_RESET(asn_DEF_U64, &v);

	/* asn_check_constraints() must not read a negative INTEGER_t as unsigned */
	memset(&v, 0, sizeof(v));
	assert(asn_int642INTEGER(&v, -1) == 0);
	assert(asn_check_constraints(&asn_DEF_U64, &v, 0, 0) != 0);
	assert(asn_int642INTEGER(&v, LONG_MIN) == 0);
	assert(asn_check_constraints(&asn_DEF_U64, &v, 0, 0) != 0);
	assert(asn_uint642INTEGER(&v, 0) == 0);
	assert(asn_check_constraints(&asn_DEF_U64, &v, 0, 0) == 0);
	assert(asn_uint642INTEGER(&v, 0x8000000000000000ull) == 0);
	assert(asn_check_constraints(&asn_DEF_U64, &v, 0, 0) == 0);
	assert(asn_uint642INTEGER(&v, 0xffffffffffffffffull) == 0);
	assert(asn_check_constraints(&asn_DEF_U64, &v, 0, 0) == 0);
	{	/* 2^64: nine octets 01 00.. 00 */
		static const uint8_t b[9] = {1, 0, 0, 0, 0, 0, 0, 0, 0};
		assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)&v, (const char *)b, 9) == 0);
		assert(asn_check_constraints(&asn_DEF_U64, &v, 0, 0) != 0);
	}
	ASN_STRUCT_RESET(asn_DEF_U64, &v);

	/* Constraint of (-2^63..0): the bound is a signed constant. */
	memset(&v, 0, sizeof(v));
	assert(asn_long2INTEGER(&v, 0) == 0);
	assert(asn_check_constraints(&asn_DEF_Neg64, &v, 0, 0) == 0);
	assert(asn_long2INTEGER(&v, LONG_MIN) == 0);
	assert(asn_check_constraints(&asn_DEF_Neg64, &v, 0, 0) == 0);
	assert(asn_long2INTEGER(&v, -1) == 0);
	assert(asn_check_constraints(&asn_DEF_Neg64, &v, 0, 0) == 0);
	assert(asn_long2INTEGER(&v, 1) == 0);
	assert(asn_check_constraints(&asn_DEF_Neg64, &v, 0, 0) != 0);
	ASN_STRUCT_RESET(asn_DEF_Neg64, &v);

	memset(&v, 0, sizeof(v));
	assert(asn_long2INTEGER(&v, 5) == 0);
	assert(asn_check_constraints(&asn_DEF_S64, &v, 0, 0) == 0);
	assert(asn_long2INTEGER(&v, LONG_MIN) == 0);
	assert(asn_check_constraints(&asn_DEF_S64, &v, 0, 0) == 0);
	ASN_STRUCT_RESET(asn_DEF_S64, &v);

	(void)er;
	return 0;
}
