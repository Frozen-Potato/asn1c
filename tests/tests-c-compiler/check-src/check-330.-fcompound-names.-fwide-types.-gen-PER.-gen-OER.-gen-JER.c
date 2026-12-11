/*
 * With -fwide-types the XER text realnumber is a base 10 value (X.680 21.8),
 * kept as the NR3 form of X.690 8.5.8 and 11.3.2, not as the nearest binary
 * number; a REAL single value contains the base 10 value only (21.3 NOTE,
 * 21.5 NOTE 1), a value range is by number (51.4.2 NOTE), and a DEFAULT is
 * the base 10 value. See 330-real-base10-OK.asn1 and check-331.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Any.h>
#include <Single.h>
#include <Union.h>
#include <Except.h>
#include <Range.h>
#include <Rec.h>
#include <Mem.h>

static size_t
enc(const asn_TYPE_descriptor_t *td, const void *p, enum asn_transfer_syntax ats,
    char *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, buf, size);
	assert(er.encoded >= 0 && (size_t)er.encoded < size);
	buf[er.encoded] = 0;
	/* The XER encoders end the document with a line feed */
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

static void
tohex(const char *b, size_t n, char *hex) {
	size_t i;
	for(i = 0; i < n; i++)
		sprintf(hex + 2 * i, "%02x", (unsigned char)b[i]);
	hex[2 * n] = 0;
}

/* <tag>value</tag> decoded as XER; NULL if refused */
static void *
dec_xer(const asn_TYPE_descriptor_t *td, const char *tag, const char *value) {
	char text[1024];
	snprintf(text, sizeof(text), "<%s>%s</%s>", tag, value, tag);
	return dec(td, ATS_BASIC_XER, text, strlen(text));
}

/*
 * The XER text of a realnumber (in) of Any: the DER bytes, the BASIC-XER and
 * the canonical XER text, then DER, OER and UPER decode back to the same.
 */
static void
form(const char *in, const char *der_hex, const char *xer_out,
     const char *cxer_out) {
	char text[1024], out[1024], hex[2048], out2[1024];
	size_t n;
	REAL_t *p, *q;
	enum asn_transfer_syntax back[3];
	int i;

	p = dec_xer(&asn_DEF_Any, "Any", in);
	if(!p) {
		fprintf(stderr, "%s: not decoded\n", in);
		abort();
	}
	assert(!asn_REAL_is_base2(p));
	n = enc(&asn_DEF_Any, p, ATS_DER, out, sizeof(out));
	tohex(out, n, hex);
	if(strcmp(hex, der_hex)) {
		fprintf(stderr, "%s: DER %s, expected %s\n", in, hex, der_hex);
		abort();
	}
	snprintf(text, sizeof(text), "<Any>%s</Any>", xer_out);
	enc(&asn_DEF_Any, p, ATS_BASIC_XER, out, sizeof(out));
	if(strcmp(out, text)) {
		fprintf(stderr, "%s: XER %s, expected %s\n", in, out, text);
		abort();
	}
	snprintf(text, sizeof(text), "<Any>%s</Any>", cxer_out);
	enc(&asn_DEF_Any, p, ATS_CANONICAL_XER, out, sizeof(out));
	if(strcmp(out, text)) {
		fprintf(stderr, "%s: CXER %s, expected %s\n", in, out, text);
		abort();
	}
	/* The binary encodings carry the same contents octets */
	back[0] = ATS_DER;
	back[1] = ATS_CANONICAL_OER;
	back[2] = ATS_UNALIGNED_BASIC_PER;
	for(i = 0; i < 3; i++) {
		n = enc(&asn_DEF_Any, p, back[i], out, sizeof(out));
		q = dec(&asn_DEF_Any, back[i], out, n);
		assert(q);
		assert(!asn_REAL_is_base2(q));
		enc(&asn_DEF_Any, q, ATS_BASIC_XER, out2, sizeof(out2));
		snprintf(text, sizeof(text), "<Any>%s</Any>", xer_out);
		assert(!strcmp(out2, text));
		assert(p->size == q->size && !memcmp(p->buf, q->buf, p->size));
		ASN_STRUCT_FREE(asn_DEF_Any, q);
	}
	ASN_STRUCT_FREE(asn_DEF_Any, p);
}

static int
single_xer(const char *value) {
	REAL_t *p = dec_xer(&asn_DEF_Single, "Single", value);
	int ok = p && check(&asn_DEF_Single, p);
	ASN_STRUCT_FREE(asn_DEF_Single, p);
	return ok;
}

int
main(void) {
	char out[1024];
	REAL_t *p, *b;
	Rec_t *r;
	Mem_t *m;
	size_t n;
	int i;

	/*
	 * X.690 11.3.2 NR3: the mantissa has neither a first nor a last zero
	 * digit, then "." and "E", the exponent is "+0" or has no plus sign.
	 * BASIC-XER writes a realnumber, canonical XER X.693 9.2.3.
	 * 09 07 03 "15.E-1" is 1.5 as 15 x 10^-1.
	 */
	form("1.5",    "09070331352e452d31",   "1.5",    "1.5E0");
	form("1.50",   "09070331352e452d31",   "1.5",    "1.5E0");
	form("15E-1",  "09070331352e452d31",   "1.5",    "1.5E0");
	form("0.15e1", "09070331352e452d31",   "1.5",    "1.5E0");
	form("1",      "090603312e452b30",     "1.0",    "1.0E0");
	form("100",    "090503312e4532",       "100.0",  "1.0E2");
	form("1E5",    "090503312e4535",       "100000.0", "1.0E5");
	form("-1.5E2", "0907032d31352e4531",   "-150.0", "-1.5E2");
	form("0.00120", "09070331322e452d34",  "0.0012", "1.2E-3");
	form("0.00001", "090603312e452d35",    "1.0E-5", "1.0E-5");
	form("1234.5678", "090d0331323334353637382e452d34",
	     "1234.5678", "1.2345678E3");
	/* Digits a double cannot hold are kept (X.680 21.5: M x 10^E) */
	form("3.14159265358979323846264338",
	     "0921033331343135393236353335383937393332333834363236343333382e452d3236",
	     "3.14159265358979323846264338", "3.14159265358979323846264338E0");
	/* Zeros are no base 10 values (X.680 21.3 NOTE, 21.8) */
	form("0",      "0900",                 "0",      "0");
	form("-0",     "090143",               "-0",     "-0");

	/* Not a realnumber (X.680 12.9), or out of the range of a double */
	{
		static const char *bad[] = {
			"", " ", "+1.5", "1.5.2", ".5", "00", "007.5", "0x10",
			"0.0", "-0.00", "1e", "e5", "inf", "NaN", "1,5", "1E400", "1E-400", "--1"
		};
		for(i = 0; i < (int)(sizeof(bad) / sizeof(bad[0])); i++) {
			p = dec_xer(&asn_DEF_Any, "Any", bad[i]);
			if(p) {
				fprintf(stderr, "'%s' must be refused\n", bad[i]);
				abort();
			}
		}
	}

	/* A REAL (1.5) holds the base 10 value 1.5 only (21.8, 21.3 NOTE) */
	assert(single_xer("1.5"));
	assert(single_xer("1.50"));
	assert(single_xer("15E-1"));
	assert(single_xer("0.15e1"));
	assert(!single_xer("2.5"));
	assert(!single_xer("-1.5"));
	assert(!single_xer("0"));
	assert(!single_xer("1.5000000000000002"));	/* the next double */
	p = calloc(1, sizeof(*p));
	assert(p);
	assert(asn_double2REAL(p, 1.5) == 0);	/* the base 2 value 1.5 */
	assert(asn_REAL_is_base2(p));
	assert(!check(&asn_DEF_Single, p));
	/* The same bytes after a DER round trip stay refused */
	n = enc(&asn_DEF_Single, p, ATS_DER, out, sizeof(out));
	b = dec(&asn_DEF_Single, ATS_DER, out, n);
	assert(b && asn_REAL_is_base2(b) && !check(&asn_DEF_Single, b));
	ASN_STRUCT_FREE(asn_DEF_Single, b);
	/* and the base 10 value from DER is accepted */
	b = dec_xer(&asn_DEF_Single, "Single", "1.5");
	n = enc(&asn_DEF_Single, b, ATS_DER, out, sizeof(out));
	ASN_STRUCT_FREE(asn_DEF_Single, b);
	b = dec(&asn_DEF_Single, ATS_DER, out, n);
	assert(b && !asn_REAL_is_base2(b) && check(&asn_DEF_Single, b));
	ASN_STRUCT_FREE(asn_DEF_Single, b);
	ASN_STRUCT_FREE(asn_DEF_Any, p);

	/* A union of single values, EXCEPT: the base 2 values are not in */
	for(i = 0; i < 2; i++) {
		REAL_t v;
		const char *s = i ? "2.5" : "1.5";
		double d = i ? 2.5 : 1.5;
		b = dec_xer(&asn_DEF_Union, "Union", s);
		assert(b && check(&asn_DEF_Union, b));
		ASN_STRUCT_FREE(asn_DEF_Union, b);
		memset(&v, 0, sizeof(v));
		assert(asn_double2REAL(&v, d) == 0);
		assert(!check(&asn_DEF_Union, &v));
		free(v.buf);
	}
	b = dec_xer(&asn_DEF_Union, "Union", "2.0");
	assert(b && !check(&asn_DEF_Union, b));
	ASN_STRUCT_FREE(asn_DEF_Union, b);
	/* (1.5..9.5 EXCEPT 2.5): the base 2 value 2.5 is not the excluded value */
	b = dec_xer(&asn_DEF_Except, "Except", "2.5");
	assert(b && !check(&asn_DEF_Except, b));
	ASN_STRUCT_FREE(asn_DEF_Except, b);
	b = dec_xer(&asn_DEF_Except, "Except", "2.6");
	assert(b && check(&asn_DEF_Except, b));
	ASN_STRUCT_FREE(asn_DEF_Except, b);
	{
		REAL_t v;
		memset(&v, 0, sizeof(v));
		assert(asn_double2REAL(&v, 2.5) == 0);
		assert(check(&asn_DEF_Except, &v));
		free(v.buf);
	}

	/* A value range is by number, in either base (51.4.2 NOTE) */
	for(i = 0; i < 6; i++) {
		static const char *s[] = { "1.5", "2", "2.5", "1.4", "2.6", "1.5000000000001" };
		static const double d[] = { 1.5, 2.0, 2.5, 1.4, 2.6, 1.5000000000001 };
		static const int in[] = { 1, 1, 1, 0, 0, 1 };
		REAL_t v;
		b = dec_xer(&asn_DEF_Range, "Range", s[i]);
		assert(b && check(&asn_DEF_Range, b) == in[i]);
		ASN_STRUCT_FREE(asn_DEF_Range, b);
		memset(&v, 0, sizeof(v));
		assert(asn_double2REAL(&v, d[i]) == 0);
		assert(check(&asn_DEF_Range, &v) == in[i]);
		free(v.buf);
	}

	/* DEFAULT 1.5 is the base 10 value 1.5 (21.8) */
	r = dec(&asn_DEF_Rec, ATS_BASIC_XER, "<Rec><a>1.5</a><b>1</b></Rec>", 29);
	assert(r);
	/* DER omits it (X.690 11.5): SEQUENCE { b } only */
	n = enc(&asn_DEF_Rec, r, ATS_DER, out, sizeof(out));
	{
		char hex[64];
		tohex(out, n, hex);
		assert(!strcmp(hex, "3003810101"));
	}
	ASN_STRUCT_FREE(asn_DEF_Rec, r);
	/* An absent member is the default, a base 10 value */
	r = dec(&asn_DEF_Rec, ATS_DER, "\x30\x03\x81\x01\x01", 5);
	assert(r && r->a && !asn_REAL_is_base2(r->a));
	enc(&asn_DEF_Rec, r, ATS_BASIC_XER, out, sizeof(out));
	assert(strstr(out, "<a>1.5</a>"));
	ASN_STRUCT_FREE(asn_DEF_Rec, r);
	/* The base 2 value 1.5 is another value: it is not omitted */
	r = calloc(1, sizeof(*r));
	assert(r);
	r->a = calloc(1, sizeof(*r->a));
	assert(r->a && asn_double2REAL(r->a, 1.5) == 0);
	n = enc(&asn_DEF_Rec, r, ATS_DER, out, sizeof(out));
	{
		char hex[64];
		tohex(out, n, hex);
		assert(!strcmp(hex, "3005800380ff03"));
	}
	ASN_STRUCT_FREE(asn_DEF_Rec, r);
	/* the base 10 value 1.5 decoded from DER is omitted again */
	r = dec(&asn_DEF_Rec, ATS_DER, "\x30\x09\x80\x07\x03\x31\x35\x2e\x45\x2d\x31", 11);
	assert(r && r->a);
	n = enc(&asn_DEF_Rec, r, ATS_DER, out, sizeof(out));
	assert(n == 2);
	ASN_STRUCT_FREE(asn_DEF_Rec, r);

	/* A member of a SEQUENCE */
	m = dec(&asn_DEF_Mem, ATS_BASIC_XER,
	        "<Mem><s>1.5</s><r>2</r></Mem>", 29);
	assert(m && check(&asn_DEF_Mem, m));
	ASN_STRUCT_FREE(asn_DEF_Mem, m);
	m = dec(&asn_DEF_Mem, ATS_BASIC_XER,
	        "<Mem><s>1.6</s></Mem>", 21);
	assert(m && !check(&asn_DEF_Mem, m));
	ASN_STRUCT_FREE(asn_DEF_Mem, m);

	printf("OK\n");
	return 0;
}
