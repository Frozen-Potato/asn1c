/*
 * XER encoding of BMPString and UniversalString (X.680 12.15, X.693 8.1.1):
 * - "&", "<", ">" are written as "&amp;", "&lt;", "&gt;" (12.15.4);
 * - the control characters 0-8, 11, 12, 14-31 are written as the Table 3
 *   tags (12.15.5); HT, LF and CR are written as they are, as the OCTET
 *   STRING based types do (X.693 requires a reference for them only in an
 *   attribute value, 20.3.15); QUOTATION MARK and APOSTROPHE are not special
 *   in element content;
 * - a value that is not an xmlcstring (12.15.1: a surrogate, FFFE, FFFF,
 *   above 10FFFF) is refused by the BASIC-XER and the CANONICAL-XER encoder;
 * - the output decodes back to the same value, and the print function
 *   (not XER) still writes the raw characters.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Bmp.h>
#include <Uni.h>

static const char *table3[32] = {
	"nul", "soh", "stx", "etx", "eot", "enq", "ack", "bel", "bs", 0, 0,
	"vt", "ff", 0, "so", "si", "dle", "dc1", "dc2", "dc3", "dc4", "nak",
	"syn", "etb", "can", "em", "sub", "esc", "is4", "is3", "is2", "is1"
};

struct sink { char buf[2048]; size_t n; };

static int
sink_cb(const void *b, size_t n, void *key) {
	struct sink *s = (struct sink *)key;
	assert(s->n + n < sizeof(s->buf));
	memcpy(s->buf + s->n, b, n);
	s->n += n;
	s->buf[s->n] = 0;
	return 0;
}

/* Build a value of td from code points (2 or 4 octets each, big endian). */
static void *
mk(const asn_TYPE_descriptor_t *td, int wide, const uint32_t *cp, size_t n) {
	OCTET_STRING_t *st = (OCTET_STRING_t *)calloc(1, sizeof(*st));
	size_t i;
	(void)td;
	assert(st);
	st->buf = (uint8_t *)calloc(1, n * wide + 1);
	assert(st->buf);
	st->size = n * wide;
	for(i = 0; i < n; i++) {
		uint8_t *b = st->buf + i * wide;
		if(wide == 4) {
			b[0] = cp[i] >> 24; b[1] = cp[i] >> 16;
			b[2] = cp[i] >> 8; b[3] = cp[i];
		} else {
			b[0] = cp[i] >> 8; b[1] = cp[i];
		}
	}
	return st;
}

/* Encodes; returns encoded (-1 on refusal), the text without the final LF. */
static ssize_t
enc(const asn_TYPE_descriptor_t *td, void *st, enum xer_encoder_flags_e fl,
    struct sink *s) {
	asn_enc_rval_t er;
	s->n = 0; s->buf[0] = 0;
	er = xer_encode(td, st, fl, sink_cb, s);
	if(s->n && s->buf[s->n - 1] == '\n') s->buf[--s->n] = 0;
	return er.encoded;
}

/* Both encoders must write exactly want; then it must decode back. */
static void
expect(const asn_TYPE_descriptor_t *td, const char *tag, int wide,
       const uint32_t *cp, size_t n, const char *body) {
	char want[2048];
	void *st = mk(td, wide, cp, n);
	void *back = 0;
	struct sink s;
	asn_dec_rval_t rv;
	enum xer_encoder_flags_e fl[2];
	int i;

	snprintf(want, sizeof(want), "<%s>%s</%s>", tag, body, tag);
	fl[0] = XER_F_BASIC;
	fl[1] = XER_F_CANONICAL;
	for(i = 0; i < 2; i++) {
		/* CANONICAL-XER: the empty-element tag (X.693 9.1.4) */
		if(fl[i] == XER_F_CANONICAL && !*body)
			snprintf(want, sizeof(want), "<%s/>", tag);
		assert(enc(td, st, fl[i], &s) >= 0);
		if(strcmp(s.buf, want) != 0) {
			fprintf(stderr, "%s (flags %d): got  %s\n"
				"%s (flags %d): want %s\n",
				tag, i, s.buf, tag, i, want);
			assert(0);
		}
	}
	rv = xer_decode(0, td, &back, want, strlen(want));
	assert(rv.code == RC_OK);
	assert(((OCTET_STRING_t *)back)->size == ((OCTET_STRING_t *)st)->size);
	assert(memcmp(((OCTET_STRING_t *)back)->buf,
		      ((OCTET_STRING_t *)st)->buf,
		      ((OCTET_STRING_t *)st)->size) == 0);
	ASN_STRUCT_FREE(*td, back);
	ASN_STRUCT_FREE(*td, st);
}

static void
refuse(const asn_TYPE_descriptor_t *td, int wide, uint32_t c) {
	uint32_t cp[3];
	void *st;
	struct sink s;
	cp[0] = 'a'; cp[1] = c; cp[2] = 'b';
	st = mk(td, wide, cp, 3);
	if(enc(td, st, XER_F_BASIC, &s) != -1
	|| enc(td, st, XER_F_CANONICAL, &s) != -1) {
		fprintf(stderr, "code point %lx not refused\n", (unsigned long)c);
		assert(0);
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
family(const asn_TYPE_descriptor_t *td, const char *tag, int wide) {
	uint32_t cp[8];
	char body[64];
	uint32_t c;

	/* & < > " ' : only the first three are escaped */
	cp[0] = 'a'; cp[1] = '&'; cp[2] = '<'; cp[3] = '>';
	cp[4] = '"'; cp[5] = '\''; cp[6] = 'z';
	expect(td, tag, wide, cp, 7, "a&amp;&lt;&gt;\"'z");

	/* Each control character, in the middle of text */
	for(c = 0; c < 32; c++) {
		cp[0] = 'a'; cp[1] = c; cp[2] = 'b';
		if(table3[c])
			snprintf(body, sizeof(body), "a<%s/>b", table3[c]);
		else
			snprintf(body, sizeof(body), "a%cb", (int)c);
		expect(td, tag, wide, cp, 3, body);
	}
	/* HT, LF, CR are written as they are */
	cp[0] = 9; cp[1] = 10; cp[2] = 13;
	expect(td, tag, wide, cp, 3, "\t\n\r");

	/* SPACE, DEL, an empty value */
	cp[0] = ' '; cp[1] = 0x7f;
	expect(td, tag, wide, cp, 2, " \x7f");
	expect(td, tag, wide, cp, 0, "");

	/* Non-ASCII BMP characters and the edges of the xmlcstring ranges */
	cp[0] = 0xe9; cp[1] = 0x20ac; cp[2] = 0xd7ff; cp[3] = 0xe000;
	cp[4] = 0xfffd; cp[5] = 0x7ff; cp[6] = 0x800;
	expect(td, tag, wide, cp, 7,
	       "\xc3\xa9\xe2\x82\xac\xed\x9f\xbf\xee\x80\x80\xef\xbf\xbd"
	       "\xdf\xbf\xe0\xa0\x80");

	/* Escaped markup next to non-ASCII text */
	cp[0] = 0xe9; cp[1] = '<'; cp[2] = 0xe9;
	expect(td, tag, wide, cp, 3, "\xc3\xa9&lt;\xc3\xa9");

	/* Not an xmlcstring character: the encoder fails */
	refuse(td, wide, 0xd800);
	refuse(td, wide, 0xdbff);
	refuse(td, wide, 0xdc00);
	refuse(td, wide, 0xdfff);
	refuse(td, wide, 0xfffe);
	refuse(td, wide, 0xffff);
	if(wide == 4) {
		refuse(td, wide, 0x110000);
		refuse(td, wide, 0x7fffffff);
		refuse(td, wide, 0xffffffffu);
	}
}

static void
printed(const asn_TYPE_descriptor_t *td, int wide, const uint32_t *cp, size_t n,
        const char *want) {
	void *st = mk(td, wide, cp, n);
	struct sink s;
	s.n = 0; s.buf[0] = 0;
	assert(td->op->print_struct(td, st, 0, sink_cb, &s) == 0);
	if(strcmp(s.buf, want) != 0) {
		fprintf(stderr, "print: got %s, want %s\n", s.buf, want);
		assert(0);
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	uint32_t cp[8];

	family(&asn_DEF_Bmp, "Bmp", 2);
	family(&asn_DEF_Uni, "Uni", 4);

	/* UniversalString characters above FFFF (4-octet UTF-8) */
	cp[0] = 0x10000; cp[1] = '&'; cp[2] = 0x1f600; cp[3] = 0x10ffff;
	cp[4] = 0xe0000;
	expect(&asn_DEF_Uni, "Uni", 4, cp, 5,
	       "\xf0\x90\x80\x80&amp;\xf0\x9f\x98\x80\xf4\x8f\xbf\xbf"
	       "\xf3\xa0\x80\x80");

	/* The print function is not XER: no escapes, raw characters */
	cp[0] = 'a'; cp[1] = '&'; cp[2] = '<'; cp[3] = 1; cp[4] = 0xe9;
	printed(&asn_DEF_Bmp, 2, cp, 5, "a&<\001\xc3\xa9");
	printed(&asn_DEF_Uni, 4, cp, 5, "a&<\001\xc3\xa9");
	cp[0] = 0x1f600;
	printed(&asn_DEF_Uni, 4, cp, 1, "\xf0\x9f\x98\x80");
	return 0;
}
