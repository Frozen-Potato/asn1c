/*
 * The OER width of a REAL (X.696 12.2, 12.3) and the size of its C type are
 * chosen apart: NativeReal writes a double or a float in either width, and a
 * REAL_t too; a finite value that the width does not hold is refused, as is a
 * width that is neither 4 nor 8 (KNOWN-ISSUES row 599).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <assert.h>

#include <asn_application.h>
#include <REAL.h>
#include <NativeReal.h>

static unsigned char out[32];
static size_t outlen;

static int
collect(const void *buffer, size_t size, void *key) {
	(void)key;
	assert(outlen + size <= sizeof(out));
	memcpy(out + outlen, buffer, size);
	outlen += size;
	return 0;
}

static const struct value {
	double d;
	const char *w4;	/* NULL: binary32 does not hold it */
	const char *w8;
} values[] = {
	{ 1.5, "\x3f\xc0\x00\x00", "\x3f\xf8\x00\x00\x00\x00\x00\x00" },
	{ -2.25, "\xc0\x10\x00\x00", "\xc0\x02\x00\x00\x00\x00\x00\x00" },
	{ 0.0, "\x00\x00\x00\x00", "\x00\x00\x00\x00\x00\x00\x00\x00" },
	{ -0.0, "\x80\x00\x00\x00", "\x80\x00\x00\x00\x00\x00\x00\x00" },
	{ 1.0 / 0.0, "\x7f\x80\x00\x00",
	  "\x7f\xf0\x00\x00\x00\x00\x00\x00" },
	{ -1.0 / 0.0, "\xff\x80\x00\x00",
	  "\xff\xf0\x00\x00\x00\x00\x00\x00" },
	{ FLT_MAX, "\x7f\x7f\xff\xff",
	  "\x47\xef\xff\xff\xe0\x00\x00\x00" },
	{ 1.401298464324817e-45, "\x00\x00\x00\x01",
	  "\x36\xa0\x00\x00\x00\x00\x00\x00" },
	{ 0.1, 0, "\x3f\xb9\x99\x99\x99\x99\x99\x9a" },
	{ DBL_MAX, 0, "\x7f\xef\xff\xff\xff\xff\xff\xff" },
	{ -DBL_MAX, 0, "\xff\xef\xff\xff\xff\xff\xff\xff" },
	{ 3.402823669209385e38, 0, "\x47\xf0\x00\x00\x00\x00\x00\x00" },
	{ 7.006492321624085e-46, 0, "\x36\x90\x00\x00\x00\x00\x00\x00" },
};

static const unsigned widths[] = { 0, 2, 3, 5, 16 };

static ssize_t
encode(const asn_TYPE_descriptor_t *td, unsigned width, const void *p) {
	asn_oer_constraints_t c = { { 0, 0 }, -1 };
	asn_enc_rval_t er;
	c.value.width = width;
	outlen = 0;
	er = td->op->oer_encoder(td, &c, p, collect, 0);
	return er.encoded;
}

static asn_dec_rval_t
decode(const asn_TYPE_descriptor_t *td, unsigned width, void **p,
       const void *buf, size_t size) {
	asn_oer_constraints_t c = { { 0, 0 }, -1 };
	c.value.width = width;
	return td->op->oer_decoder(0, td, &c, p, buf, size);
}

/* kind: 0 float, 1 double, 2 REAL_t */
static void
check(int kind, unsigned width) {
	static const asn_NativeReal_specifics_t float_specs = { sizeof(float) };
	static const asn_NativeReal_specifics_t double_specs = {
		sizeof(double) };
	asn_TYPE_descriptor_t td = kind == 2 ? asn_DEF_REAL
					     : asn_DEF_NativeReal;
	size_t v;

	if(kind == 0) td.specifics = &float_specs;
	if(kind == 1) td.specifics = &double_specs;

	for(v = 0; v < sizeof(values) / sizeof(values[0]); v++) {
		double d = values[v].d;
		const char *want = width == 4 ? values[v].w4 : values[v].w8;
		float f = 0;
		REAL_t st;
		void *p = 0, *back = 0;
		asn_dec_rval_t dr;

		memset(&st, 0, sizeof(st));
		if(kind == 0) {
			/* a float holds the values of binary32 only */
			if(!values[v].w4) continue;
			f = (float)d;
			p = &f;
		} else if(kind == 1) {
			p = &d;
		} else {
			assert(asn_double2REAL(&st, d) == 0);
			p = &st;
		}

		if(!want) {
			assert(encode(&td, width, p) == -1);
			assert(outlen == 0);
		} else {
			assert(encode(&td, width, p) == (ssize_t)width);
			assert(outlen == width);
			assert(memcmp(out, want, width) == 0);

			dr = decode(&td, width, &back, want, width);
			if(kind == 0 && width == 8 && !values[v].w4) {
				assert(dr.code != RC_OK);
			} else {
				assert(dr.code == RC_OK && dr.consumed == width);
				assert(encode(&td, width, back)
				       == (ssize_t)width);
				assert(memcmp(out, want, width) == 0);
			}
			ASN_STRUCT_FREE(td, back);
			back = 0;
			dr = decode(&td, width, &back, want, width - 1);
			assert(dr.code == RC_WMORE);
			ASN_STRUCT_FREE(td, back);
		}
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_REAL, &st);
	}

	/* NOT-A-NUMBER */
	{
		float f = (float)(0.0 / 0.0);
		double d = 0.0 / 0.0;
		REAL_t st;
		void *back = 0;
		unsigned char first[8];
		memset(&st, 0, sizeof(st));
		assert(asn_double2REAL(&st, d) == 0);
		assert(encode(&td, width, kind == 0 ? (void *)&f
				: kind == 1 ? (void *)&d : (void *)&st)
		       == (ssize_t)width);
		assert((out[0] & 0x7f) == 0x7f && (out[1] & 0x80) == 0x80);
		memcpy(first, out, width);
		assert(decode(&td, width, &back, first, width).code == RC_OK);
		assert(encode(&td, width, back) == (ssize_t)width);
		assert((out[0] & 0x7f) == 0x7f && (out[1] & 0x80) == 0x80);
		ASN_STRUCT_FREE(td, back);
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_REAL, &st);
	}
}

/* A width other than 4 or 8 fails without output (0 is the DER form) */
static void
check_bad_widths(void) {
	static const unsigned char octets[16] = { 0 };
	float f = 1.5;
	double d = 1.5;
	REAL_t st;
	asn_NativeReal_specifics_t specs = { sizeof(float) };
	asn_TYPE_descriptor_t tdf = asn_DEF_NativeReal;
	size_t i;

	tdf.specifics = &specs;
	memset(&st, 0, sizeof(st));
	assert(asn_double2REAL(&st, d) == 0);
	for(i = 1; i < sizeof(widths) / sizeof(widths[0]); i++) {
		void *p = 0;
		assert(encode(&tdf, widths[i], &f) == -1);
		assert(outlen == 0);
		assert(encode(&asn_DEF_NativeReal, widths[i], &d) == -1);
		assert(outlen == 0);
		assert(encode(&asn_DEF_REAL, widths[i], &st) == -1);
		assert(outlen == 0);
		assert(decode(&asn_DEF_NativeReal, widths[i], &p, octets,
			      sizeof(octets)).code == RC_FAIL);
		ASN_STRUCT_FREE(asn_DEF_NativeReal, p);
		p = 0;
		assert(decode(&asn_DEF_REAL, widths[i], &p, octets,
			      sizeof(octets)).code == RC_FAIL);
		ASN_STRUCT_FREE(asn_DEF_REAL, p);
	}

	/* A REAL_t in base 10 is outside a type of base 2 values */
	assert(asn_REAL_set_decimal(&st, "1.5", 3) == 0);
	assert(encode(&asn_DEF_REAL, 4, &st) == -1);
	assert(encode(&asn_DEF_REAL, 8, &st) == -1);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_REAL, &st);
}

int
main(void) {
	int kind;

	for(kind = 0; kind < 3; kind++) {
		check(kind, 4);
		check(kind, 8);
	}
	check_bad_widths();

	return 0;
}
