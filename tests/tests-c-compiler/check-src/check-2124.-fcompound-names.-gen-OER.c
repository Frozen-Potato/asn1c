/*
 * OER: nothing may be left in an open type after the contained value (X.696
 * 30; KNOWN-ISSUES row 736), and every message of a later version of an
 * extensible type is still read by the earlier one, and the reverse.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <H1.h>
#include <H2.h>
#include <K1.h>
#include <K2.h>
#include <P1.h>
#include <P2.h>

#define	NB	4096

/* Decode: whole, every truncation, and one octet more at a time */
static void
reads(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t len) {
	void *p = 0;
	asn_dec_rval_t rv;
	size_t k, have, off;

	rv = oer_decode(0, td, &p, buf, len);
	if(rv.code != RC_OK || rv.consumed != len) {
		fprintf(stderr, "%s: code %d, %zu of %zu:", td->name, rv.code,
			rv.consumed, len);
		for(k = 0; k < len; k++) fprintf(stderr, " %02x", buf[k]);
		fprintf(stderr, "\n");
		assert(!"not read");
	}
	ASN_STRUCT_FREE(*td, p);

	for(k = 0; k < len; k++) {
		uint8_t *cut = malloc(k ? k : 1);
		memcpy(cut, buf, k);
		p = 0;
		rv = oer_decode(0, td, &p, cut, k);
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(*td, p);
		free(cut);
	}

	p = 0;
	off = 0;
	for(have = 1; have <= len; have++) {
		rv = oer_decode(0, td, &p, buf + off, have - off);
		off += rv.consumed;
		if(rv.code != (have == len ? RC_OK : RC_WMORE)) {
			fprintf(stderr, "%s: code %d at %zu of %zu\n", td->name,
				rv.code, have, len);
			assert(!"in pieces");
		}
	}
	assert(off == len);
	ASN_STRUCT_FREE(*td, p);
}

static size_t
encode(const asn_TYPE_descriptor_t *td, const char *xer, uint8_t *out) {
	void *p = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	rv = asn_decode(0, ATS_BASIC_XER, td, &p, xer, strlen(xer));
	if(rv.code != RC_OK) {
		fprintf(stderr, "XER %s: %s\n", td->name, xer);
		assert(!"XER");
	}
	er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, td, p, out, NB);
	if(er.encoded <= 0 || er.encoded > NB) {
		fprintf(stderr, "OER %s: %s\n", td->name, xer);
		assert(!"OER");
	}
	ASN_STRUCT_FREE(*td, p);
	return er.encoded;
}

/* A value of one version is read by both */
static void
both(const asn_TYPE_descriptor_t *enc, const asn_TYPE_descriptor_t *other,
     const char *xer) {
	uint8_t buf[NB];
	size_t len = encode(enc, xer, buf);
	reads(enc, buf, len);
	reads(other, buf, len);
}

static void
refused(const asn_TYPE_descriptor_t *td, const void *buf, size_t len) {
	void *p = 0;
	asn_dec_rval_t rv = oer_decode(0, td, &p, buf, len);
	if(rv.code != RC_FAIL) {
		fprintf(stderr, "%s: code %d, not refused\n", td->name, rv.code);
		assert(!"accepted");
	}
	ASN_STRUCT_FREE(*td, p);
}

#define	OK(T, lit)	reads(&asn_DEF_##T, (const uint8_t *)lit, sizeof(lit) - 1)
#define	BAD(T, lit)	refused(&asn_DEF_##T, lit, sizeof(lit) - 1)

#define	T	"<true/>"
#define	S2V	"<a>" T "</a><b>300</b><c>" T "</c><d>ABCD</d>" \
	"<e><a>" T "</a><b>1</b></e><f/><g>" T "</g><h>" T "</h>" \
	"<i>" T "</i><j>" T "</j><k>" T "</k><l>100000</l>"

int
main(void) {
	static const char *s2[] = {
		"<a>" T "</a>", "<a>" T "</a><b>5</b>", S2V,
		"<a>" T "</a><l>-1</l>", "<a>" T "</a><c><false/></c>"};
	static const char *e2[] = {"<a/>", "<b/>", "<c/>", "<d/>"};
	static const char *c2[] = {"<x>" T "</x>", "<y>100000</y>",
		"<z>" S2V "</z>"};
	static const char *i2[] = {
		"<a>7</a><s>AB</s>", "<a>100000</a><s>AB</s>",
		"<a>-70000</a><s>ABCDEF</s>"};
	static const char *t2[] = {"<a>" T "</a>",
		"<a>" T "</a><b>70000</b><c>" S2V "</c>"};
	static const struct { const char **v; size_t n; const char *tag; }
		alt[] = {{s2, 5, "s"}, {e2, 4, "e"}, {c2, 3, "c"},
			 {i2, 3, "i"}, {t2, 2, "t"}};
	char x[2048];
	size_t a, i;

	for(a = 0; a < sizeof(alt) / sizeof(alt[0]); a++) {
		for(i = 0; i < alt[a].n; i++) {
			const char *g = alt[a].tag, *v = alt[a].v[i];
			/* a CHOICE alternative: an open type (X.696 20.2) */
			snprintf(x, sizeof(x), "<K2><%s>%s</%s></K2>", g, v, g);
			both(&asn_DEF_K2, &asn_DEF_K1, x);
			/* an extension addition (16.5.1) */
			snprintf(x, sizeof(x), "<H2><h>" T "</h><%s>%s</%s></H2>",
				g, v, g);
			both(&asn_DEF_H2, &asn_DEF_H1, x);
		}
	}
	/* a list, groups (16.5.2), additions the earlier version lacks */
	both(&asn_DEF_K2, &asn_DEF_K1,
		"<K2><l><S2>" S2V "</S2><S2><a>" T "</a></S2></l></K2>");
	both(&asn_DEF_H2, &asn_DEF_H1,
		"<H2><h>" T "</h><s>" S2V "</s><e><d/></e><c><y>9</y></c>"
		"<i><a>9</a><s>ABCD</s></i><t><a>" T "</a><b>1</b></t>"
		"<g>" S2V "</g><l><y>1</y><x>" T "</x>"
		"<z>" S2V "</z></l><m>" T "</m><z>" S2V "</z></H2>");
	both(&asn_DEF_H2, &asn_DEF_H1, "<H2><h>" T "</h></H2>");
	/* an object set's open type, with S and with C inside */
	both(&asn_DEF_P2, &asn_DEF_P1,
		"<P2><id>1</id><v><S2>" S2V "</S2></v><w>" T "</w></P2>");
	both(&asn_DEF_P2, &asn_DEF_P1,
		"<P2><id>2</id><v><C2><y>77</y></C2></v><w>" T "</w></P2>");

	/* the earlier version is read by the later one */
	both(&asn_DEF_K1, &asn_DEF_K2, "<K1><s><a>" T "</a></s></K1>");
	both(&asn_DEF_K1, &asn_DEF_K2, "<K1><t><a>" T "</a></t></K1>");
	both(&asn_DEF_H1, &asn_DEF_H2,
		"<H1><h>" T "</h><s><a>" T "</a></s><e><a/></e>"
		"<c><x>" T "</x></c><i><a>1</a><s>AB</s></i>"
		"<t><a>" T "</a></t><g><a>" T "</a></g><l/></H1>");
	both(&asn_DEF_P1, &asn_DEF_P2,
		"<P1><id>1</id><v><S1><a>" T "</a></S1></v></P1>");

	/*
	 * By hand. K1 alternative s: tag 81, open type of S1 { a TRUE }:
	 * the preamble 00 and ff. One more octet in the open type is refused.
	 */
	OK(K1, "\x81\x02\x00\xff");
	BAD(K1, "\x81\x03\x00\xff\x00");
	BAD(K2, "\x81\x03\x00\xff\x00");
	/* e: the ENUMERATED a; i: a = 7 then s of one octet, inside root */
	OK(K1, "\x82\x01\x00");
	BAD(K1, "\x82\x02\x00\x00");
	/* H1 { h TRUE, s { a TRUE } }: the first extension addition */
	OK(H1, "\x80\xff\x02\x02\x80\x02\x00\xff");
	BAD(H1, "\x80\xff\x02\x02\x80\x03\x00\xff\x00");
	/* the group g { g S1, l } : the sixth addition */
	OK(H1, "\x80\xff\x02\x02\x04\x04\x00\xff\x01\x00");
	BAD(H1, "\x80\xff\x02\x02\x04\x05\x00\xff\x01\x00\x00");
	/* an object set's open type: id 1, S1 { a TRUE } */
	OK(P1, "\x00\x01\x01\x02\x00\xff");
	BAD(P1, "\x00\x01\x01\x03\x00\xff\x00");
	/* inside the contained value: an open type of an open type */
	BAD(K1, "\x86\x07\x01\x01\x03\x00\xff\x00\x00");

	return 0;
}
