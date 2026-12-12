/*
 * With -fwide-types a REAL single value and a DEFAULT are the base 10 value
 * of the digits that were written (X.680 21.8): 0.1 and
 * 0.1000000000000000055511151231257827 are two values although they read
 * back as one double, and a literal of more digits than a double holds is
 * kept; REAL_compare() tells them apart, and the base 10 and the base 2
 * value of one number (21.3 NOTE). See 340-real-exact-digits-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Short.h>
#include <Long.h>
#include <Pair.h>
#include <Tiny.h>
#include <Rec.h>
#include <Any.h>

static size_t
enc(const asn_TYPE_descriptor_t *td, const void *p, enum asn_transfer_syntax ats,
    char *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, buf, size);
	assert(er.encoded >= 0 && (size_t)er.encoded < size);
	buf[er.encoded] = 0;
	if((ats == ATS_BASIC_XER || ats == ATS_CANONICAL_XER) && er.encoded
	   && buf[er.encoded - 1] == '\n')
		buf[--er.encoded] = 0;
	return (size_t)er.encoded;
}

static void *
dec(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
    const void *text, size_t len) {
	void *p = 0;
	asn_dec_rval_t rv = asn_decode(0, ats, td, &p, text, len);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, p);
		return 0;
	}
	return p;
}

static int
check(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[256];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el) == 0;
}

/* <tag>value</tag> decoded as XER; is it accepted by the constraint? */
static int
accepts(const asn_TYPE_descriptor_t *td, const char *tag, const char *value) {
	char text[1024];
	void *p;
	int r;
	snprintf(text, sizeof(text), "<%s>%s</%s>", tag, value, tag);
	p = dec(td, ATS_BASIC_XER, text, strlen(text));
	if(!p) { fprintf(stderr, "%s: not decoded\n", value); abort(); }
	r = check(td, p);
	ASN_STRUCT_FREE(*td, p);
	return r;
}

static REAL_t *
raw(const char *contents, size_t n) {
	REAL_t *p = calloc(1, sizeof(*p));
	assert(p);
	p->buf = calloc(1, n + 1);
	assert(p->buf);
	memcpy(p->buf, contents, n);
	p->size = n;
	return p;
}

#define LONG01 "0.1000000000000000055511151231257827"

int
main(void) {
	char out[1024];
	size_t n;
	Rec_t *r;

	/* a single value is the digits written, not the double they read as */
	assert(accepts(&asn_DEF_Short, "Short", "0.1"));
	assert(accepts(&asn_DEF_Short, "Short", "0.10"));
	assert(accepts(&asn_DEF_Short, "Short", "1E-1"));
	assert(accepts(&asn_DEF_Short, "Short", "0.1000"));
	assert(!accepts(&asn_DEF_Short, "Short", LONG01));
	assert(!accepts(&asn_DEF_Short, "Short", "0.10000000000000001"));
	assert(!accepts(&asn_DEF_Short, "Short", "0.1000000000000000000001"));
	assert(!accepts(&asn_DEF_Short, "Short", "0.2"));
	assert(accepts(&asn_DEF_Long, "Long", LONG01));
	assert(!accepts(&asn_DEF_Long, "Long", "0.1"));
	assert(accepts(&asn_DEF_Pair, "Pair", "0.2"));
	assert(!accepts(&asn_DEF_Pair, "Pair", "0.3"));
	assert(accepts(&asn_DEF_Tiny, "Tiny", "1.000000000000000000000001"));
	assert(!accepts(&asn_DEF_Tiny, "Tiny", "1"));
	assert(!accepts(&asn_DEF_Tiny, "Tiny", "1.0000000000000000000000010000001"));
	/* the base 2 value of the same number is another value */
	{
		REAL_t *p = calloc(1, sizeof(*p));
		assert(p && asn_double2REAL(p, 0.1) == 0);
		assert(!check(&asn_DEF_Short, p));
		ASN_STRUCT_FREE(asn_DEF_Short, p);
	}

	/* DEFAULT 0.1 is the digits 0.1, DEFAULT LONG01 the long digits */
	r = dec(&asn_DEF_Rec, ATS_DER, "\x30\x00", 2);
	assert(r && r->a && r->b && r->c);
	assert(asn_REAL_equals_decimal(r->a, "0.1"));
	assert(!asn_REAL_equals_decimal(r->a, LONG01));
	assert(asn_REAL_equals_decimal(r->b, LONG01));
	assert(!asn_REAL_equals_decimal(r->b, "0.1"));
	assert(asn_REAL_equals_decimal(r->c, "-0.0025"));
	n = enc(&asn_DEF_Rec, r, ATS_BASIC_XER, out, sizeof(out));
	assert(strstr(out, "<a>0.1</a>"));
	assert(strstr(out, "<b>" LONG01 "</b>"));
	/* every default is omitted by DER ... */
	n = enc(&asn_DEF_Rec, r, ATS_DER, out, sizeof(out));
	assert(n == 2);
	/* ... but a value that differs below the precision of a double is not */
	ASN_STRUCT_FREE(asn_DEF_REAL, r->a);
	r->a = raw("\x03" LONG01, 1 + sizeof(LONG01) - 1);
	n = enc(&asn_DEF_Rec, r, ATS_DER, out, sizeof(out));
	assert(n > 2);
	{
		Rec_t *back = dec(&asn_DEF_Rec, ATS_DER, out, n);
		assert(back && asn_REAL_equals_decimal(back->a, LONG01));
		assert(asn_REAL_equals_decimal(back->b, LONG01));
		ASN_STRUCT_FREE(asn_DEF_Rec, back);
	}
	/* and the other way: b given as 0.1 is not the default of b */
	ASN_STRUCT_FREE(asn_DEF_REAL, r->b);
	r->b = raw("\x03" "1.E-1", 6);
	n = enc(&asn_DEF_Rec, r, ATS_DER, out, sizeof(out));
	assert(n > 2);
	{
		Rec_t *back = dec(&asn_DEF_Rec, ATS_DER, out, n);
		assert(back && asn_REAL_equals_decimal(back->b, "0.1"));
		ASN_STRUCT_FREE(asn_DEF_Rec, back);
	}
	ASN_STRUCT_FREE(asn_DEF_Rec, r);

	/* the base 2 value 0.1 is not the default 0.1 (the digits) either */
	r = dec(&asn_DEF_Rec, ATS_DER, "\x30\x00", 2);
	assert(r);
	ASN_STRUCT_FREE(asn_DEF_REAL, r->a);
	r->a = calloc(1, sizeof(REAL_t));
	assert(r->a && asn_double2REAL(r->a, 0.1) == 0);
	n = enc(&asn_DEF_Rec, r, ATS_DER, out, sizeof(out));
	assert(n > 2);
	ASN_STRUCT_FREE(asn_DEF_Rec, r);

	/* comparison: by the digits, and base 10 differs from base 2 */
	{
		const asn_TYPE_descriptor_t *td = &asn_DEF_Any;
		REAL_t *d1 = raw("\x03" "1.5E0", 6), *d2 = raw("\x03" "15.E-1", 7);
		REAL_t *d3 = raw("\x02" "01.50", 6);
		REAL_t *a = raw("\x03" "1.E-1", 6), *b = raw("\x03" LONG01, 1 + sizeof(LONG01) - 1);
		REAL_t *b2 = calloc(1, sizeof(REAL_t)), *b2b = calloc(1, sizeof(REAL_t));
		REAL_t *z = raw("", 0);
		assert(b2 && b2b && asn_double2REAL(b2, 1.5) == 0
		       && asn_double2REAL(b2b, 1.5) == 0);
		assert(td->op->compare_struct(td, d1, d2) == 0);
		assert(td->op->compare_struct(td, d1, d3) == 0);
		assert(td->op->compare_struct(td, a, b) < 0);
		assert(td->op->compare_struct(td, b, a) > 0);
		assert(td->op->compare_struct(td, b2, b2b) == 0);
		/* 1.5 as a base 10 value and as a base 2 value: two values */
		assert(td->op->compare_struct(td, d1, b2) != 0);
		assert(td->op->compare_struct(td, b2, d1) != 0);
		assert(td->op->compare_struct(td, d1, b2)
		       == -td->op->compare_struct(td, b2, d1));
		/* the order by number is kept */
		assert(td->op->compare_struct(td, a, b2) < 0);
		assert(td->op->compare_struct(td, b2, a) > 0);
		assert(td->op->compare_struct(td, z, z) == 0);
		assert(td->op->compare_struct(td, z, d1) < 0);
		ASN_STRUCT_FREE(asn_DEF_Any, d1); ASN_STRUCT_FREE(asn_DEF_Any, d2);
		ASN_STRUCT_FREE(asn_DEF_Any, d3); ASN_STRUCT_FREE(asn_DEF_Any, a);
		ASN_STRUCT_FREE(asn_DEF_Any, b); ASN_STRUCT_FREE(asn_DEF_Any, b2);
		ASN_STRUCT_FREE(asn_DEF_Any, b2b); ASN_STRUCT_FREE(asn_DEF_Any, z);
	}

	printf("check-340 OK\n");
	return 0;
}
