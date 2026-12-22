/*
 * A member that names a REAL type and narrows it to binary32 is a double, or
 * a REAL_t with -fwide-types. OER aborted (-fwide-types: failed) instead of
 * writing four octets, and the constraint check read the value as a float.
 * See 1670-real-narrowed-member-OK.asn1 (KNOWN-ISSUES row 599).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <assert.h>

#include <asn_application.h>
#include <REAL.h>
#include <Positions.h>
#include <Pick.h>
#include <Many.h>
#include <Tagged.h>
#include <Wrapped.h>
#include <Frame.h>
#include <Field.h>

static int wide;	/* Amount is a REAL_t */

/* The values that a binary32 holds, with the octets of X.696 12.2 */
static const struct value {
	double d;
	const char *octets;
} values[] = {
	{ 1.5, "3fc00000" },
	{ -2.25, "c0100000" },
	{ 0.0, "00000000" },
	{ -0.0, "80000000" },
	{ 1.0 / 0.0, "7f800000" },
	{ -1.0 / 0.0, "ff800000" },
	{ FLT_MAX, "7f7fffff" },
	{ -FLT_MAX, "ff7fffff" },
	{ 1.401298464324817e-45, "00000001" },
	{ 1.0, "3f800000" },
};

/* Finite values that a binary32 does not hold */
static const double refused[] = {
	0.1, 1e300, -1e300, DBL_MAX, -DBL_MAX,
	3.402823669209385e38,	/* 2^128 */
	3.4028234663852889e38,	/* the double after FLT_MAX */
	1.000000000931322574615478515625,	/* 1 + 2^-30 */
	7.006492321624085e-46,	/* 2^-150 */
	4.9406564584124654e-324,
};

#define MAX_SLOTS 8

/*
 * The octets of each type, '@' for the binary32 of a member that is stored
 * in a double or a REAL_t (all are set to the same value).
 */
static const struct shape {
	const asn_TYPE_descriptor_t *td;
	const char *oer;
} shapes[] = {
	{ &asn_DEF_Positions, "e0@@@@@@@02078004@" },
	{ &asn_DEF_Pick, "80@" },
	{ &asn_DEF_Many, "0101@" },
	{ &asn_DEF_Tagged, "@@" },
	{ &asn_DEF_Wrapped, "@" },
	{ &asn_DEF_Frame, "010104@" },
	{ &asn_DEF_Field, "@" },
};

/* The members of the decoded structure p of shape n that are not floats */
static int
slots(size_t n, void *p, void *slot[MAX_SLOTS]) {
	switch(n) {
	case 0: {
		Positions_t *s = p;
		assert(s->o && s->d && s->x);
		slot[0] = &s->m; slot[1] = s->o; slot[2] = s->d;
		slot[3] = &s->r; slot[4] = s->x;
		return 5;
	}
	case 1: slot[0] = &((Pick_t *)p)->choice.a; return 1;
	case 2: slot[0] = ((Many_t *)p)->list.array[0]; return 1;
	case 3: {
		Tagged_t *s = p;
		slot[0] = &s->t; slot[1] = &s->u;
		return 2;
	}
	case 4: slot[0] = &((Wrapped_t *)p)->p; return 1;
	case 5: slot[0] = &((Frame_t *)p)->val.choice.Amount; return 1;
	default: {
		slot[0] = &((Field_t *)p)->f;
		return 1;
	}
	}
}

/* The members of Positions held in a float or a double of their own type */
static void
set_native(size_t n, void *p, double d) {
	if(n == 0) {
		Positions_t *s = p;
		s->i = (float)d;
		s->w = (float)d;
		s->n = d;
	}
}

static void
set(void *slot, double d) {
	if(wide)
		assert(asn_double2REAL(slot, d) == 0);
	else
		*(double *)slot = d;
}

static size_t
unhex(const char *h, unsigned char *out) {
	size_t n;
	unsigned int b;
	for(n = 0; h[2 * n]; n++) {
		assert(sscanf(h + 2 * n, "%2x", &b) == 1);
		out[n] = (unsigned char)b;
	}
	return n;
}

static size_t
expected(const char *pattern, const char *value, unsigned char *out) {
	char hex[512];
	size_t k = 0;
	for(; *pattern; pattern++) {
		if(*pattern == '@') {
			strcpy(hex + k, value);
			k += strlen(value);
		} else {
			hex[k++] = *pattern;
		}
	}
	hex[k] = 0;
	return unhex(hex, out);
}

static ssize_t
encode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *p, unsigned char *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, p, buf, size);
	return er.encoded;
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const unsigned char *buf, size_t size) {
	void *p = 0;
	asn_dec_rval_t dr = asn_decode(0, syntax, td, &p, buf, size);
	assert(dr.code == RC_OK);
	assert(dr.consumed == size);
	return p;
}

static void
check_shape(size_t n) {
	static const enum asn_transfer_syntax syntaxes[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_XER };
	const asn_TYPE_descriptor_t *td = shapes[n].td;
	unsigned char want[256], got[256], other[512];
	void *slot[MAX_SLOTS], *p, *q;
	size_t wlen, v, x;
	ssize_t len;
	char errbuf[128];
	size_t errlen;
	int i, nslots;

	fprintf(stderr, "%s\n", td->name);
	wlen = expected(shapes[n].oer, values[0].octets, want);
	p = decode(td, ATS_CANONICAL_OER, want, wlen);
	nslots = slots(n, p, slot);

	for(v = 0; v < sizeof(values) / sizeof(values[0]); v++) {
		double d = values[v].d;
		const char *pattern = shapes[n].oer;
		set_native(n, p, d);
		for(i = 0; i < nslots; i++) set(slot[i], d);
		if(n == 0 && d == 1.0) {
			/*
			 * DEFAULT 1 is left out. (With -fwide-types the
			 * default is held in base 10, a different question.)
			 */
			if(wide) continue;
			pattern = "c0@@@@@@02078004@";
		}
		wlen = expected(pattern, values[v].octets, want);
		len = encode(td, ATS_CANONICAL_OER, p, got, sizeof(got));
		assert(len == (ssize_t)wlen);
		assert(memcmp(got, want, wlen) == 0);
		q = decode(td, ATS_CANONICAL_OER, got, wlen);
		assert(encode(td, ATS_CANONICAL_OER, q, got, sizeof(got))
		       == (ssize_t)wlen);
		assert(memcmp(got, want, wlen) == 0);
		ASN_STRUCT_FREE(*td, q);
	}

	/* NOT-A-NUMBER: any NaN of binary32 */
	set_native(n, p, 1.5);
	for(i = 0; i < nslots; i++) set(slot[i], 0.0 / 0.0);
	len = encode(td, ATS_CANONICAL_OER, p, got, sizeof(got));
	assert(len > 0);
	q = decode(td, ATS_CANONICAL_OER, got, (size_t)len);
	assert(encode(td, ATS_CANONICAL_OER, q, other, sizeof(other)) == len);
	assert(memcmp(got, other, (size_t)len) == 0);
	ASN_STRUCT_FREE(*td, q);

	/* A permitted value passes the check of the member and round trips */
	set_native(n, p, -2.25);
	for(i = 0; i < nslots; i++) set(slot[i], -2.25);
	errlen = sizeof(errbuf);
	if(asn_check_constraints(td, p, errbuf, &errlen) != 0) {
		fprintf(stderr, "%s\n", errbuf);
		assert(!"constraint check");
	}
	for(x = 0; x < sizeof(syntaxes) / sizeof(syntaxes[0]); x++) {
		/* (-fwide-types reads an XER realnumber as base 10) */
		if(wide && syntaxes[x] == ATS_CANONICAL_XER) continue;
		len = encode(td, syntaxes[x], p, other, sizeof(other));
		assert(len > 0);
		q = decode(td, syntaxes[x], other, (size_t)len);
		assert(td->op->compare_struct(td, p, q) == 0);
		ASN_STRUCT_FREE(*td, q);
	}

	/* Each member on its own refuses what binary32 does not hold */
	for(i = 0; i < nslots; i++) {
		for(v = 0; v < sizeof(refused) / sizeof(refused[0]); v++) {
			set(slot[i], refused[v]);
			assert(encode(td, ATS_CANONICAL_OER, p, got,
				      sizeof(got)) == -1);
			errlen = sizeof(errbuf);
			assert(asn_check_constraints(td, p, errbuf, &errlen)
			       != 0);
		}
		set(slot[i], -2.25);
	}

	if(wide) {
		/* 2^60 + 1 is no double; base 10 is not in the type */
		static const struct {
			const char *octets;
			size_t size;
		} bad[] = {
			{ "\x80\x00\x10\x00\x00\x00\x00\x00\x00\x01", 10 },
			{ "\x03" "15.E-1", 7 },
		};
		for(x = 0; x < sizeof(bad) / sizeof(bad[0]); x++) {
			REAL_t *st = slot[0];
			uint8_t *copy = calloc(1, bad[x].size + 1);
			assert(copy);
			memcpy(copy, bad[x].octets, bad[x].size);
			free(st->buf);
			st->buf = copy;
			st->size = bad[x].size;
			assert(encode(td, ATS_CANONICAL_OER, p, got,
				      sizeof(got)) == -1);
		}
	}

	ASN_STRUCT_FREE(*td, p);

	/* Short input */
	wlen = expected(shapes[n].oer, values[0].octets, want);
	for(x = 0; x < wlen; x++) {
		asn_dec_rval_t dr;
		q = 0;
		dr = asn_decode(0, ATS_CANONICAL_OER, td, &q, want, x);
		assert(dr.code != RC_OK);
		ASN_STRUCT_FREE(*td, q);
	}
}

int
main(void) {
	size_t n;

	wide = asn_DEF_Amount.op == &asn_OP_REAL;
	for(n = 0; n < sizeof(shapes) / sizeof(shapes[0]); n++)
		check_shape(n);

	return 0;
}
