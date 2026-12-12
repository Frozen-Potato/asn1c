/*
 * With -fwide-types DER, OER, UPER and APER write a binary REAL as the
 * canonical contents of X.690 11.3.1 (X.691 15.2, X.696 12.4): base 2, a
 * mantissa that is 0 or odd, F = 0, the shortest exponent and mantissa
 * octets, whatever base, scaling factor, mantissa and exponent octets the
 * value was received with. Values already canonical are written as they are;
 * decoding keeps the octets received. See 354-real-canonical-binary-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Any.h>

static Any_t *
raw(const char *contents, size_t n) {
	Any_t *p = calloc(1, sizeof(*p));
	assert(p);
	p->buf = calloc(1, n + 1);
	assert(p->buf);
	memcpy(p->buf, contents, n);
	p->size = n;
	return p;
}

/* The bytes of one transfer syntax: tl (09 and the length, or the length) */
static void
expect(const Any_t *p, enum asn_transfer_syntax ats, int with_tag,
       const char *want, size_t want_len) {
	uint8_t out[512], exp[512];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, &asn_DEF_Any, p, out,
	                                         sizeof(out));
	size_t n = 0;
	assert(want_len < 128);
	if(with_tag) exp[n++] = 0x09;
	exp[n++] = (uint8_t)want_len;
	memcpy(exp + n, want, want_len);
	n += want_len;
	if(er.encoded != (ssize_t)n || memcmp(out, exp, n)) {
		size_t i;
		fprintf(stderr, "syntax %d: got", (int)ats);
		for(i = 0; er.encoded > 0 && i < (size_t)er.encoded; i++)
			fprintf(stderr, " %02x", out[i]);
		fprintf(stderr, ", want");
		for(i = 0; i < n; i++) fprintf(stderr, " %02x", exp[i]);
		fprintf(stderr, "\n");
		abort();
	}
}

#define ALL(in, want) do { \
	Any_t *p_ = raw(in, sizeof(in) - 1); \
	expect(p_, ATS_DER, 1, want, sizeof(want) - 1); \
	expect(p_, ATS_BASIC_OER, 0, want, sizeof(want) - 1); \
	expect(p_, ATS_CANONICAL_OER, 0, want, sizeof(want) - 1); \
	expect(p_, ATS_UNALIGNED_BASIC_PER, 0, want, sizeof(want) - 1); \
	expect(p_, ATS_ALIGNED_BASIC_PER, 0, want, sizeof(want) - 1); \
	ASN_STRUCT_FREE(asn_DEF_Any, p_); \
} while(0)

int
main(void) {
	/* even mantissa: 6 x 2^0 and 3 x 2^1 are one value, one encoding */
	ALL("\x80\x00\x06", "\x80\x01\x03");
	ALL("\x80\x01\x03", "\x80\x01\x03");
	ALL("\x80\x00\x0c", "\x80\x02\x03");
	ALL("\x80\xff\x06", "\x80\x00\x03");
	/* base 8 and base 16 are encoding choices of a base 2 value */
	ALL("\x90\x00\x03", "\x80\x00\x03");
	ALL("\x90\x01\x03", "\x80\x03\x03");
	ALL("\xa0\x01\x01", "\x80\x04\x01");
	ALL("\xa1\xff\xff\x01", "\x80\xfc\x01");
	/* the binary scaling factor F */
	ALL("\x84\x00\x03", "\x80\x01\x03");
	ALL("\x8c\x00\x01", "\x80\x03\x01");
	ALL("\x94\x00\x03", "\x80\x01\x03");
	ALL("\xac\x02\x03", "\x80\x0b\x03");
	/* negative */
	ALL("\xc0\x00\x06", "\xc0\x01\x03");
	ALL("\xc0\x01\x03", "\xc0\x01\x03");
	ALL("\xd0\x00\x05", "\xc0\x00\x05");
	/* exponent and mantissa octets that are not the shortest */
	ALL("\x81\x00\x00\x03", "\x80\x00\x03");
	ALL("\x81\xff\xff\x03", "\x80\xff\x03");
	ALL("\x82\x00\x00\x01\x03", "\x80\x01\x03");
	ALL("\x82\xff\xff\x7f\x03", "\x81\xff\x7f\x03");
	ALL("\x82\x00\x00\x80\x03", "\x81\x00\x80\x03");
	ALL("\x83\x02\x00\x05\x07", "\x80\x05\x07");
	ALL("\x80\x00\x00\x00\x03", "\x80\x00\x03");
	ALL("\x80\x00\x00\x00\x00\x00", "");
	/* the exponent grows past the octets it had */
	ALL("\x81\x7f\xff\x02", "\x82\x00\x80\x00\x01");
	/* a mantissa of any size (shifted on the octets, no double) */
	ALL("\x80\x00\xff\xff\xff\xff\xff\xff\xff\xff\xfe",
	    "\x80\x01\x7f\xff\xff\xff\xff\xff\xff\xff\xff");
	ALL("\x80\x00\x03\xff\xff\xff\xff\xff\xff\xff\xff\xff",
	    "\x80\x00\x03\xff\xff\xff\xff\xff\xff\xff\xff\xff");
	ALL("\x80\x00\x01\x00\x00\x00\x00\x00\x00\x00\x00", "\x80\x40\x01");
	ALL("\x80\x00\x00\x20\x00\x00\x00\x00\x00\x00\x00\x00", "\x80\x45\x01");
	ALL("\x80\x00\x01\x00\xff\x00", "\x80\x08\x01\x00\xff");
	/* already canonical: written as it is, also the long exponent form */
	ALL("\x83\x04\x01\x00\x00\x00\x01", "\x83\x04\x01\x00\x00\x00\x01");
	ALL("\x82\x01\x00\x00\x01", "\x82\x01\x00\x00\x01");
	/* truncated or reserved: written as received */
	ALL("\x81\x00", "\x81\x00");
	ALL("\xb0\x00\x03", "\xb0\x00\x03");
	/* a mantissa of 0: plus zero has no contents, minus zero is 43 */
	ALL("\x80\x00\x00", "");
	ALL("\xc0\x00\x00", "\x43");
	/* special values, plus zero and the decimal form are not touched */
	ALL("\x40", "\x40");
	ALL("\x41", "\x41");
	ALL("\x42", "\x42");
	ALL("\x43", "\x43");
	ALL("\x03" "1.5E+0", "\x03" "15.E-1");
	ALL("\x03" "15.E-1", "\x03" "15.E-1");

	/* a value from a double is canonical already: contents unchanged */
	{
		static const double v[] = { 1.5, -3.0, 0.1, 1e300, 5e-324, 6.0,
		    -1024.0, 1.7976931348623157e308 };
		size_t i;
		for(i = 0; i < sizeof(v) / sizeof(v[0]); i++) {
			Any_t *p = calloc(1, sizeof(*p));
			assert(p && asn_double2REAL(p, v[i]) == 0);
			expect(p, ATS_DER, 1, (const char *)p->buf, p->size);
			expect(p, ATS_BASIC_OER, 0, (const char *)p->buf, p->size);
			expect(p, ATS_UNALIGNED_BASIC_PER, 0, (const char *)p->buf,
			       p->size);
			expect(p, ATS_ALIGNED_BASIC_PER, 0, (const char *)p->buf,
			       p->size);
			ASN_STRUCT_FREE(asn_DEF_Any, p);
		}
	}

	/* decoding is lenient: the received octets are kept, DER is canonical */
	{
		Any_t *p = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_BER, &asn_DEF_Any, (void **)&p,
		                               "\x09\x03\x80\x00\x06", 5);
		assert(rv.code == RC_OK && p && p->size == 3);
		assert(!memcmp(p->buf, "\x80\x00\x06", 3));
		expect(p, ATS_DER, 1, "\x80\x01\x03", 3);
		ASN_STRUCT_FREE(asn_DEF_Any, p);
		p = 0;
		rv = asn_decode(0, ATS_BASIC_OER, &asn_DEF_Any, (void **)&p,
		                "\x03\x90\x00\x03", 4);
		assert(rv.code == RC_OK && p && p->size == 3);
		assert(!memcmp(p->buf, "\x90\x00\x03", 3));
		expect(p, ATS_UNALIGNED_BASIC_PER, 0, "\x80\x00\x03", 3);
		ASN_STRUCT_FREE(asn_DEF_Any, p);
	}
	return 0;
}
