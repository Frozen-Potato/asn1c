/*
 * A binary REAL (X.690 8.5.7: mantissa and exponent, base 2) that is not a
 * double is refused, not turned into zero or PLUS-INFINITY/MINUS-INFINITY,
 * which are values distinct from every number (X.680 21). A nonzero value
 * that underflows to zero and a finite value that overflows are refused; the
 * largest double, the smallest normal, and values that round into a subnormal
 * are accepted. BER and PER decoders agree with asn_REAL2double().
 * See 251-real-binary-out-of-range-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <math.h>
#include <assert.h>

#include <asn_application.h>
#include <REAL.h>
#include <Plain.h>
#include <Dbl.h>

static int
dec(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
    const void *buf, size_t len) {
	asn_dec_rval_t rv;
	void *st = 0;
	rv = asn_decode(0, ats, td, &st, buf, len);
	ASN_STRUCT_FREE(*td, st);
	return rv.code == RC_OK;
}

/* Content octets of a REAL to a double, as the skeletons read them */
static int
conv(const uint8_t *c, size_t n, double *d) {
	static uint8_t store[64];
	REAL_t r;
	memcpy(store, c, n);
	store[n] = 0;
	r.buf = store;
	r.size = n;
	errno = 0;
	return asn_REAL2double(&r, d);
}

/* exp = exponent value; mant = mantissa octets; expect 1 accepted, 0 refused */
static void
check(const char *name, const uint8_t *c, size_t n, int expect, double expd) {
	uint8_t bin[64];
	double d = 123.0;
	int r = conv(c, n, &d);
	int ber, per, pber, pper, poer;

	if(expect) {
		assert(r == 0);
		assert(d == expd);
	} else {
		assert(r == -1);
		assert(errno == ERANGE);
	}

	/* BER: tag 0x09, length, content */
	assert(n < 60);
	bin[0] = 0x09; bin[1] = (uint8_t)n;
	memcpy(bin + 2, c, n);
	ber = dec(&asn_DEF_Dbl, ATS_BER, bin, n + 2);
	/* UNALIGNED PER: length, content */
	per = dec(&asn_DEF_Dbl, ATS_UNALIGNED_BASIC_PER, bin + 1, n + 1);
	/* The unconstrained type (native double too) and OER: length, content */
	pber = dec(&asn_DEF_Plain, ATS_BER, bin, n + 2);
	pper = dec(&asn_DEF_Plain, ATS_UNALIGNED_BASIC_PER, bin + 1, n + 1);
	poer = dec(&asn_DEF_Plain, ATS_BASIC_OER, bin + 1, n + 1);
	if(ber != expect || per != expect || pber != expect || pper != expect
	   || poer != expect) {
		fprintf(stderr, "%s: expected %d, ber %d per %d, plain ber %d "
			"per %d oer %d\n", name, expect, ber, per, pber, pper,
			poer);
		exit(EXIT_FAILURE);
	}
}

#define	T(name, expect, expd, ...)					\
	do {								\
		static const uint8_t c[] = { __VA_ARGS__ };		\
		check(name, c, sizeof(c), expect, expd);		\
	} while(0)

int
main(void) {
	/* 0x81: base 2, positive, two exponent octets; then mantissa */
	T("2^-1100", 0, 0.0, 0x81, 0xFB, 0xB4, 0x01);
	T("-2^-1100", 0, 0.0, 0xC1, 0xFB, 0xB4, 0x01);
	T("2^-1075 (ties to zero)", 0, 0.0, 0x81, 0xFB, 0xCD, 0x01);
	T("2^1200", 0, 0.0, 0x81, 0x04, 0xB0, 0x01);
	T("-2^1200", 0, 0.0, 0xC1, 0x04, 0xB0, 0x01);
	/* (2^53-1) * 2^972 is above the largest double */
	T("DBL_MAX*2", 0, 0.0, 0x81, 0x03, 0xCC,
	  0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
	/* A base 16 exponent that is far out of range */
	T("16^-300", 0, 0.0, 0xA1, 0xFE, 0xD4, 0x01);
	T("16^300", 0, 0.0, 0xA1, 0x01, 0x2C, 0x01);

	/* Accepted */
	T("2^-1074", 1, ldexp(1.0, -1074), 0x81, 0xFB, 0xCE, 0x01);
	T("-2^-1074", 1, -ldexp(1.0, -1074), 0xC1, 0xFB, 0xCE, 0x01);
	T("3*2^-1075 (rounds up)", 1, ldexp(1.0, -1073), 0x81, 0xFB, 0xCD, 0x03);
	T("2^-1022", 1, ldexp(1.0, -1022), 0x81, 0xFC, 0x02, 0x01);
	T("DBL_MAX", 1, 1.7976931348623157e308, 0x81, 0x03, 0xCB,
	  0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
	T("-DBL_MAX", 1, -1.7976931348623157e308, 0xC1, 0x03, 0xCB,
	  0x1F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
	T("1.0", 1, 1.0, 0x80, 0x00, 0x01);
	T("0.5", 1, 0.5, 0x80, 0xFF, 0x01);
	T("3*2^-1", 1, 1.5, 0x80, 0xFF, 0x03);

	printf("PASS: check-251\n");
	return 0;
}
