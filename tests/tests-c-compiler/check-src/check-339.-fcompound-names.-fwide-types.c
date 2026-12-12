/*
 * With -fwide-types REAL (WITH COMPONENTS { ..., base (10) }) contains the
 * base 10 values only and base (2) the base 2 values only (X.680 21.5 NOTE
 * 2, 21.3 NOTE); in a type constrained to base 2 the XER realnumber and a
 * DEFAULT are base 2 values (21.8, last sentence), and a DEFAULT in braces
 * has the base it names. See 339-real-base-constraint-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Ten.h>
#include <Two.h>
#include <Both.h>
#include <TwoSingle.h>
#include <TwoDefault.h>
#include <Brace2.h>
#include <Brace10.h>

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

static void *
dec_xer(const asn_TYPE_descriptor_t *td, const char *tag, const char *value) {
	char text[1024];
	snprintf(text, sizeof(text), "<%s>%s</%s>", tag, value, tag);
	return dec(td, ATS_BASIC_XER, text, strlen(text));
}

static int
check(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[256];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el) == 0;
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

/* the base 10 value 1.5 (NR3) and the base 2 value 3 x 2^-1 (8.5.7) */
#define DEC15 "\x03" "15.E-1", 7
#define BIN15 "\x80\xff\x03", 3

static int
ok(const asn_TYPE_descriptor_t *td, const char *contents, size_t n) {
	REAL_t *p = raw(contents, n);
	int r = check(td, p);
	ASN_STRUCT_FREE(*td, p);
	return r;
}

int
main(void) {
	char out[1024];
	REAL_t *p;
	size_t n;

	/* the base of a value counts: each type has its own values only */
	assert(ok(&asn_DEF_Ten, DEC15));
	assert(!ok(&asn_DEF_Ten, BIN15));
	assert(!ok(&asn_DEF_Two, DEC15));
	assert(ok(&asn_DEF_Two, BIN15));
	assert(ok(&asn_DEF_Both, DEC15));
	assert(ok(&asn_DEF_Both, BIN15));
	/* by the digits: a decimal of more digits than the mantissa holds */
	assert(!ok(&asn_DEF_Ten, "\x03" "1234567890123456789012.E0", 26));
	assert(!ok(&asn_DEF_Ten, "\x03" "1.E400", 7));
	assert(ok(&asn_DEF_Ten, "\x03" "1.E-20", 7));
	assert(!ok(&asn_DEF_Ten, "\x03" "1.E-21", 7));
	/* base 8 and 16 binary encodings are base 2 values (8.5.7) */
	assert(ok(&asn_DEF_Two, "\x90\xff\x03", 3));
	assert(!ok(&asn_DEF_Ten, "\x90\xff\x03", 3));

	/*
	 * XER text: a realnumber is the base 10 value, but in a type that is
	 * constrained to base 2 it is the base 2 value (X.680 21.8).
	 */
	p = dec_xer(&asn_DEF_Ten, "Ten", "1.5");
	assert(p && !asn_REAL_is_base2(p) && check(&asn_DEF_Ten, p));
	ASN_STRUCT_FREE(asn_DEF_Ten, p);
	p = dec_xer(&asn_DEF_Two, "Two", "1.5");
	assert(p && asn_REAL_is_base2(p) && check(&asn_DEF_Two, p));
	n = enc(&asn_DEF_Two, p, ATS_BASIC_XER, out, sizeof(out));
	assert(!strcmp(out, "<Two>1.5</Two>"));
	n = enc(&asn_DEF_Two, p, ATS_DER, out, sizeof(out));
	assert(n == 5 && !memcmp(out, "\x09\x03\x80\xff\x03", 5));
	ASN_STRUCT_FREE(asn_DEF_Two, p);
	p = dec_xer(&asn_DEF_Two, "Two", "-2.25");
	assert(p && asn_REAL_is_base2(p) && check(&asn_DEF_Two, p));
	ASN_STRUCT_FREE(asn_DEF_Two, p);
	p = dec_xer(&asn_DEF_Both, "Both", "1.5");
	assert(p && !asn_REAL_is_base2(p));
	ASN_STRUCT_FREE(asn_DEF_Both, p);
	/* a base 2 type has no base 2 value of a number beyond a double */
	assert(!dec_xer(&asn_DEF_Two, "Two", "1E400"));
	/* zero is the same in both */
	p = dec_xer(&asn_DEF_Two, "Two", "0");
	assert(p && p->size == 0);
	ASN_STRUCT_FREE(asn_DEF_Two, p);

	/* a single value in a type constrained to base 2 is the base 2 value */
	assert(ok(&asn_DEF_TwoSingle, BIN15));
	assert(!ok(&asn_DEF_TwoSingle, DEC15));
	assert(ok(&asn_DEF_TwoSingle, "\x80\xff\x05", 3));	/* 2.5 */
	assert(!ok(&asn_DEF_TwoSingle, "\x80\xff\x07", 3));	/* 3.5 */
	p = dec_xer(&asn_DEF_TwoSingle, "TwoSingle", "2.5");
	assert(p && asn_REAL_is_base2(p) && check(&asn_DEF_TwoSingle, p));
	ASN_STRUCT_FREE(asn_DEF_TwoSingle, p);

	/* DEFAULT 1.5 of a type constrained to base 2 is the base 2 value */
	{
		TwoDefault_t *t = dec(&asn_DEF_TwoDefault, ATS_DER, "\x30\x00", 2);
		assert(t && t->r && asn_REAL_is_base2(t->r));
		assert(check(&asn_DEF_TwoDefault, t));
		n = enc(&asn_DEF_TwoDefault, t, ATS_DER, out, sizeof(out));
		assert(n == 2 && !memcmp(out, "\x30\x00", 2));	/* the default is omitted */
		/* the base 10 value 1.5 is not the default: it is written */
		ASN_STRUCT_FREE(asn_DEF_Two, t->r);
		t->r = raw(DEC15);
		n = enc(&asn_DEF_TwoDefault, t, ATS_DER, out, sizeof(out));
		assert(n > 2);
		ASN_STRUCT_FREE(asn_DEF_TwoDefault, t);
	}

	/* DEFAULT { mantissa 3, base 2, exponent -1 } is the base 2 value */
	{
		Brace2_t *t = dec(&asn_DEF_Brace2, ATS_DER, "\x30\x00", 2);
		assert(t && t->r && asn_REAL_is_base2(t->r));
		n = enc(&asn_DEF_Brace2, t, ATS_DER, out, sizeof(out));
		assert(n == 2 && !memcmp(out, "\x30\x00", 2));
		/* the base 10 value 1.5 is another value: written */
		ASN_STRUCT_FREE(asn_DEF_REAL, t->r);
		t->r = raw(DEC15);
		n = enc(&asn_DEF_Brace2, t, ATS_DER, out, sizeof(out));
		assert(n > 2);
		ASN_STRUCT_FREE(asn_DEF_Brace2, t);
	}
	/* DEFAULT { mantissa 3, base 10, exponent -1 } is the base 10 value 0.3 */
	{
		Brace10_t *t = dec(&asn_DEF_Brace10, ATS_DER, "\x30\x00", 2);
		assert(t && t->r && !asn_REAL_is_base2(t->r) && t->r->size > 1);
		assert(asn_REAL_equals_decimal(t->r, "0.3"));
		assert(!asn_REAL_equals_decimal(t->r, "0.30000000000000004"));
		n = enc(&asn_DEF_Brace10, t, ATS_DER, out, sizeof(out));
		assert(n == 2 && !memcmp(out, "\x30\x00", 2));
		ASN_STRUCT_FREE(asn_DEF_Brace10, t);
	}

	printf("check-339 OK\n");
	return 0;
}
