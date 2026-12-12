/*
 * PER and OER of an INTEGER whose bounds, or whose offset from the lower
 * bound, do not fit 64 bits:
 *  - X.691 13.2.2: a constrained whole number (11.5.6 range bits, 11.5.7.1 -
 *    11.5.7.4 aligned forms, indefinite length case above 64K) of any range;
 *  - X.691 13.2.3: a semi-constrained whole number (11.7), the offset from
 *    the lower bound in the minimum number of octets, of any size;
 *  - X.696 10: the OER forms of the same types.
 * The bytes are those of asn1tools 0.169.0 (its semi-constrained PER ignores
 * the lower bound, so those were computed by hand from 11.7).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <string.h>
#include <assert.h>

#include <OCTET_STRING.h>
#include <asn_random_fill.h>
#include <T.h>
#include <U.h>
#include <Big.h>
#include <BigNeg.h>
#include <BigExt.h>
#include <Near.h>
#include <Near256.h>
#include <Near1k.h>
#include <One.h>
#include <Mixed.h>
#include <SemiBig.h>
#include <Semi2.h>
#include <Semi3.h>
#include <Wide2.h>
#include <Wide3.h>

#define SETINT(p, b, n) \
	OCTET_STRING_fromBuf((OCTET_STRING_t *)(p), (const char *)(b), (n))

typedef struct {
	const asn_TYPE_descriptor_t *td;
	const char *name;
	uint8_t value[17];	/* two's complement, big endian */
	size_t value_len;
	const char *uper;
	const char *aper;
	const char *oer;
} testcase_t;

static const testcase_t cases[] = {
	{ &asn_DEF_Big, "Big", {0x00}, 1, "000000000000000000", "0000", "0100" },
	{ &asn_DEF_Big, "Big", {0x01}, 1, "000000000000000020", "0001", "0101" },
	{ &asn_DEF_Big, "Big", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x00}, 9, "ad78ebc5ac62000000", "80056bc75e2d63100000", "09056bc75e2d63100000" },
	{ &asn_DEF_Big, "Big", {0x00, 0xab, 0x54, 0xa9, 0x8c, 0xeb, 0x1f, 0x0a, 0xd2}, 9, "156a95319d63e15a40", "70ab54a98ceb1f0ad2", "08ab54a98ceb1f0ad2" },
	{ &asn_DEF_BigNeg, "BigNeg", {0xfa, 0x94, 0x38, 0xa1, 0xd2, 0x9c, 0xf0, 0x00, 0x00}, 9, "000000000000000000", "0000", "09fa9438a1d29cf00000" },
	{ &asn_DEF_BigNeg, "BigNeg", {0x00}, 1, "56bc75e2d631000000", "80056bc75e2d63100000", "0100" },
	{ &asn_DEF_BigNeg, "BigNeg", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x0f, 0xff, 0xff}, 9, "ad78ebc5ac61fffff0", "800ad78ebc5ac61fffff", "09056bc75e2d630fffff" },
	{ &asn_DEF_BigExt, "BigExt", {0x05}, 1, "000000000000000050", "0005", "0105" },
	{ &asn_DEF_BigExt, "BigExt", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x01}, 9, "8482b5e3af16b188000080", "8009056bc75e2d63100001", "09056bc75e2d63100001" },
	{ &asn_DEF_BigExt, "BigExt", {0xff}, 1, "80ff80", "8001ff", "01ff" },
	{ &asn_DEF_Near, "Near", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x03}, 9, "60", "60", "09056bc75e2d63100003" },
	{ &asn_DEF_Near256, "Near256", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0xc8}, 9, "c8", "c8", "09056bc75e2d631000c8" },
	{ &asn_DEF_Near256, "Near256", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x00}, 9, "00", "00", "09056bc75e2d63100000" },
	{ &asn_DEF_Near1k, "Near1k", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x03, 0xe7}, 9, "f9c0", "03e7", "09056bc75e2d631003e7" },
	{ &asn_DEF_Mixed, "Mixed", {0xfb}, 1, "000000000000000000", "0000", "01fb" },
	{ &asn_DEF_Mixed, "Mixed", {0x00}, 1, "000000000000000280", "0005", "0100" },
	{ &asn_DEF_Mixed, "Mixed", {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 9, "800000000000000280", "80010000000000000005", "09010000000000000000" },
	{ &asn_DEF_SemiBig, "SemiBig", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x00}, 9, "0100", "0100", "09056bc75e2d63100000" },
	{ &asn_DEF_SemiBig, "SemiBig", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x07}, 9, "0107", "0107", "09056bc75e2d63100007" },
	{ &asn_DEF_SemiBig, "SemiBig", {0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff}, 17, "10fffffffffffffffa9438a1d29cefffff", "10fffffffffffffffa9438a1d29cefffff", "10ffffffffffffffffffffffffffffffff" },
	{ &asn_DEF_Semi2, "Semi2", {0x01, 0x00, 0x00, 0x00, 0x00}, 5, "0100", "0100", "050100000000" },
	{ &asn_DEF_Semi2, "Semi2", {0x01, 0x00, 0x00, 0x00, 0x07}, 5, "0107", "0107", "050100000007" },
	{ &asn_DEF_Semi2, "Semi2", {0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00}, 9, "09010000000000000000", "09010000000000000000", "09010000000100000000" },
	{ &asn_DEF_Semi2, "Semi2", {0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 9, "093fffffffff00000000", "093fffffffff00000000", "09400000000000000000" },
	{ &asn_DEF_Semi3, "Semi3", {0xff, 0x7f, 0xff, 0xff, 0xff}, 5, "0100", "0100", "05ff7fffffff" },
	{ &asn_DEF_Semi3, "Semi3", {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 9, "09010000000080000001", "09010000000080000001", "09010000000000000000" },
	{ &asn_DEF_Semi3, "Semi3", {0x00, 0xff, 0xff, 0xff, 0xff, 0x7f, 0xff, 0xff, 0xff}, 9, "09010000000000000000", "09010000000000000000", "0900ffffffff7fffffff" },
	{ &asn_DEF_Semi3, "Semi3", {0x00}, 1, "0480000001", "0480000001", "0100" },
	{ &asn_DEF_Semi3, "Semi3", {0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03}, 9, "09020000000080000004", "09020000000080000004", "09020000000000000003" },
	{ &asn_DEF_Wide2, "Wide2", {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, 10, "80000000000000000000", "9001000000000000000000", "0a01000000000000000000" },
	{ &asn_DEF_Wide2, "Wide2", {0x05}, 1, "00000000000000000280", "0005", "0105" },
	{ &asn_DEF_Wide3, "Wide3", {0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff}, 16, "fffffffffffffffffffffffffffffffe", "f07fffffffffffffffffffffffffffffff", "107fffffffffffffffffffffffffffffff" },
	{ &asn_DEF_Wide3, "Wide3", {0x07}, 1, "0000000000000000000000000000000e", "0007", "0107" },
	{ &asn_DEF_One, "One", {0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x00}, 9, "", "", "09056bc75e2d63100000" },
};

static size_t
from_hex(const char *hex, uint8_t *out) {
	size_t n = 0;
	while(hex[0] && hex[1]) {
		unsigned int v;
		char two[3];
		two[0] = hex[0]; two[1] = hex[1]; two[2] = 0;
		v = (unsigned int)strtoul(two, 0, 16);
		out[n++] = (uint8_t)v;
		hex += 2;
	}
	return n;
}

typedef enum { K_UPER, K_APER, K_OER } kind_e;

static asn_enc_rval_t
encode_as(kind_e k, const asn_TYPE_descriptor_t *td, const void *p, void *b,
          size_t s) {
	switch(k) {
	case K_UPER: return uper_encode_to_buffer(td, 0, p, b, s);
	case K_APER: return aper_encode_to_buffer(td, 0, p, b, s);
	default: return oer_encode_to_buffer(td, 0, p, b, s);
	}
}

static asn_dec_rval_t
decode_as(kind_e k, const asn_TYPE_descriptor_t *td, void **p,
          const void *b, size_t s) {
	switch(k) {
	case K_UPER: return uper_decode_complete(0, td, p, b, s);
	case K_APER: return aper_decode_complete(0, td, p, b, s);
	default: return oer_decode(0, td, p, b, s);
	}
}

static void
check_one(const testcase_t *c, kind_e k, const char *expect) {
	static const char *const kn[] = { "uper", "aper", "oer" };
	INTEGER_t in;
	INTEGER_t *out = 0;
	uint8_t want[64], buf[64];
	size_t want_len = from_hex(expect, want);
	asn_enc_rval_t er;
	asn_dec_rval_t dr;

	memset(&in, 0, sizeof(in));
	in.buf = (uint8_t *)malloc(c->value_len + 1);
	assert(in.buf);
	memcpy(in.buf, c->value, c->value_len);
	in.buf[c->value_len] = 0;
	in.size = c->value_len;

	memset(buf, 0, sizeof(buf));
	er = encode_as(k, c->td, &in, buf, sizeof(buf));
	fprintf(stderr, "%s %s: encoded %ld, want %s\n", c->name, kn[k],
	        (long)er.encoded, expect);
	assert(er.encoded >= 0);
	if(k == K_OER)
		assert((size_t)er.encoded == want_len);
	else
		assert((size_t)(er.encoded + 7) / 8 == want_len);
	assert(memcmp(buf, want, want_len) == 0);

	if(want_len) {
		dr = decode_as(k, c->td, (void **)&out, buf, want_len);
		assert(dr.code == RC_OK);
		assert(out->size == c->value_len);
		assert(memcmp(out->buf, c->value, c->value_len) == 0);
		ASN_STRUCT_FREE(*c->td, out);
	}
	free(in.buf);
}

/* A value outside a non-extensible constraint is not encoded */
static void
check_refused(const asn_TYPE_descriptor_t *td, const uint8_t *v, size_t n) {
	INTEGER_t in;
	uint8_t buf[64];
	asn_enc_rval_t er;

	memset(&in, 0, sizeof(in));
	in.buf = (uint8_t *)malloc(n + 1);
	assert(in.buf);
	memcpy(in.buf, v, n);
	in.size = n;
	er = uper_encode_to_buffer(td, 0, &in, buf, sizeof(buf));
	assert(er.encoded < 0);
	er = aper_encode_to_buffer(td, 0, &in, buf, sizeof(buf));
	assert(er.encoded < 0);
	free(in.buf);
}

int
main(void) {
	size_t i;
	/* 10^20 + 1 and -(10^20) - 1, 2^72 + 1 */
	static const uint8_t over_big[] = { 0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x01 };
	static const uint8_t under_big[] = { 0xfa, 0x94, 0x38, 0xa1, 0xd2, 0x9c, 0xef, 0xff, 0xff };
	static const uint8_t under_big_pos[] = { 0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x0f, 0xff, 0xff };
	static const uint8_t minus_one[] = { 0xff };
	static const uint8_t over_wide2[] = { 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01 };
	static const uint8_t over_near[] = { 0x05, 0x6b, 0xc7, 0x5e, 0x2d, 0x63, 0x10, 0x00, 0x06 };

	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		check_one(&cases[i], K_UPER, cases[i].uper);
		check_one(&cases[i], K_APER, cases[i].aper);
		check_one(&cases[i], K_OER, cases[i].oer);
	}

	check_refused(&asn_DEF_Big, over_big, sizeof(over_big));
	check_refused(&asn_DEF_Big, minus_one, sizeof(minus_one));
	check_refused(&asn_DEF_BigNeg, over_big, sizeof(over_big));
	check_refused(&asn_DEF_BigNeg, under_big, sizeof(under_big));
	check_refused(&asn_DEF_Near, over_near, sizeof(over_near));
	check_refused(&asn_DEF_Near, minus_one, sizeof(minus_one));
	check_refused(&asn_DEF_Wide2, over_wide2, sizeof(over_wide2));
	check_refused(&asn_DEF_Semi2, minus_one, sizeof(minus_one));
	check_refused(&asn_DEF_SemiBig, minus_one, sizeof(minus_one));

	/* A SEQUENCE with the types, all codecs */
	{
		T_t t, *out = 0;
		uint8_t buf[128];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		int k;

		memset(&t, 0, sizeof(t));
		t.b = 1;
		assert(asn_uint642INTEGER(&t.semi, 4294967296ULL + 12) == 0);
		assert(SETINT(&t.big, (const char *)over_big, sizeof(over_big) - 1) == 0);
		assert(SETINT(&t.neg, under_big_pos, sizeof(under_big_pos)) == 0);
		t.ext = (BigExt_t *)calloc(1, sizeof(*t.ext));
		assert(t.ext);
		assert(SETINT(t.ext, (const char *)over_big, sizeof(over_big)) == 0);
		for(k = K_UPER; k <= K_OER; k++) {
			er = encode_as((kind_e)k, &asn_DEF_T, &t, buf, sizeof(buf));
			assert(er.encoded > 0);
			dr = decode_as((kind_e)k, &asn_DEF_T, (void **)&out, buf,
			               k == K_OER ? (size_t)er.encoded
			                          : (size_t)(er.encoded + 7) / 8);
			assert(dr.code == RC_OK);
			assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, &t, out) == 0);
			ASN_STRUCT_FREE(asn_DEF_T, out);
			out = 0;
		}
		ASN_STRUCT_RESET(asn_DEF_T, &t);
	}

	/* Inline members: bounds beyond 64 bits */
	{
		static const uint8_t two72[] = { 0x01, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
		U_t u, *out = 0;
		uint8_t buf[128];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		INTEGER_t *e;
		int k;

		memset(&u, 0, sizeof(u));
		assert(SETINT(&u.a, over_big, sizeof(over_big) - 1) == 0);
		u.b = (INTEGER_t *)calloc(1, sizeof(*u.b));
		assert(u.b);
		assert(SETINT(u.b, minus_one, 1) == 0);
		u.c.present = c_PR_x;
		assert(SETINT(&u.c.choice.x, over_big, sizeof(over_big)) == 0);
		e = (INTEGER_t *)calloc(1, sizeof(*e));
		assert(e);
		assert(SETINT(e, two72, sizeof(two72)) == 0);
		assert(ASN_SEQUENCE_ADD(&u.d.list, e) == 0);
		for(k = K_UPER; k <= K_OER; k++) {
			er = encode_as((kind_e)k, &asn_DEF_U, &u, buf, sizeof(buf));
			assert(er.encoded > 0);
			dr = decode_as((kind_e)k, &asn_DEF_U, (void **)&out, buf,
			               k == K_OER ? (size_t)er.encoded
			                          : (size_t)(er.encoded + 7) / 8);
			assert(dr.code == RC_OK);
			assert(asn_DEF_U.op->compare_struct(&asn_DEF_U, &u, out) == 0);
			ASN_STRUCT_FREE(asn_DEF_U, out);
			out = 0;
		}
		ASN_STRUCT_RESET(asn_DEF_U, &u);
	}

	/* Random fill draws from the range of a bound beyond 64 bits */
	{
		const asn_TYPE_descriptor_t *tds[] = {
			&asn_DEF_Big, &asn_DEF_BigNeg, &asn_DEF_BigExt,
			&asn_DEF_Near, &asn_DEF_Near256, &asn_DEF_Near1k,
			&asn_DEF_One, &asn_DEF_Mixed, &asn_DEF_SemiBig,
			&asn_DEF_Semi2, &asn_DEF_Semi3, &asn_DEF_Wide2,
			&asn_DEF_Wide3, &asn_DEF_U
		};
		size_t t;
		int round;

		for(t = 0; t < sizeof(tds) / sizeof(tds[0]); t++) {
			for(round = 0; round < 50; round++) {
				void *p = 0;
				uint8_t buf[4096];
				asn_enc_rval_t er;
				asn_dec_rval_t dr;
				void *back = 0;
				char errbuf[128];
				size_t errlen = sizeof(errbuf);
				int rr = asn_random_fill(tds[t], &p, 100);
				assert(rr == 0 || rr == -1);
				if(rr != 0 || !p) continue;
				assert(asn_check_constraints(tds[t], p, errbuf, &errlen) == 0);
				er = uper_encode_to_buffer(tds[t], 0, p, buf, sizeof(buf));
				assert(er.encoded >= 0);
				if(er.encoded == 0) {	/* a range of one value */
					ASN_STRUCT_FREE(*tds[t], p);
					continue;
				}
				dr = uper_decode_complete(0, tds[t], &back, buf,
				                          (size_t)(er.encoded + 7) / 8);
				assert(dr.code == RC_OK);
				assert(tds[t]->op->compare_struct(tds[t], p, back) == 0);
				ASN_STRUCT_FREE(*tds[t], back);
				ASN_STRUCT_FREE(*tds[t], p);
			}
		}
	}
	return 0;
}
