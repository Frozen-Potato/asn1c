/*
 * A value beyond 64 bits of an INTEGER_t outside an extensible constraint is
 * an unconstrained integer after an extension bit of 1 (X.691 13.1, 11.8.3,
 * 11.4.6; KNOWN-ISSUES row 733). The expected octets are built here from the
 * text of 11.9 and compared with what UPER and APER write and read.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Small.h>
#include <Signed.h>
#include <Wide.h>
#include <Semi.h>
#include <Above.h>
#include <One.h>
#include <Closed.h>

#define	MAXV	40000

static uint8_t want[MAXV + 64], got[MAXV + 64];

/* X.691 11.9: the length determinants and fragments of n octets */
static size_t
with_length(uint8_t *out, const uint8_t *v, size_t n) {
	size_t o = 0;
	while(n >= 16384) {
		size_t m = n / 16384 > 4 ? 4 : n / 16384;
		out[o++] = 0xc0 | m;
		memcpy(out + o, v, m * 16384);
		o += m * 16384; v += m * 16384; n -= m * 16384;
	}
	if(n < 128) {
		out[o++] = n;
	} else {
		out[o++] = 0x80 | (n >> 8);
		out[o++] = n & 0xff;
	}
	if(n) memcpy(out + o, v, n);
	return o + n;
}

/* The extension bit 1 and the unconstrained integer; returns the octets */
static size_t
expect(int aligned, const uint8_t *v, size_t n) {
	size_t len = with_length(got, v, n);	/* got: scratch */
	size_t i;
	if(aligned) {
		want[0] = 0x80;
		memcpy(want + 1, got, len);
		return len + 1;
	}
	want[0] = 0x80 | (got[0] >> 1);
	for(i = 1; i < len; i++)
		want[i] = (uint8_t)((got[i - 1] << 7) | (got[i] >> 1));
	want[len] = (uint8_t)(got[len - 1] << 7);
	return len + 1;
}

static void
check(const asn_TYPE_descriptor_t *td, const uint8_t *v, size_t n) {
	static const enum asn_transfer_syntax ats[2] =
		{ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER};
	int a;
	INTEGER_t st;

	memset(&st, 0, sizeof(st));
	st.buf = malloc(n);
	memcpy(st.buf, v, n);
	st.size = n;
	for(a = 0; a < 2; a++) {
		asn_enc_rval_t er;
		asn_dec_rval_t rv;
		size_t len = expect(a, v, n), k, step;
		void *p = 0;

		er = asn_encode_to_buffer(0, ats[a], td, &st, got, sizeof(got));
		if(er.encoded != (ssize_t)len || memcmp(got, want, len)) {
			fprintf(stderr, "%s, %zu octets, %s: %zd not %zu\n", td->name,
				n, a ? "APER" : "UPER", er.encoded, len);
			assert(!"encoding");
		}
		rv = asn_decode(0, ats[a], td, &p, want, len);
		assert(rv.code == RC_OK && rv.consumed == len);
		assert(((INTEGER_t *)p)->size == n);
		assert(!memcmp(((INTEGER_t *)p)->buf, v, n));
		ASN_STRUCT_FREE(*td, p);
		step = len > 100 ? len / 37 + 1 : 1;
		for(k = 0; k < len; k += step) {
			p = 0;
			rv = asn_decode(0, ats[a], td, &p, want, k);
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(*td, p);
		}
		p = 0;
		rv = asn_decode(0, ats[a], td, &p, want, len - 1);
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(*td, p);
	}
	free(st.buf);
}

static void
refused(const asn_TYPE_descriptor_t *td, const uint8_t *v, size_t n) {
	INTEGER_t st;
	memset(&st, 0, sizeof(st));
	st.buf = (uint8_t *)v;
	st.size = n;
	assert(asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, &st, got,
		sizeof(got)).encoded == -1);
	assert(asn_encode_to_buffer(0, ATS_ALIGNED_BASIC_PER, td, &st, got,
		sizeof(got)).encoded == -1);
}

int
main(void) {
	static const asn_TYPE_descriptor_t *roots[] = {
		&asn_DEF_Small, &asn_DEF_Signed, &asn_DEF_Wide, &asn_DEF_One};
	static const size_t sizes[] =
		{9, 16, 17, 127, 128, 16383, 16384, 16385, 32768};
	static const uint8_t p64[9] = {1};
	static const uint8_t m64[9] = {0xff};
	static const uint8_t p63[9] = {0, 0x80};
	static const uint8_t below[9] = {0xff, 0x7f};
	static uint8_t big[MAXV];
	size_t t, s;

	/* By hand: INTEGER (0..7, ...), 2^64 and -2^64 */
	assert(expect(0, p64, 9) == 11);
	assert(!memcmp(want, "\x84\x80\x80\0\0\0\0\0\0\0\0", 11));
	assert(expect(1, p64, 9) == 11);
	assert(!memcmp(want, "\x80\x09\x01\0\0\0\0\0\0\0\0", 11));
	assert(expect(0, m64, 9) == 11);
	assert(!memcmp(want, "\x84\xff\x80\0\0\0\0\0\0\0\0", 11));

	for(t = 0; t < sizeof(roots) / sizeof(roots[0]); t++) {
		check(roots[t], p64, 9);
		check(roots[t], m64, 9);
		check(roots[t], below, 9);
		for(s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
			size_t n = sizes[s], i;
			for(i = 0; i < n; i++) big[i] = (uint8_t)(i * 7 + 3);
			big[0] = 0x01;
			check(roots[t], big, n);
			big[0] = 0xfe;
			check(roots[t], big, n);
		}
	}
	/* 2^63: beyond a signed root, inside 0..2^64-1 */
	check(&asn_DEF_Small, p63, 9);
	check(&asn_DEF_Signed, p63, 9);
	/* Semi-constrained: below the lower bound, of any size */
	check(&asn_DEF_Semi, m64, 9);
	check(&asn_DEF_Above, m64, 9);
	/* Not extensible: refused, as before */
	refused(&asn_DEF_Closed, p64, 9);
	refused(&asn_DEF_Closed, m64, 9);

	return 0;
}
