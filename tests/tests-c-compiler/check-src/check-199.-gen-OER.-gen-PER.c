/*
 * INTEGER (0..MAX), a native asn_uint_t: the wire forms of values whose top
 * bit is set (>= 128, >= 2^63) in DER, OER, UPER and APER.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <limits.h>

#include <T.h>

static void
check(enum asn_transfer_syntax ts, asn_uint_t v, const char *want,
      size_t want_len) {
	uint8_t buf[32];
	T_t in = v, *out = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t dr;

	memset(buf, 0, sizeof(buf));
	er = asn_encode_to_buffer(0, ts, &asn_DEF_T, &in, buf, sizeof(buf));
	assert(er.encoded > 0);
	assert((size_t)er.encoded == want_len);
	assert(memcmp(buf, want, want_len) == 0);
	dr = asn_decode(0, ts, &asn_DEF_T, (void **)&out, buf, sizeof(buf));
	assert(dr.code == RC_OK);
	assert(*out == v);
	ASN_STRUCT_FREE(asn_DEF_T, out);
}

/* Decode a (non-minimal, legacy) encoding and expect the given value. */
static void
accept_legacy(enum asn_transfer_syntax ts, const char *wire, size_t len,
       asn_uint_t v) {
	uint8_t buf[32];
	T_t *out = 0;
	asn_dec_rval_t dr;

	memset(buf, 0, sizeof(buf));
	memcpy(buf, wire, len);
	dr = asn_decode(0, ts, &asn_DEF_T, (void **)&out, buf, sizeof(buf));
	assert(dr.code == RC_OK);
	assert(*out == v);
	ASN_STRUCT_FREE(asn_DEF_T, out);
}

int
main() {
	if(sizeof(long) < 8) return 0;

	check(ATS_DER, 5, "\x02\x01\x05", 3);
	check(ATS_DER, 200, "\x02\x02\x00\xc8", 4);
	check(ATS_DER, UINT64_C(1) << 63, "\x02\x09\x00\x80\0\0\0\0\0\0\0", 11);
	check(ATS_DER, ASN_UINT_MAX, "\x02\x09\x00\xff\xff\xff\xff\xff\xff\xff\xff", 11);

	check(ATS_BASIC_OER, 200, "\x01\xc8", 2);
	check(ATS_BASIC_OER, ASN_UINT_MAX, "\x08\xff\xff\xff\xff\xff\xff\xff\xff", 9);

	check(ATS_UNALIGNED_BASIC_PER, 5, "\x01\x05", 2);
	check(ATS_UNALIGNED_BASIC_PER, 128, "\x01\x80", 2);
	check(ATS_UNALIGNED_BASIC_PER, 200, "\x01\xc8", 2);
	check(ATS_UNALIGNED_BASIC_PER, 256, "\x02\x01\x00", 3);
	check(ATS_UNALIGNED_BASIC_PER, UINT64_C(1) << 63, "\x08\x80\0\0\0\0\0\0\0", 9);
	check(ATS_UNALIGNED_BASIC_PER, ASN_UINT_MAX, "\x08\xff\xff\xff\xff\xff\xff\xff\xff", 9);

	check(ATS_ALIGNED_BASIC_PER, 200, "\x01\xc8", 2);
	check(ATS_ALIGNED_BASIC_PER, ASN_UINT_MAX, "\x08\xff\xff\xff\xff\xff\xff\xff\xff", 9);

	accept_legacy(ATS_UNALIGNED_BASIC_PER, "\x02\x00\x80", 3, 128);
	accept_legacy(ATS_ALIGNED_BASIC_PER, "\x02\x00\x80", 3, 128);
	return 0;
}
