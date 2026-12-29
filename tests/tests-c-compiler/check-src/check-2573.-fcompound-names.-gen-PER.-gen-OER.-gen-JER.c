/*
 * 2573: the type constraint of an open type (X.680 51.6) is checked for
 * values received in BER, XER and JER, not for those of PER and OER
 * (X.691 11.2.1, X.681 14.8), whose octets do not tell their type.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <TInt.h>
#include <TBig.h>
#include <TRange.h>
#include <TInline.h>
#include <TNarrow.h>
#include <TValue.h>
#include <TValues.h>
#include <TEither.h>
#include <TBoth.h>
#include <TString.h>
#include <TGrown.h>
#include <TColor.h>
#include <TOfOpen.h>
#include <TExcept.h>
#include <TExt.h>
#include <TExtAdd.h>
#include <Holder.h>

#define B OPEN_TYPE_RAW_BER
#define X OPEN_TYPE_RAW_XER
#define J OPEN_TYPE_RAW_JER

static const struct test {
	const asn_TYPE_descriptor_t *td;
	int codec;
	const char *raw;
	size_t size;	/* 0: strlen() */
	int valid;
} tests[] = {
	{&asn_DEF_TInt, B, "\x02\x01\x07", 3, 1},
	{&asn_DEF_TInt, B, "\x02\x09\x01\x00\x00\x00\x00\x00\x00\x00\x00", 11, 1},
	{&asn_DEF_TInt, B, "\x01\x01\xff", 3, 0},
	{&asn_DEF_TInt, B, "\x02\x01\x07\x00", 4, 0},
	{&asn_DEF_TInt, B, "\x02\x05\x07", 3, 0},
	{&asn_DEF_TInt, X, "<INTEGER>7</INTEGER>", 0, 1},
	{&asn_DEF_TInt, X, "<SmallInt>7</SmallInt> \n", 0, 1},
	{&asn_DEF_TInt, X, "<BOOLEAN><true/></BOOLEAN>", 0, 0},
	{&asn_DEF_TInt, X, "020107", 0, 1},
	{&asn_DEF_TInt, J, "7 ", 0, 1},
	{&asn_DEF_TInt, J, "true", 0, 0},
	{&asn_DEF_TInt, J, "7 x", 0, 0},
	{&asn_DEF_TInt, OPEN_TYPE_RAW_UPER, "\xff", 1, 1},
	{&asn_DEF_TInt, OPEN_TYPE_RAW_APER, "\xff", 1, 1},
	{&asn_DEF_TInt, OPEN_TYPE_RAW_OER, "\xff", 1, 1},
	{&asn_DEF_TBig, X, "<INTEGER>123456789012345678901234567890</INTEGER>", 0, 1},
	{&asn_DEF_TRange, B, "\x02\x01\x05", 3, 1},
	{&asn_DEF_TRange, B, "\x02\x01\x06", 3, 0},
	{&asn_DEF_TRange, J, "6", 0, 0},
	{&asn_DEF_TInline, B, "\x02\x01\x05", 3, 1},
	{&asn_DEF_TInline, B, "\x02\x01\x06", 3, 0},
	{&asn_DEF_TInline, B, "\x02\x09\x01\x00\x00\x00\x00\x00\x00\x00\x00", 11, 0},
	{&asn_DEF_TInline, X, "<INTEGER>6</INTEGER>", 0, 0},
	{&asn_DEF_TNarrow, B, "\x02\x01\x03", 3, 1},
	{&asn_DEF_TNarrow, B, "\x02\x01\x04", 3, 0},
	{&asn_DEF_TValue, B, "\x02\x01\x05", 3, 1},
	{&asn_DEF_TValue, B, "\x02\x01\x06", 3, 0},
	{&asn_DEF_TValue, X, "<INTEGER>5</INTEGER>", 0, 1},
	{&asn_DEF_TValue, J, "6", 0, 0},
	{&asn_DEF_TValue, OPEN_TYPE_RAW_UPER, "\x01\x06", 2, 1},
	{&asn_DEF_TValues, J, "7", 0, 1},
	{&asn_DEF_TValues, J, "6", 0, 0},
	{&asn_DEF_TEither, B, "\x01\x01\xff", 3, 1},
	{&asn_DEF_TEither, B, "\x02\x01\x01", 3, 1},
	{&asn_DEF_TEither, B, "\x05\x00", 2, 0},
	{&asn_DEF_TBoth, B, "\x02\x01\x03", 3, 1},
	{&asn_DEF_TBoth, B, "\x02\x01\x02", 3, 0},
	{&asn_DEF_TString, B, "\x04\x02\x01\x02", 4, 1},
	{&asn_DEF_TString, B, "\x04\x01\x01", 3, 0},
	/* a later version of an extensible type */
	{&asn_DEF_TGrown, B, "\x30\x06\x80\x01\x01\x89\x01\x02", 8, 1},
	{&asn_DEF_TGrown, X, "<Grown><a>1</a><b>2</b></Grown>", 0, 1},
	{&asn_DEF_TGrown, J, "{\"a\":1,\"b\":2}", 0, 1},
	{&asn_DEF_TGrown, B, "\x02\x01\x01", 3, 0},
	{&asn_DEF_TColor, B, "\x0a\x01\x09", 3, 1},
	{&asn_DEF_TColor, J, "\"blue\"", 0, 1},
	{&asn_DEF_TColor, B, "\x01\x01\xff", 3, 0},
	{&asn_DEF_TOfOpen, B, "\x02\x01\x01", 3, 1},
	{&asn_DEF_TOfOpen, B, "\x01\x01\xff", 3, 0},
	/* not checked */
	{&asn_DEF_TExcept, B, "\x02\x01\x05", 3, 1},
	{&asn_DEF_TExt, B, "\x01\x01\xff", 3, 1},
	{&asn_DEF_TExtAdd, B, "\x05\x00", 2, 1},
	{&asn_DEF_TExcept, X, "<INTEGER>5</INTEGER>", 0, 1},
	{&asn_DEF_TExcept, J, "true", 0, 1},
	/* another type, a value outside the range, another value, in each
	 * of the rules which are checked (BER also for DER) */
	{&asn_DEF_TRange, B, "\x01\x01\xff", 3, 0},
	{&asn_DEF_TRange, X, "<INTEGER>6</INTEGER>", 0, 0},
	{&asn_DEF_TRange, X, "<BOOLEAN><true/></BOOLEAN>", 0, 0},
	{&asn_DEF_TRange, J, "true", 0, 0},
	{&asn_DEF_TRange, J, "5 5", 0, 0},
	{&asn_DEF_TInline, B, "\x01\x01\xff", 3, 0},
	{&asn_DEF_TInline, B, "\x02\x01\x05\x00", 4, 0},
	{&asn_DEF_TInline, X, "<INTEGER>5</INTEGER>", 0, 1},
	{&asn_DEF_TInline, J, "6", 0, 0},
	{&asn_DEF_TValue, B, "\x01\x01\xff", 3, 0},
	{&asn_DEF_TValue, B, "\x02\x01\x05\x00", 4, 0},
	{&asn_DEF_TValue, X, "<INTEGER>6</INTEGER>", 0, 0},
	/* PER and OER values of another type, an xmlhstring */
	{&asn_DEF_TRange, OPEN_TYPE_RAW_UPER, "\x01\xff", 2, 1},
	{&asn_DEF_TRange, OPEN_TYPE_RAW_APER, "\x01\xff", 2, 1},
	{&asn_DEF_TRange, OPEN_TYPE_RAW_OER, "\x01\xff", 2, 1},
	{&asn_DEF_TRange, X, "0101FF", 0, 1},
};

static void
set(OPEN_TYPE_value_t *v, int codec, const char *raw, size_t size) {
	v->codec = codec;
	assert(OCTET_STRING_fromBuf(&v->raw, raw,
		size ? (int)size : (int)strlen(raw)) == 0);
}

/* Deep values and random octets: no crash, nothing left allocated */
static void
stress(void) {
	static const int codecs[] = {B, X, J};
	static uint8_t raw[400000];
	const asn_TYPE_descriptor_t *const types[] = {
		&asn_DEF_TInt, &asn_DEF_TValue, &asn_DEF_TString,
		&asn_DEF_TGrown, &asn_DEF_TColor};
	static const char any[] =
		"<>/{}[]\",:5 aINTEGER\x30\x02\x01\x80";
	OPEN_TYPE_value_t v;
	size_t n, i, k;

	for(k = 0; k < sizeof(codecs) / sizeof(codecs[0]); k++) {
		/* 40000 levels, none closed */
		const char *open = codecs[k] == B ? "\x30\x80"
			: codecs[k] == J ? "[" : "<a>";
		size_t w = strlen(open);
		for(i = 0, n = 0; i < 40000; i++, n += w)
			memcpy(raw + n, open, w);
		memset(&v, 0, sizeof(v));
		v.codec = codecs[k];
		assert(!OCTET_STRING_fromBuf(&v.raw, (const char *)raw,
					     (int)n));
		for(i = 0; i < sizeof(types) / sizeof(types[0]); i++)
			(void)asn_check_constraints(types[i], &v, 0, 0);
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OPEN_TYPE_value, &v);
	}
	srand(2573);
	for(k = 0; k < 4000; k++) {
		n = 1 + rand() % 40;
		for(i = 0; i < n; i++)
			raw[i] = k & 1 ? rand()
				: any[rand() % (sizeof(any) - 1)];
		memset(&v, 0, sizeof(v));
		v.codec = codecs[k % 3];
		assert(!OCTET_STRING_fromBuf(&v.raw, (const char *)raw,
					     (int)n));
		for(i = 0; i < sizeof(types) / sizeof(types[0]); i++)
			(void)asn_check_constraints(types[i], &v, 0, 0);
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OPEN_TYPE_value, &v);
	}
}

int
main(void) {
	OPEN_TYPE_value_t *element;
	Holder_t h, *back = 0;
	uint8_t buf[128], copy[128];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	size_t i;

	for(i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
		const struct test *t = &tests[i];
		OPEN_TYPE_value_t v;
		size_t size;
		int ret;

		memset(&v, 0, sizeof(v));
		set(&v, t->codec, t->raw, t->size);
		size = v.raw.size;
		memcpy(copy, v.raw.buf, size);
		ret = asn_check_constraints(t->td, &v, 0, 0);
		if(ret != (t->valid ? 0 : -1)) {
			printf("%zu %s: %d\n", i, t->td->name, ret);
			fflush(stdout);
			assert(0);
		}
		/* the check does not change the value */
		assert(v.codec == t->codec && v.raw.size == size
		       && !memcmp(v.raw.buf, copy, size));
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OPEN_TYPE_value, &v);
	}

	{
		/* an unset codec is not of another type: the check of the
		 * value's presence refuses it, as before */
		OPEN_TYPE_value_t v;
		memset(&v, 0, sizeof(v));
		set(&v, OPEN_TYPE_RAW_NONE, "\x01\x01\xff", 3);
		assert(OPEN_TYPE_value_is(&v, &asn_DEF_INTEGER, 0, 0, 0, 0));
		assert(asn_check_constraints(&asn_DEF_TInt, &v, 0, 0) == -1);
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OPEN_TYPE_value, &v);
	}

	stress();

	memset(&h, 0, sizeof(h));
	set(&h.v, B, "\x02\x01\x07", 3);
	element = calloc(1, sizeof(*element));
	assert(element);
	set(element, B, "\x01\x01\xff", 3);
	assert(ASN_SEQUENCE_ADD(&h.l.list, element) == 0);
	assert(asn_check_constraints(&asn_DEF_Holder, &h, 0, 0) == 0);
	er = der_encode_to_buffer(&asn_DEF_Holder, &h, buf, sizeof(buf));
	assert(er.encoded > 0);
	rv = ber_decode(0, &asn_DEF_Holder, (void **)&back, buf, er.encoded);
	assert(rv.code == RC_OK);
	assert(asn_check_constraints(&asn_DEF_Holder, back, 0, 0) == 0);

	/* a member, an element */
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OPEN_TYPE_value, &back->v);
	memset(&back->v, 0, sizeof(back->v));
	set(&back->v, B, "\x01\x01\xff", 3);
	assert(asn_check_constraints(&asn_DEF_Holder, back, 0, 0) == -1);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OPEN_TYPE_value, &back->v);
	memset(&back->v, 0, sizeof(back->v));
	set(&back->v, B, "\x02\x01\x07", 3);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OPEN_TYPE_value,
				      back->l.list.array[0]);
	memset(back->l.list.array[0], 0, sizeof(OPEN_TYPE_value_t));
	set(back->l.list.array[0], B, "\x02\x01\x01", 3);
	assert(asn_check_constraints(&asn_DEF_Holder, back, 0, 0) == -1);

	ASN_STRUCT_FREE(asn_DEF_Holder, back);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Holder, &h);
	return 0;
}
