/*
 * GeneralString, GraphicString, TeletexString, T61String and VideotexString
 * in XER: one octet is the character with the same code (U+0000..U+00FF),
 * control characters use the X.680 12.15.5 escape sequences, the octets
 * 0x80..0xFF are written as UTF-8, no hexadecimal.
 * The BER/DER, OER and PER encodings are unchanged (see 218-*.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <GS.h>
#include <GrS.h>
#include <TS.h>
#include <T61S.h>
#include <VS.h>
#include <Rec.h>

typedef struct {
	uint8_t buf[4096];
	size_t size;
} bytes_t;

static int
enc(const asn_TYPE_descriptor_t *td, const void *st, enum asn_transfer_syntax ts,
    bytes_t *out) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ts, td, st, out->buf,
						 sizeof(out->buf) - 1);
	if(er.encoded < 0) return -1;
	out->size = (size_t)er.encoded;
	out->buf[out->size] = 0;
	return 0;
}

/* The XER text without the outermost tags (and a trailing newline) */
static void
check_xer(const asn_TYPE_descriptor_t *td, const void *st, const char *tag,
	  const char *expect) {
	bytes_t x;
	char open[40], close[40];
	size_t n = strlen(expect);
	memset(&x, 0, sizeof(x));
	assert(enc(td, st, ATS_BASIC_XER, &x) == 0);
	/* The basic form ends with a newline, the canonical one does not */
	assert(x.size > 0 && x.buf[x.size - 1] == '\n');
	x.size--;
	x.buf[x.size] = 0;
	snprintf(open, sizeof(open), "<%s>", tag);
	snprintf(close, sizeof(close), "</%s>", tag);
	assert(x.size == strlen(open) + n + strlen(close));
	assert(memcmp(x.buf, open, strlen(open)) == 0);
	assert(memcmp(x.buf + strlen(open), expect, n) == 0);
	assert(memcmp(x.buf + strlen(open) + n, close, strlen(close)) == 0);
	/* The canonical form is the same, but for an empty value */
	memset(&x, 0, sizeof(x));
	assert(enc(td, st, ATS_CANONICAL_XER, &x) == 0);
	if(!n) {
		snprintf(open, sizeof(open), "<%s/>", tag);
		assert(x.size == strlen(open));
		assert(memcmp(x.buf, open, x.size) == 0);
		return;
	}
	assert(x.size == strlen(open) + n + strlen(close));
	assert(memcmp(x.buf + strlen(open), expect, n) == 0);
}

static void
set_oct(OCTET_STRING_t *os, const void *p, size_t n) {
	assert(OCTET_STRING_fromBuf(os, (const char *)p, (int)n) == 0);
}

/* Decode the XER text; return 0 and compare to the octets, or -1 if refused */
static int
dec_xer(const asn_TYPE_descriptor_t *td, const char *xml, const void *want,
	size_t want_n) {
	void *back = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &back, xml,
				       strlen(xml));
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, back);
		return -1;
	}
	assert(back);
	{
		const OCTET_STRING_t *os = (const OCTET_STRING_t *)back;
		assert(os->size == want_n);
		assert(want_n == 0 || memcmp(os->buf, want, want_n) == 0);
	}
	ASN_STRUCT_FREE(*td, back);
	return 0;
}

static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st,
	  enum asn_transfer_syntax ts) {
	bytes_t a;
	void *back = 0;
	asn_dec_rval_t rv;
	memset(&a, 0, sizeof(a));
	assert(enc(td, st, ts, &a) == 0);
	rv = asn_decode(0, ts, td, &back, a.buf, a.size);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, back);
}

static void
check_one(const asn_TYPE_descriptor_t *td, const char *tag, uint8_t der_tag) {
	static const uint8_t ctl[] = { 'a', 0x00, 0x01, 0x09, 0x0a, 0x0d, 0x1b,
				       0x1f, '<', '>', '&', 'z' };
	static const char ctl_xml[] =
		"a<nul/><soh/>\t\n\r<esc/><is1/>&lt;&gt;&amp;z";
	static const uint8_t high[] = { 0x80, 0xa4, 0xc3, 0xe9, 0xff, 0x7f, 'x' };
	static const char high_xml[] =
		"\xc2\x80\xc2\xa4\xc3\x83\xc3\xa9\xc3\xbf\x7f" "x";
	OCTET_STRING_t os;
	bytes_t d;
	size_t i;

	memset(&os, 0, sizeof(os));

	/* Plain ASCII */
	set_oct(&os, "Hello, World 4142", 17);
	check_xer(td, &os, tag, "Hello, World 4142");
	roundtrip(td, &os, ATS_BASIC_XER);
	roundtrip(td, &os, ATS_CANONICAL_XER);
	memset(&d, 0, sizeof(d));
	assert(enc(td, &os, ATS_DER, &d) == 0);	/* DER bytes unchanged */
	assert(d.size == 19 && d.buf[0] == der_tag && d.buf[1] == 17);
	assert(memcmp(d.buf + 2, "Hello, World 4142", 17) == 0);
	OCTET_STRING_free(td, &os, ASFM_FREE_UNDERLYING);

	/* Control characters and the markup characters */
	memset(&os, 0, sizeof(os));
	set_oct(&os, ctl, sizeof(ctl));
	check_xer(td, &os, tag, ctl_xml);
	roundtrip(td, &os, ATS_BASIC_XER);
	roundtrip(td, &os, ATS_CANONICAL_XER);
	memset(&d, 0, sizeof(d));
	assert(enc(td, &os, ATS_DER, &d) == 0);
	assert(d.size == 2 + sizeof(ctl) && d.buf[0] == der_tag
	       && d.buf[1] == sizeof(ctl));
	assert(memcmp(d.buf + 2, ctl, sizeof(ctl)) == 0);
	OCTET_STRING_free(td, &os, ASFM_FREE_UNDERLYING);

	/* Octets >= 0x80 (U+0080..U+00FF, two octets of UTF-8 each) */
	memset(&os, 0, sizeof(os));
	set_oct(&os, high, sizeof(high));
	check_xer(td, &os, tag, high_xml);
	roundtrip(td, &os, ATS_BASIC_XER);
	roundtrip(td, &os, ATS_CANONICAL_XER);
	memset(&d, 0, sizeof(d));
	assert(enc(td, &os, ATS_DER, &d) == 0);
	assert(d.size == 2 + sizeof(high) && d.buf[0] == der_tag);
	assert(memcmp(d.buf + 2, high, sizeof(high)) == 0);
	OCTET_STRING_free(td, &os, ASFM_FREE_UNDERLYING);

	/* All 256 octets */
	memset(&os, 0, sizeof(os));
	{
		uint8_t all[256];
		for(i = 0; i < 256; i++) all[i] = (uint8_t)i;
		set_oct(&os, all, 256);
		roundtrip(td, &os, ATS_BASIC_XER);
		roundtrip(td, &os, ATS_CANONICAL_XER);
		roundtrip(td, &os, ATS_BASIC_OER);
		roundtrip(td, &os, ATS_UNALIGNED_BASIC_PER);
		roundtrip(td, &os, ATS_DER);
	}
	OCTET_STRING_free(td, &os, ASFM_FREE_UNDERLYING);

	/* Empty */
	memset(&os, 0, sizeof(os));
	set_oct(&os, "", 0);
	check_xer(td, &os, tag, "");
	roundtrip(td, &os, ATS_BASIC_XER);
	OCTET_STRING_free(td, &os, ASFM_FREE_UNDERLYING);

	/* Decoding: character references, and no hexadecimal any more */
	{
		char xml[100];
		snprintf(xml, sizeof(xml), "<%s>&#xE9;&#233;&#x41;&#10;&#x7f;"
			 "<tab/></%s>", tag, tag);
		assert(dec_xer(td, xml, "", 0) != 0);	/* "<tab/>": unknown */
		snprintf(xml, sizeof(xml), "<%s>&#xE9;&#233;&#x41;&#10;&#x7f;"
			 "</%s>", tag, tag);
		assert(dec_xer(td, xml, "\xe9\xe9" "A\n\x7f", 5) == 0);
		snprintf(xml, sizeof(xml), "<%s>4142</%s>", tag, tag);
		assert(dec_xer(td, xml, "4142", 4) == 0); /* the characters */
		snprintf(xml, sizeof(xml), "<%s>41 42</%s>", tag, tag);
		assert(dec_xer(td, xml, "41 42", 5) == 0);
		/* Not representable: above U+00FF, invalid UTF-8, NUL ref */
		snprintf(xml, sizeof(xml), "<%s>&#x100;</%s>", tag, tag);
		assert(dec_xer(td, xml, "", 0) != 0);
		snprintf(xml, sizeof(xml), "<%s>\xe2\x82\xac</%s>", tag, tag);
		assert(dec_xer(td, xml, "", 0) != 0);
		snprintf(xml, sizeof(xml), "<%s>\xc3</%s>", tag, tag);
		assert(dec_xer(td, xml, "", 0) != 0);
		snprintf(xml, sizeof(xml), "<%s>\xe9</%s>", tag, tag);
		assert(dec_xer(td, xml, "", 0) != 0);	/* raw 0xE9 is not UTF-8 */
		snprintf(xml, sizeof(xml), "<%s>&#0;</%s>", tag, tag);
		assert(dec_xer(td, xml, "", 0) != 0);
		snprintf(xml, sizeof(xml), "<%s>&bogus;</%s>", tag, tag);
		assert(dec_xer(td, xml, "", 0) != 0);
		snprintf(xml, sizeof(xml), "<%s>a<nul/>b<dc4/></%s>", tag, tag);
		assert(dec_xer(td, xml, "a\0b\x14", 4) == 0);
	}
}

static void
check_rec(void) {
	Rec_t r;
	bytes_t x;
	void *back = 0;
	asn_dec_rval_t rv;
	static const char want[] =
		"<Rec><a>A\xc3\xa9<nul/>&amp;</a><b>\xc2\x80z</b></Rec>";
	memset(&r, 0, sizeof(r));
	set_oct(&r.a, "A\xe9\x00&", 4);
	r.b = (VideotexString_t *)calloc(1, sizeof(*r.b));
	assert(r.b);
	set_oct(r.b, "\x80z", 2);
	memset(&x, 0, sizeof(x));
	assert(enc(&asn_DEF_Rec, &r, ATS_CANONICAL_XER, &x) == 0);
	assert(x.size == sizeof(want) - 1);
	assert(memcmp(x.buf, want, x.size) == 0);
	rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_Rec, &back, x.buf, x.size);
	assert(rv.code == RC_OK);
	assert(asn_DEF_Rec.op->compare_struct(&asn_DEF_Rec, &r, back) == 0);
	ASN_STRUCT_FREE(asn_DEF_Rec, back);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Rec, &r);
}

int
main(void) {
	check_one(&asn_DEF_GS, "GS", 0x1b);	/* [UNIVERSAL 27] */
	check_one(&asn_DEF_GrS, "GrS", 0x19);	/* [UNIVERSAL 25] */
	check_one(&asn_DEF_TS, "TS", 0x14);	/* [UNIVERSAL 20] */
	check_one(&asn_DEF_T61S, "T61S", 0x14);
	check_one(&asn_DEF_VS, "VS", 0x15);	/* [UNIVERSAL 21] */
	check_rec();
	return 0;
}
