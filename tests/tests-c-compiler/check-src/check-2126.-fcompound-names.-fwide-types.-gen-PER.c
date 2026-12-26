/*
 * UPER and APER write an unconstrained INTEGER, or one outside an extensible
 * root, in the minimum number of octets (X.691 11.4.6, 11.8.3, 13.1),
 * whatever the INTEGER_t holds (KNOWN-ISSUES row 757).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <I.h>
#include <X.h>

static void
enc(const asn_TYPE_descriptor_t *td, int aligned, const void *in, size_t n,
    const void *want, size_t len) {
	INTEGER_t st;
	uint8_t out[32];
	asn_enc_rval_t er;

	memset(&st, 0, sizeof(st));
	st.buf = (uint8_t *)in;
	st.size = n;
	er = asn_encode_to_buffer(0, aligned ? ATS_ALIGNED_BASIC_PER
		: ATS_UNALIGNED_BASIC_PER, td, &st, out, sizeof(out));
	if(er.encoded != (ssize_t)len || memcmp(out, want, len)) {
		fprintf(stderr, "%s %d: %zd octets %02x %02x %02x\n", td->name,
			aligned, er.encoded, out[0], out[1], out[2]);
		assert(!"encoding");
	}
}

#define	ENC(T, in, want)	do {					\
		enc(&asn_DEF_##T, 0, in, sizeof(in) - 1, want,		\
			sizeof(want) - 1);				\
		enc(&asn_DEF_##T, 1, in, sizeof(in) - 1, want,		\
			sizeof(want) - 1);				\
	} while(0)

int
main(void) {
	ENC(I, "\x00\x01", "\x01\x01");
	ENC(I, "\x00\x00\x00", "\x01\x00");
	ENC(I, "\xff\xff", "\x01\xff");
	ENC(I, "\xff\xff\x7f", "\x02\xff\x7f");
	ENC(I, "\x00\x00\x80", "\x02\x00\x80");
	ENC(I, "\x00\x80", "\x02\x00\x80");
	/* the extension bit and the same octets */
	enc(&asn_DEF_X, 1, "\x00\x00\x64", 3, "\x80\x01\x64", 3);
	enc(&asn_DEF_X, 0, "\x00\x00\x64", 3, "\x80\xb2\x00", 3);

	return 0;
}
