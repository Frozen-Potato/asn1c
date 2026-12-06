/*
 * INTEGER constraints at and beyond the 64-bit limits:
 *  - UPER/APER of INTEGER (0..18446744073709551615);
 *  - value checks of the lowest signed 64-bit bound and of values >= 2^63;
 *  - the PER table flag of the unsigned 64-bit range and its random fill.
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
#include <Un.h>
#include <T.h>
#include <OCTET_STRING.h>
#include <asn_random_fill.h>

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

/* XER text of a bare INTEGER of type `td` must decode (ok) or not (!ok) */
static void
xer_dec(const asn_TYPE_descriptor_t *td, const char *text, int ok) {
	char xml[96];
	void *p = 0;
	asn_dec_rval_t dr;

	snprintf(xml, sizeof(xml), "<%s>%s</%s>", td->name, text, td->name);
	dr = xer_decode(0, td, &p, xml, strlen(xml));
	fprintf(stderr, "XER %s: code %d\n", xml, (int)dr.code);
	assert((dr.code == RC_OK) == ok);
	ASN_STRUCT_FREE(*td, p);
}

/* XER text must decode to the exact unsigned value in an INTEGER_t */
static void
xer_dec_u64(const char *text, uint64_t expect) {
	char xml[96];
	INTEGER_t *p = 0;
	uintmax_t back = 0;
	asn_dec_rval_t dr;

	snprintf(xml, sizeof(xml), "<U64>%s</U64>", text);
	dr = xer_decode(0, &asn_DEF_U64, (void **)&p, xml, strlen(xml));
	assert(dr.code == RC_OK);
	assert(asn_INTEGER2umax(p, &back) == 0);
	assert(back == expect);
	assert(asn_check_constraints(&asn_DEF_U64, p, 0, 0) == 0);
	ASN_STRUCT_FREE(asn_DEF_U64, p);
}

static void
xer_test(void) {
	static const char *const bad[] = {"18446744073709551616", "-1",
	                                  "-9223372036854775808", "1x", ""};
	static const char *const bad_wide[] = {"1x", ""};
	size_t i;
	asn_uint_t *n = 0;
	asn_dec_rval_t dr;
	const char *x = "<Un>18446744073709551615</Un>";

	/* INTEGER_t with an unsigned 64-bit range */
	xer_dec_u64("0", 0);
	xer_dec_u64("9223372036854775807", 0x7fffffffffffffffull);
	xer_dec_u64("9223372036854775808", 0x8000000000000000ull);
	xer_dec_u64("18446744073709551615", 0xffffffffffffffffull);
	for(i = 0; i < NELEM(bad_wide); i++)
		xer_dec(&asn_DEF_U64, bad_wide[i], 0);
	/* An INTEGER_t is range-checked separately: it decodes, then fails */
	{
		INTEGER_t *q = 0;
		const char *neg = "<U64>-1</U64>";
		assert(xer_decode(0, &asn_DEF_U64, (void **)&q, neg, strlen(neg))
		           .code == RC_OK);
		assert(asn_check_constraints(&asn_DEF_U64, q, 0, 0) != 0);
		ASN_STRUCT_FREE(asn_DEF_U64, q);
	}
	/* X.693 on INTEGER: any decimal length decodes; the range check fails */
	{
		INTEGER_t *q = 0;
		const char *big = "<U64>18446744073709551616</U64>";
		assert(xer_decode(0, &asn_DEF_U64, (void **)&q, big, strlen(big))
		           .code == RC_OK);
		assert(asn_check_constraints(&asn_DEF_U64, q, 0, 0) != 0);
		ASN_STRUCT_FREE(asn_DEF_U64, q);
	}

	/* Native asn_uint_t */
	assert(sizeof(asn_uint_t) == 8);
	xer_dec(&asn_DEF_Un, "0", 1);
	xer_dec(&asn_DEF_Un, "9223372036854775807", 1);
	xer_dec(&asn_DEF_Un, "9223372036854775808", 1);
	for(i = 0; i < NELEM(bad); i++) xer_dec(&asn_DEF_Un, bad[i], 0);
	dr = xer_decode(0, &asn_DEF_Un, (void **)&n, x, strlen(x));
	assert(dr.code == RC_OK && n && *n == 0xffffffffffffffffull);
	ASN_STRUCT_FREE(asn_DEF_Un, n);

	/* Signed 64-bit values are unchanged */
	xer_dec(&asn_DEF_S64, "-9223372036854775808", 1);
	xer_dec(&asn_DEF_S64, "-1", 1);
	xer_dec(&asn_DEF_S64, "9223372036854775807", 1);
	{	/* Below the range: decodes (X.693), then the constraint fails */
		INTEGER_t *q = 0;
		const char *low = "<S64>-9223372036854775809</S64>";
		assert(xer_decode(0, &asn_DEF_S64, (void **)&q, low, strlen(low))
		           .code == RC_OK);
		assert(asn_check_constraints(&asn_DEF_S64, q, 0, 0) != 0);
		ASN_STRUCT_FREE(asn_DEF_S64, q);
	}
	{	/* Decodes as INTEGER_t, then the constraint check rejects it */
		INTEGER_t *q = 0;
		const char *big = "<S64>9223372036854775808</S64>";
		assert(xer_decode(0, &asn_DEF_S64, (void **)&q, big, strlen(big))
		           .code == RC_OK);
		assert(asn_check_constraints(&asn_DEF_S64, q, 0, 0) != 0);
		ASN_STRUCT_FREE(asn_DEF_S64, q);
	}

	/* An unsigned member of a SEQUENCE */
	{
		const char *t = "<T><u64>18446744073709551615</u64>"
		                "<neg>-1</neg><s64>-9223372036854775808</s64>"
		                "<un>9223372036854775808</un></T>";
		T_t *tp = 0;
		uintmax_t b = 0;
		dr = xer_decode(0, &asn_DEF_T, (void **)&tp, t, strlen(t));
		assert(dr.code == RC_OK && tp);
		assert(asn_INTEGER2umax(&tp->u64, &b) == 0
		       && b == 0xffffffffffffffffull);
		assert(tp->un == 0x8000000000000000ul);
		ASN_STRUCT_FREE(asn_DEF_T, tp);
	}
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

	xer_test();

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
	roundtrip_u(&asn_DEF_U64, uper_enc, "UPER", 1, 0,
	            "\x00\x00\x00\x00\x00\x00\x00\x00", 8);
	roundtrip_u(&asn_DEF_U64, uper_enc, "UPER", 1, 0x8000000000000000ull,
	            "\x80\x00\x00\x00\x00\x00\x00\x00", 8);
	roundtrip_u(&asn_DEF_U64, aper_enc, "APER", 1, 0, "\x00\x00", 2);
	roundtrip_u(&asn_DEF_U64, aper_enc, "APER", 1, 0x8000000000000000ull,
	            "\xe0\x80\x00\x00\x00\x00\x00\x00\x00", 9);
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
	assert(asn_int642INTEGER(&v, ASN_INT_MIN) == 0);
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
	assert(asn_int642INTEGER(&v, 0) == 0);
	assert(asn_check_constraints(&asn_DEF_Neg64, &v, 0, 0) == 0);
	assert(asn_int642INTEGER(&v, ASN_INT_MIN) == 0);
	assert(asn_check_constraints(&asn_DEF_Neg64, &v, 0, 0) == 0);
	assert(asn_int642INTEGER(&v, -1) == 0);
	assert(asn_check_constraints(&asn_DEF_Neg64, &v, 0, 0) == 0);
	assert(asn_int642INTEGER(&v, 1) == 0);
	assert(asn_check_constraints(&asn_DEF_Neg64, &v, 0, 0) != 0);
	ASN_STRUCT_RESET(asn_DEF_Neg64, &v);

	memset(&v, 0, sizeof(v));
	assert(asn_int642INTEGER(&v, 5) == 0);
	assert(asn_check_constraints(&asn_DEF_S64, &v, 0, 0) == 0);
	assert(asn_int642INTEGER(&v, ASN_INT_MIN) == 0);
	assert(asn_check_constraints(&asn_DEF_S64, &v, 0, 0) == 0);
	ASN_STRUCT_RESET(asn_DEF_S64, &v);

	/* The unsigned 64-bit range carries APC_UNSIGNED_BOUNDS, others do not. */
	{
		const asn_per_constraint_t *pc =
		    &asn_DEF_U64.encoding_constraints.per_constraints->value;
		assert(pc->flags == (APC_CONSTRAINED | APC_UNSIGNED_BOUNDS));
		assert(pc->lower_bound == 0);
		assert((asn_uint_t)pc->upper_bound == 0xffffffffffffffffull);
		pc = &asn_DEF_S64.encoding_constraints.per_constraints->value;
		assert(!(pc->flags & APC_UNSIGNED_BOUNDS));
		pc = &asn_DEF_Neg64.encoding_constraints.per_constraints->value;
		assert(!(pc->flags & APC_UNSIGNED_BOUNDS));
	}

	/* Random fill covers the whole unsigned range and stays within it. */
	{
		int big = 0, k;
#ifdef _WIN32
		srand(197);
#else
		srandom(197);
#endif
		for(k = 0; k < 20000; k++) {
			INTEGER_t *rv = 0;
			uint64_t u = 0;
			assert(asn_random_fill(&asn_DEF_U64, (void **)&rv, 64) == 0);
			assert(asn_check_constraints(&asn_DEF_U64, rv, 0, 0) == 0);
			assert(asn_INTEGER2uint64(rv, &u) == 0);
			if(u > 0x7fffffffffffffffull) big++;
			ASN_STRUCT_FREE(asn_DEF_U64, rv);
		}
		assert(big > 0);
		fprintf(stderr, "U64 random fill: %d of 20000 above INT64_MAX\n", big);
	}

	(void)er;
	return 0;
}
