/*
 * JER and the digits of a base 10 REAL_t under -fwide-types (X.697 23, X.693
 * 9.2.3, X.690 8.5.8). See 331-real-base10-jer-OK.asn1 and check-330.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Any.h>
#include <Ten.h>
#include <Seq.h>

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
dec_str(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
        const char *text) {
	return dec(td, ats, text, strlen(text));
}

static void
tohex(const char *b, size_t n, char *hex) {
	size_t i;
	for(i = 0; i < n; i++)
		sprintf(hex + 2 * i, "%02x", (unsigned char)b[i]);
	hex[2 * n] = 0;
}

/* The DER of the value given as JER text, as hex; "" if refused */
static void
jer_der(const asn_TYPE_descriptor_t *td, const char *jer, char *hex) {
	char out[512];
	size_t n;
	void *p = dec_str(td, ATS_JER, jer);
	hex[0] = 0;
	if(!p) return;
	n = enc(td, p, ATS_DER, out, sizeof(out));
	tohex(out, n, hex);
	ASN_STRUCT_FREE(*td, p);
}

#define JER_DER(td, jer, expect) do { \
	char hex[1024]; \
	jer_der(&asn_DEF_##td, jer, hex); \
	if(strcmp(hex, expect)) { \
		fprintf(stderr, "%s JER %s: DER %s, expected %s\n", #td, jer, hex, expect); \
		abort(); } } while(0)

/* The XER text of the value given as JER text; "" if refused */
static void
jer_xer(const asn_TYPE_descriptor_t *td, const char *jer, int *base2,
        char *out, size_t size) {
	void *p = dec_str(td, ATS_JER, jer);
	out[0] = 0;
	if(!p) return;
	*base2 = asn_REAL_is_base2((const REAL_t *)p);
	enc(td, p, ATS_BASIC_XER, out, size);
	ASN_STRUCT_FREE(*td, p);
}

#define JER_XER(td, jer, base2_expect, expect) do { \
	char out[512]; \
	int b2 = -1; \
	jer_xer(&asn_DEF_##td, jer, &b2, out, sizeof(out)); \
	if(strcmp(out, expect) || (out[0] && b2 != (base2_expect))) { \
		fprintf(stderr, "%s JER %s: XER %s base2 %d, expected %s %d\n", #td, jer, out, b2, expect, base2_expect); \
		abort(); } } while(0)

/* The JER text of the value given as DER hex-less bytes */
static void
der_jer(const asn_TYPE_descriptor_t *td, const void *der, size_t len,
        enum asn_transfer_syntax ats, char *out, size_t size) {
	/* der is the contents octets of a REAL, under 128 of them */
	char tlv[256];
	void *p;
	assert(len < 128);
	tlv[0] = 9;
	tlv[1] = (char)len;
	memcpy(tlv + 2, der, len);
	p = dec(td, ATS_BER, tlv, len + 2);
	assert(p);
	enc(td, p, ats, out, size);
	ASN_STRUCT_FREE(*td, p);
}

#define DER_JER(td, bytes, expect) do { \
	char out[512]; \
	der_jer(&asn_DEF_##td, bytes, sizeof(bytes) - 1, ATS_JER_MINIFIED, out, sizeof(out)); \
	if(strcmp(out, expect)) { \
		fprintf(stderr, "%s: JER %s, expected %s\n", #td, out, expect); \
		abort(); } } while(0)

#define DER_XER(td, bytes, expect) do { \
	char out[512]; \
	der_jer(&asn_DEF_##td, bytes, sizeof(bytes) - 1, ATS_BASIC_XER, out, sizeof(out)); \
	if(strcmp(out, expect)) { \
		fprintf(stderr, "%s: XER %s, expected %s\n", #td, out, expect); \
		abort(); } } while(0)

int
main(void) {
	char out[1024], hex[1024];
	REAL_t *p, *q;
	Seq_t *s;
	size_t n;
	int i;

	/* X.697 23.4 and the example: a base 10 value is an object */
	p = dec_str(&asn_DEF_Any, ATS_BASIC_XER, "<Any>14</Any>");
	assert(p && !asn_REAL_is_base2(p));
	enc(&asn_DEF_Any, p, ATS_JER_MINIFIED, out, sizeof(out));
	assert(!strcmp(out, "{\"base10Value\":14.0}"));
	enc(&asn_DEF_Any, p, ATS_JER, out, sizeof(out));
	assert(strstr(out, "\"base10Value\": 14.0"));
	ASN_STRUCT_FREE(asn_DEF_Any, p);
	/* ... that decodes to the base 10 value, in the NR3 form */
	JER_XER(Any, "{\"base10Value\": 14}", 0, "<Any>14.0</Any>");
	JER_XER(Any, "{\"base10Value\": 1.4e1}", 0, "<Any>14.0</Any>");
	JER_XER(Any, "{ \"base10Value\" : 14.00 }", 0, "<Any>14.0</Any>");
	JER_XER(Any, "{\"base10Value\": -0.015}", 0, "<Any>-0.015</Any>");
	JER_XER(Any, "{\"base10Value\": 1E+2}", 0, "<Any>100.0</Any>");
	/* a zero is no base 10 value: plus zero */
	JER_DER(Any, "{\"base10Value\": 0}", "0900");
	/* a JSON number of an unconstrained REAL is a base 2 value (23.1.2) */
	JER_DER(Any, "1.5", "090380ff03");
	JER_DER(Any, "14", "0903800107");
	JER_DER(Any, "-0.5", "0903c0ff01");
	JER_DER(Any, "\"-0\"", "090143");
	JER_DER(Any, "\"INF\"", "090140");
	JER_DER(Any, "\"-INF\"", "090141");
	JER_DER(Any, "\"NaN\"", "090142");
	/* not a number, or two members, or another member */
	JER_DER(Any, "{\"base10Value\": \"1.5\"}", "");
	JER_DER(Any, "{\"base10Value\": 1.5, \"x\": 1}", "");
	JER_DER(Any, "{\"base2Value\": 1.5}", "");
	/* a base 10 value beyond a double is held by its digits (X.680 21.3) */
	JER_DER(Any, "{\"base10Value\": 1E400}", "090703312e45343030");
	/* a JSON number is a base 2 value, read exactly beyond a double (X.697 23.3): 5^400 x 2^400 */
	JER_DER(Any, "1E400", "097881019001b4ec7f91973ff3cb1ccf26fbc177c38db6e54582de258ff5190b8bc150afadb38030e5d0b7bf50120e5c0e6ad18e629853ce9946a0b2eccf6cfde0af8634bf8dc5a427fe4236ce5959baa0e776cdb47c4813e1e0c75ca271e1d059e08e4996aa4193a48ad3a24633ebdb32e9f0b824377e2fa9c1");
	/* no dyadic fraction: no base 2 value */
	JER_DER(Any, "1E-400", "");
	JER_DER(Any, "01.5", "");
	JER_DER(Any, "+1.5", "");

	/* A type whose base is 10 only: a JSON number is a base 10 value (23.1.4) */
	p = dec_str(&asn_DEF_Ten, ATS_BASIC_XER, "<Ten>1.5</Ten>");
	assert(p);
	enc(&asn_DEF_Ten, p, ATS_JER_MINIFIED, out, sizeof(out));
	assert(!strcmp(out, "1.5"));
	ASN_STRUCT_FREE(asn_DEF_Ten, p);
	JER_XER(Ten, "1.5", 0, "<Ten>1.5</Ten>");
	JER_XER(Ten, "15E-1", 0, "<Ten>1.5</Ten>");
	JER_XER(Ten, "-1.5e0", 0, "<Ten>-1.5</Ten>");
	JER_XER(Ten, "0", 0, "<Ten>0</Ten>");
	JER_XER(Ten, "\"-0\"", 0, "<Ten>-0</Ten>");
	JER_XER(Ten, "{\"base10Value\": 1.5}", 0, "<Ten>1.5</Ten>");
	JER_XER(Ten, "01.5", 0, "");
	/* it passes the constraint, the base 2 value does not by its mantissa */
	p = dec_str(&asn_DEF_Ten, ATS_JER, "1.5");
	assert(p && !asn_REAL_is_base2(p));
	{
		char eb[128];
		size_t el = sizeof(eb);
		assert(asn_check_constraints(&asn_DEF_Ten, p, eb, &el) == 0);
	}
	ASN_STRUCT_FREE(asn_DEF_Ten, p);

	/* Base 10 contents octets of any ISO 6093 form (X.690 8.5.8): the digits */
	DER_JER(Any, "\x01" "100", "{\"base10Value\":100}");
	DER_JER(Any, "\x01" "-15", "{\"base10Value\":-15}");
	DER_JER(Any, "\x02" "1.50", "{\"base10Value\":1.50}");
	DER_JER(Any, "\x02" "1,50", "{\"base10Value\":1.50}");
	DER_JER(Any, "\x02" ".015", "{\"base10Value\":0.015}");
	DER_JER(Any, "\x03" "15.E-1", "{\"base10Value\":1.5}");
	DER_JER(Any, "\x03" "+1.5e2", "{\"base10Value\":1.5E2}");
	DER_JER(Any, "\x03" "1.5E+0010", "{\"base10Value\":1.5E0010}");
	DER_XER(Any, "\x02" "1.50", "<Any>1.5</Any>");
	/* the NR3 form of X.690 11.3.2 is written as the number it is */
	DER_JER(Any, "\x03" "15.E-1", "{\"base10Value\":1.5}");
	/* more digits than a double has: they are kept, in XER and in JER */
	DER_XER(Any, "\x03" "123456789012345678901234567890.E-10",
	        "<Any>1.2345678901234567890123456789E19</Any>");
	DER_JER(Any, "\x03" "123456789012345678901234567890.E-10",
	        "{\"base10Value\":1.2345678901234567890123456789e19}");
	DER_XER(Any, "\x03" "0.1000000001", "<Any>0.1000000001</Any>");

	/* An encoding that is no ISO 6093 number, or has no double: refused */
	p = dec(&asn_DEF_Any, ATS_BER, "\x09\x04\x03" "1.x", 6);
	assert(p);
	{
		asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_BASIC_XER,
		    &asn_DEF_Any, p, out, sizeof(out));
		assert(er.encoded < 0);
	}
	ASN_STRUCT_FREE(asn_DEF_Any, p);

	/* Round trips of the same base 10 value through every syntax */
	{
		static const char *v[] = {
			"1.5", "-1.5", "100", "0.0012", "1E5", "123456.789", "2.5E-7",
			"1.7976931348623157E308", "0.00012345", "5E-324", "-0", "0"
		};
		for(i = 0; i < (int)(sizeof(v) / sizeof(v[0])); i++) {
			enum asn_transfer_syntax via[] = {
				ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_BASIC_PER,
				ATS_ALIGNED_BASIC_PER, ATS_JER, ATS_JER_MINIFIED,
				ATS_CANONICAL_XER, ATS_BASIC_XER
			};
			char first[512], again[512];
			int k;
			snprintf(out, sizeof(out), "<Any>%s</Any>", v[i]);
			p = dec_str(&asn_DEF_Any, ATS_BASIC_XER, out);
			assert(p);
			enc(&asn_DEF_Any, p, ATS_BASIC_XER, first, sizeof(first));
			for(k = 0; k < (int)(sizeof(via) / sizeof(via[0])); k++) {
				char wire[512];
				n = enc(&asn_DEF_Any, p, via[k], wire, sizeof(wire));
				q = dec(&asn_DEF_Any, via[k], wire, n);
				if(!q) {
					fprintf(stderr, "%s: syntax %d not decoded\n", v[i], (int)via[k]);
					abort();
				}
				enc(&asn_DEF_Any, q, ATS_BASIC_XER, again, sizeof(again));
				if(strcmp(first, again)) {
					fprintf(stderr, "%s: %s then %s (syntax %d)\n", v[i], first, again, (int)via[k]);
					abort();
				}
				/* the binary syntaxes keep the contents octets; JER keeps the digits it was given */
				assert(k >= 4 || (p->size == q->size && !memcmp(p->buf, q->buf, p->size)));
				assert(!asn_REAL_is_base2(q));
				ASN_STRUCT_FREE(asn_DEF_Any, q);
			}
			ASN_STRUCT_FREE(asn_DEF_Any, p);
		}
	}

	/* A member: a base 10 value of the SEQUENCE, base 10 only in Ten */
	s = dec_str(&asn_DEF_Seq, ATS_BASIC_XER, "<Seq><a>1.5</a><b>2.5</b></Seq>");
	assert(s && !asn_REAL_is_base2(&s->a) && s->b && !asn_REAL_is_base2(s->b));
	enc(&asn_DEF_Seq, s, ATS_JER_MINIFIED, out, sizeof(out));
	assert(!strcmp(out, "{\"a\":{\"base10Value\":1.5},\"b\":2.5}"));
	ASN_STRUCT_FREE(asn_DEF_Seq, s);
	s = dec_str(&asn_DEF_Seq, ATS_JER, "{\"a\": 1.5, \"b\": 2.5}");
	assert(s && asn_REAL_is_base2(&s->a) && s->b && !asn_REAL_is_base2(s->b));
	ASN_STRUCT_FREE(asn_DEF_Seq, s);

	(void)hex;
	printf("OK\n");
	return 0;
}
