/*
 * A SEQUENCE or a SET with an extension marker pair: the root components
 * after the second marker (the trailing roots, X.680 25.1) are components of
 * the extension root. See 258-marker-pair-OK.asn1.
 *
 *  - PER and OER encode them as if they were defined immediately before the
 *    marker pair: after the other roots, before the extension addition
 *    bit-map and the additions, and their OPTIONAL and DEFAULT components
 *    take bits of the preamble of the root (X.691 19.2, 19.9 NOTE 2; X.696
 *    16.1, 16.2.3, 16.3).
 *  - BER, DER and XER encode every component of a SEQUENCE in the order of its
 *    appearance in the definition (X.690 8.9.2; X.680 25.20), so the trailing
 *    roots follow the additions. (A SET has no order: DER sorts the
 *    components by their tags, canonical XER writes the root, then the
 *    additions in definition order, X.693 9.6.)
 *  - JER is an object, its members have no order (X.697 27.3.3).
 *  - A decoder of a version of the type without the additions finds the
 *    additions of a later version before the trailing roots, at the
 *    extension insertion point (X.680 3.8.35), and skips them, in every
 *    transfer syntax.
 *
 * The expected octets are written out below, derived from the clauses above.
 * Tags are automatic (X.680 25.10): Sq2 has a [0], e [1], f [2], g [3],
 * b [4], c [5], d [6].
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <per_encoder.h>
#include <Sq1.h>
#include <Sq2.h>
#include <Sq3.h>
#include <Sq4.h>
#include <Sq5.h>
#include <Sq6.h>
#include <St1.h>
#include <St2.h>
#include <Wrap.h>
#include <Alias.h>

/* One value in every transfer syntax */
struct vec {
	const char *name;
	const uint8_t *der;
	size_t der_n;
	const uint8_t *uper;
	size_t uper_bits;
	const uint8_t *aper;
	size_t aper_bits;
	const uint8_t *oer;
	size_t oer_n;
	const char *xer;	/* canonical XER */
	const char *jer;	/* minified JER */
};

#define ARR(name, ...) static const uint8_t name[] = {__VA_ARGS__}

static void
fail(const char *what, const char *name, const char *got, const char *want) {
	fprintf(stderr, "%s: %s:\n  got  %s\n  want %s\n", name, what, got, want);
	exit(EXIT_FAILURE);
}

static void
hex(const uint8_t *b, size_t n, char *out, size_t outsz) {
	size_t i, o = 0;
	out[0] = '\0';
	for(i = 0; i < n && o + 4 < outsz; i++)
		o += (size_t)sprintf(out + o, "%02x ", b[i]);
}

static void
same_bytes(const char *what, const char *name, const uint8_t *got, size_t gn,
           const uint8_t *want, size_t wn) {
	if(gn != wn || memcmp(got, want, wn) != 0) {
		char g[1024], w[1024];
		hex(got, gn, g, sizeof(g));
		hex(want, wn, w, sizeof(w));
		fail(what, name, g, w);
	}
}

static size_t
encode(enum asn_transfer_syntax ats, const asn_TYPE_descriptor_t *td,
       const void *st, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, st, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return (size_t)er.encoded;
}

/* The value encodes as the vector says in every transfer syntax */
static void
check_encoding(const asn_TYPE_descriptor_t *td, const void *st,
               const struct vec *v) {
	uint8_t buf[512];
	size_t n;

	assert(asn_check_constraints(td, st, 0, 0) == 0);
	n = encode(ATS_DER, td, st, buf, sizeof(buf));
	same_bytes("DER", v->name, buf, n, v->der, v->der_n);
	n = (size_t)uper_encode_to_buffer(td, 0, st, buf, sizeof(buf)).encoded;
	if(n != v->uper_bits) {
		fprintf(stderr, "%s: UPER: %lu bits, want %lu\n", v->name,
		        (unsigned long)n, (unsigned long)v->uper_bits);
		exit(EXIT_FAILURE);
	}
	same_bytes("UPER", v->name, buf, (n + 7) / 8, v->uper,
	           (v->uper_bits + 7) / 8);
	n = (size_t)aper_encode_to_buffer(td, 0, st, buf, sizeof(buf)).encoded;
	if(n != v->aper_bits) {
		fprintf(stderr, "%s: APER: %lu bits, want %lu\n", v->name,
		        (unsigned long)n, (unsigned long)v->aper_bits);
		exit(EXIT_FAILURE);
	}
	same_bytes("APER", v->name, buf, (n + 7) / 8, v->aper,
	           (v->aper_bits + 7) / 8);
	n = encode(ATS_BASIC_OER, td, st, buf, sizeof(buf));
	same_bytes("OER", v->name, buf, n, v->oer, v->oer_n);
	n = encode(ATS_CANONICAL_XER, td, st, buf, sizeof(buf));
	buf[n] = '\0';
	if(strcmp((const char *)buf, v->xer))
		fail("XER", v->name, (const char *)buf, v->xer);
	n = encode(ATS_JER_MINIFIED, td, st, buf, sizeof(buf));
	buf[n] = '\0';
	if(strcmp((const char *)buf, v->jer))
		fail("JER", v->name, (const char *)buf, v->jer);
}

/* What a decoded value holds (-1: absent) */
struct want {
	asn_int_t a;
	int b;			/* BOOLEAN of the additions */
	asn_int_t c, d;		/* group of the additions */
	const char *e;
	asn_int_t f, g;
};

#define DEF_CHK(T)                                                         \
static void                                                                \
chk_##T(const void *p, const void *wp) {                                   \
	const T##_t *s = (const T##_t *)p;                                     \
	const struct want *w = (const struct want *)wp;                        \
	assert(s->a == w->a);                                                  \
	assert(s->e.size == strlen(w->e) && !memcmp(s->e.buf, w->e, s->e.size)); \
	assert(w->f < 0 ? s->f == 0 : (s->f && *s->f == w->f));                \
	assert(s->g && *s->g == w->g);                                         \
}
#define DEF_CHK_ADD(T)                                                     \
static void                                                                \
chk_##T(const void *p, const void *wp) {                                   \
	const T##_t *s = (const T##_t *)p;                                     \
	const struct want *w = (const struct want *)wp;                        \
	assert(s->a == w->a);                                                  \
	assert(s->e.size == strlen(w->e) && !memcmp(s->e.buf, w->e, s->e.size)); \
	assert(w->f < 0 ? s->f == 0 : (s->f && *s->f == w->f));                \
	assert(s->g && *s->g == w->g);                                         \
	assert(w->b < 0 ? s->b == 0 : (s->b && !*s->b == !w->b));                \
	if(w->c < 0) {                                                         \
		assert(s->ext1 == 0);                                              \
	} else {                                                               \
		assert(s->ext1 && s->ext1->c == w->c && s->ext1->d == w->d);       \
	}                                                                      \
}
DEF_CHK(Sq1)
DEF_CHK(St1)
DEF_CHK_ADD(Sq2)
DEF_CHK_ADD(St2)

typedef void (*chk_f)(const void *, const void *);

/* The octets of the vector decode into a value that is as wanted */
static void
check_decoding(const asn_TYPE_descriptor_t *td, chk_f chk, const struct vec *v,
               const void *w, const char *from, const char *to) {
	static const enum asn_transfer_syntax syn[] = {
		ATS_BER, ATS_CANONICAL_XER, ATS_UNALIGNED_BASIC_PER,
		ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER, ATS_JER_MINIFIED};
	size_t i;

	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		uint8_t buf[512];
		const uint8_t *src = 0;
		size_t n = 0;
		void *st = 0;
		asn_dec_rval_t dr;

		switch(syn[i]) {
		case ATS_BER: src = v->der; n = v->der_n; break;
		case ATS_CANONICAL_XER:
			n = strlen(v->xer);
			memcpy(buf, v->xer, n);
			if(from) {	/* <Sq2>...</Sq2> as <Sq1>...</Sq1> */
				const char *p;
				char tmp[512];
				size_t l = strlen(from);
				assert(strlen(to) == l);
				memcpy(tmp, v->xer, n);
				tmp[n] = '\0';
				for(p = tmp; (p = strstr(p, from)) != 0; p += l) {
					memcpy(buf + (p - tmp), to, l);
				}
			}
			src = buf;
			break;
		case ATS_UNALIGNED_BASIC_PER:
			src = v->uper; n = (v->uper_bits + 7) / 8; break;
		case ATS_ALIGNED_BASIC_PER:
			src = v->aper; n = (v->aper_bits + 7) / 8; break;
		case ATS_BASIC_OER: src = v->oer; n = v->oer_n; break;
		default:
			n = strlen(v->jer);
			memcpy(buf, v->jer, n);
			src = buf;
			break;
		}
		dr = asn_decode(0, syn[i], td, &st, src, n);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s: decoding with %s (transfer syntax %d): "
			        "code %d\n", v->name, td->name, (int)syn[i],
			        (int)dr.code);
			exit(EXIT_FAILURE);
		}
		chk(st, w);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

/* Sq2 and St2: the same values */
static const struct want w_min = {1, -1, -1, -1, "hi", -1, 7};
static const struct want w_all = {1, 1, 2, 3, "hi", 9, 5};

ARR(sq2_min_der, 0x30, 0x07, 0x80, 0x01, 0x01, 0x81, 0x02, 'h', 'i');
/* ext bit 0, preamble 00 (f, g absent), a 00000001, e 01 'h' 'i' (7 bits) */
ARR(sq2_min_uper, 0x00, 0x2e, 0x8d, 0x20);
ARR(sq2_min_aper, 0x00, 0x01, 0x40, 'h', 'i');
ARR(sq2_min_oer, 0x00, 0x01, 0x02, 'h', 'i');
static const struct vec sq2_min = {
	"Sq2 without additions", sq2_min_der, sizeof(sq2_min_der), sq2_min_uper,
	27, sq2_min_aper, 40, sq2_min_oer, sizeof(sq2_min_oer),
	"<Sq2><a>1</a><e>hi</e><g>7</g></Sq2>", "{\"a\":1,\"e\":\"hi\"}"};

/* a, then b, the group (c, d), then e, f, g: the order of the definition */
ARR(sq2_all_der, 0x30, 0x16, 0x80, 0x01, 0x01, 0x84, 0x01, 0xff, 0x85, 0x01,
    0x02, 0x86, 0x01, 0x03, 0x81, 0x02, 'h', 'i', 0x82, 0x01, 0x09, 0x83,
    0x01, 0x05);
/*
 * ext bit 1, preamble 11 (f, g), a 00000001, e 01 'h' 'i', f 00001001,
 * g 00000101; then the bit-map: length 0 000001 (n-1 = 1), bits 11; then b
 * as an open type, length 00000001, 10000000; the group: length 00000010,
 * c 00000010, d 00000011.
 */
ARR(sq2_all_uper, 0xe0, 0x2e, 0x8d, 0x21, 0x20, 0xa0, 0x70, 0x18, 0x00, 0x20,
    0x20, 0x30);
ARR(sq2_all_aper, 0xe0, 0x01, 0x40, 'h', 'i', 0x09, 0x05, 0x03, 0x80, 0x01,
    0x80, 0x02, 0x02, 0x03);
/* preamble 11100000: ext, f, g; a, e, f, g; bit-map 02 06 c0; b, the group */
ARR(sq2_all_oer, 0xe0, 0x01, 0x02, 'h', 'i', 0x09, 0x05, 0x02, 0x06, 0xc0,
    0x01, 0xff, 0x02, 0x02, 0x03);
static const struct vec sq2_all = {
	"Sq2 with additions", sq2_all_der, sizeof(sq2_all_der), sq2_all_uper, 92,
	sq2_all_aper, 112, sq2_all_oer, sizeof(sq2_all_oer),
	"<Sq2><a>1</a><b><true/></b><c>2</c><d>3</d><e>hi</e><f>9</f><g>5</g>"
	"</Sq2>",
	"{\"a\":1,\"e\":\"hi\",\"f\":9,\"g\":5,\"b\":true,\"c\":2,\"d\":3}"};

/* Sq1 with f and g: what Sq2 encodes without the additions (but ext bit 0) */
ARR(sq1_all_der, 0x30, 0x0d, 0x80, 0x01, 0x01, 0x81, 0x02, 'h', 'i', 0x82,
    0x01, 0x09, 0x83, 0x01, 0x05);
/* ext bit 0, preamble 11, a, e, f, g */
ARR(sq1_all_uper, 0x60, 0x2e, 0x8d, 0x21, 0x20, 0xa0);
ARR(sq1_all_aper, 0x60, 0x01, 0x40, 'h', 'i', 0x09, 0x05);
ARR(sq1_all_oer, 0x60, 0x01, 0x02, 'h', 'i', 0x09, 0x05);
static const struct vec sq1_all = {
	"Sq1 with f and g", sq1_all_der, sizeof(sq1_all_der), sq1_all_uper, 43,
	sq1_all_aper, 56, sq1_all_oer, sizeof(sq1_all_oer),
	"<Sq1><a>1</a><e>hi</e><f>9</f><g>5</g></Sq1>",
	"{\"a\":1,\"e\":\"hi\",\"f\":9,\"g\":5}"};

/* A SET: DER sorts the components by tag, canonical XER writes the roots,
 * then the additions */
ARR(st2_all_der, 0x31, 0x16, 0x80, 0x01, 0x01, 0x81, 0x02, 'h', 'i', 0x82,
    0x01, 0x09, 0x83, 0x01, 0x05, 0x84, 0x01, 0xff, 0x85, 0x01, 0x02, 0x86,
    0x01, 0x03);
static const struct vec st2_all = {
	"St2 with additions", st2_all_der, sizeof(st2_all_der), sq2_all_uper, 92,
	sq2_all_aper, 112, sq2_all_oer, sizeof(sq2_all_oer),
	"<St2><a>1</a><e>hi</e><f>9</f><g>5</g><b><true/></b><c>2</c><d>3</d>"
	"</St2>",
	"{\"a\":1,\"e\":\"hi\",\"f\":9,\"g\":5,\"b\":true,\"c\":2,\"d\":3}"};
ARR(st2_min_der, 0x31, 0x07, 0x80, 0x01, 0x01, 0x81, 0x02, 'h', 'i');
static const struct vec st2_min = {
	"St2 without additions", st2_min_der, sizeof(st2_min_der), sq2_min_uper,
	27, sq2_min_aper, 40, sq2_min_oer, sizeof(sq2_min_oer),
	"<St2><a>1</a><e>hi</e><g>7</g></St2>", "{\"a\":1,\"e\":\"hi\"}"};
ARR(st1_all_der, 0x31, 0x0d, 0x80, 0x01, 0x01, 0x81, 0x02, 'h', 'i', 0x82,
    0x01, 0x09, 0x83, 0x01, 0x05);
static const struct vec st1_all = {
	"St1 with f and g", st1_all_der, sizeof(st1_all_der), sq1_all_uper, 43,
	sq1_all_aper, 56, sq1_all_oer, sizeof(sq1_all_oer),
	"<St1><a>1</a><e>hi</e><f>9</f><g>5</g></St1>",
	"{\"a\":1,\"e\":\"hi\",\"f\":9,\"g\":5}"};

static void
set_e(IA5String_t *e) {
	assert(OCTET_STRING_fromBuf(e, "hi", 2) == 0);
}

static void
check_sq2(void) {
	Sq2_t s;
	Sq1_t s1;
	asn_int_t f = 9, g = 5;
	BOOLEAN_t b = 1;
	struct Sq2__ext1 x;

	memset(&s, 0, sizeof(s));
	s.a = 1;
	set_e(&s.e);
	check_encoding(&asn_DEF_Sq2, &s, &sq2_min);
	check_decoding(&asn_DEF_Sq2, chk_Sq2, &sq2_min, &w_min, 0, 0);
	/* a version without the additions: the same octets */
	check_decoding(&asn_DEF_Sq1, chk_Sq1, &sq2_min, &w_min, "Sq2", "Sq1");

	memset(&x, 0, sizeof(x));
	x.c = 2;
	x.d = 3;
	s.f = &f;
	s.g = &g;
	s.b = &b;
	s.ext1 = &x;
	check_encoding(&asn_DEF_Sq2, &s, &sq2_all);
	check_decoding(&asn_DEF_Sq2, chk_Sq2, &sq2_all, &w_all, 0, 0);
	/* the additions come before e: the older version skips them */
	check_decoding(&asn_DEF_Sq1, chk_Sq1, &sq2_all, &w_all, "Sq2", "Sq1");

	memset(&s1, 0, sizeof(s1));
	s1.a = 1;
	set_e(&s1.e);
	s1.f = &f;
	s1.g = &g;
	check_encoding(&asn_DEF_Sq1, &s1, &sq1_all);
	check_decoding(&asn_DEF_Sq1, chk_Sq1, &sq1_all, &w_all, 0, 0);
	{
		/* the newer version reads what the older writes */
		static const struct want w = {1, -1, -1, -1, "hi", 9, 5};
		check_decoding(&asn_DEF_Sq2, chk_Sq2, &sq1_all, &w, "Sq1", "Sq2");
	}
	free(s.e.buf);
	free(s1.e.buf);
}

static void
check_st2(void) {
	St2_t s;
	St1_t s1;
	asn_int_t f = 9, g = 5;
	BOOLEAN_t b = 1;
	struct St2__ext1 x;

	memset(&s, 0, sizeof(s));
	s.a = 1;
	set_e(&s.e);
	check_encoding(&asn_DEF_St2, &s, &st2_min);
	check_decoding(&asn_DEF_St2, chk_St2, &st2_min, &w_min, 0, 0);
	check_decoding(&asn_DEF_St1, chk_St1, &st2_min, &w_min, "St2", "St1");

	memset(&x, 0, sizeof(x));
	x.c = 2;
	x.d = 3;
	s.f = &f;
	s.g = &g;
	s.b = &b;
	s.ext1 = &x;
	check_encoding(&asn_DEF_St2, &s, &st2_all);
	check_decoding(&asn_DEF_St2, chk_St2, &st2_all, &w_all, 0, 0);
	check_decoding(&asn_DEF_St1, chk_St1, &st2_all, &w_all, "St2", "St1");

	memset(&s1, 0, sizeof(s1));
	s1.a = 1;
	set_e(&s1.e);
	s1.f = &f;
	s1.g = &g;
	check_encoding(&asn_DEF_St1, &s1, &st1_all);
	check_decoding(&asn_DEF_St1, chk_St1, &st1_all, &w_all, 0, 0);
	free(s.e.buf);
	free(s1.e.buf);
}

/* A mandatory trailing root alone (Sq4, Sq3), an OPTIONAL one (Sq6, Sq5) */
ARR(sq3_der, 0x30, 0x06, 0x80, 0x01, 0xff, 0x81, 0x01, 0xff);
ARR(sq3_uper, 0x60);	/* ext bit 0, a 1, e 1 */
ARR(sq3_oer, 0x00, 0xff, 0xff);
static const struct vec sq3 = {
	"Sq3", sq3_der, sizeof(sq3_der), sq3_uper, 3, sq3_uper, 3, sq3_oer,
	sizeof(sq3_oer), "<Sq3><a><true/></a><e><true/></e></Sq3>",
	"{\"a\":true,\"e\":true}"};
ARR(sq4_der, 0x30, 0x06, 0x80, 0x01, 0xff, 0x81, 0x01, 0xff);
static const struct vec sq4_none = {
	"Sq4 without b", sq4_der, sizeof(sq4_der), sq3_uper, 3, sq3_uper, 3,
	sq3_oer, sizeof(sq3_oer), "<Sq4><a><true/></a><e><true/></e></Sq4>",
	"{\"a\":true,\"e\":true}"};
/* a, b (FALSE, [2]), e [1] */
ARR(sq4b_der, 0x30, 0x09, 0x80, 0x01, 0xff, 0x82, 0x01, 0x00, 0x81, 0x01,
    0xff);
/* ext 1, a 1, e 1; bit-map length 0 000000, bit 1; open type 00000001, 0 */
ARR(sq4b_uper, 0xe0, 0x20, 0x20, 0x00);
/* the bit-map, then the open type, are octet-aligned */
ARR(sq4b_aper, 0xe0, 0x20, 0x01, 0x00);
ARR(sq4b_oer, 0x80, 0xff, 0xff, 0x02, 0x07, 0x80, 0x01, 0x00);
static const struct vec sq4_b = {
	"Sq4 with b", sq4b_der, sizeof(sq4b_der), sq4b_uper, 27, sq4b_aper, 32,
	sq4b_oer, sizeof(sq4b_oer),
	"<Sq4><a><true/></a><b><false/></b><e><true/></e></Sq4>",
	"{\"a\":true,\"e\":true,\"b\":false}"};

ARR(sq5_none_der, 0x30, 0x03, 0x80, 0x01, 0xff);
ARR(sq5_none_uper, 0x20);	/* ext 0, e absent 0, a 1 */
ARR(sq5_none_oer, 0x00, 0xff);
static const struct vec sq5_none = {
	"Sq5 without e", sq5_none_der, sizeof(sq5_none_der), sq5_none_uper, 3,
	sq5_none_uper, 3, sq5_none_oer, sizeof(sq5_none_oer),
	"<Sq5><a><true/></a></Sq5>", "{\"a\":true}"};
ARR(sq5_e_der, 0x30, 0x06, 0x80, 0x01, 0xff, 0x81, 0x01, 0x04);
ARR(sq5_e_uper, 0x60, 0x80);	/* ext 0, e present 1, a 1, e 00000100 */
ARR(sq5_e_aper, 0x60, 0x04);
ARR(sq5_e_oer, 0x40, 0xff, 0x04);
static const struct vec sq5_e = {
	"Sq5 with e", sq5_e_der, sizeof(sq5_e_der), sq5_e_uper, 11, sq5_e_aper,
	16, sq5_e_oer, sizeof(sq5_e_oer),
	"<Sq5><a><true/></a><e>4</e></Sq5>", "{\"a\":true,\"e\":4}"};
/* a, b ([2], TRUE), e [1] */
ARR(sq6_be_der, 0x30, 0x09, 0x80, 0x01, 0xff, 0x82, 0x01, 0xff, 0x81, 0x01,
    0x04);
/*
 * ext 1, e present 1, a 1, e 00000100; bit-map length 0 000000, bit 1;
 * b: length 00000001, 10000000
 */
ARR(sq6_be_uper, 0xe0, 0x80, 0x20, 0x30, 0x00);
ARR(sq6_be_aper, 0xe0, 0x04, 0x01, 0x01, 0x80);
ARR(sq6_be_oer, 0xc0, 0xff, 0x04, 0x02, 0x07, 0x80, 0x01, 0xff);
static const struct vec sq6_be = {
	"Sq6 with b and e", sq6_be_der, sizeof(sq6_be_der), sq6_be_uper, 35,
	sq6_be_aper, 40, sq6_be_oer, sizeof(sq6_be_oer),
	"<Sq6><a><true/></a><b><true/></b><e>4</e></Sq6>",
	"{\"a\":true,\"e\":4,\"b\":true}"};

struct want2 {
	int a;
	int b;		/* -1 absent */
	int e;		/* -1 absent */
};

static void
chk2_rest_Sq3(const Sq3_t *s, const struct want2 *w) {
	assert(!s->e == !w->e);
}
static void
chk2_rest_Sq4(const Sq4_t *s, const struct want2 *w) {
	assert(!s->e == !w->e);
	assert(w->b < 0 ? s->b == 0 : (s->b && !*s->b == !w->b));
}
static void
chk2_rest_Sq5(const Sq5_t *s, const struct want2 *w) {
	assert(w->e < 0 ? s->e == 0 : (s->e && *s->e == w->e));
}
static void
chk2_rest_Sq6(const Sq6_t *s, const struct want2 *w) {
	assert(w->e < 0 ? s->e == 0 : (s->e && *s->e == w->e));
	assert(w->b < 0 ? s->b == 0 : (s->b && !*s->b == !w->b));
}
#define DEF_CHK2(T)                                                        \
static void                                                                \
chk2_##T(const void *p, const void *wp) {                                  \
	const T##_t *s = (const T##_t *)p;                                     \
	const struct want2 *w = (const struct want2 *)wp;                      \
	assert(!s->a == !w->a);                                                \
	chk2_rest_##T(s, w);                                                   \
}
DEF_CHK2(Sq3)
DEF_CHK2(Sq4)
DEF_CHK2(Sq5)
DEF_CHK2(Sq6)

static void
check_booleans(void) {
	static const struct want2 w_none = {1, -1, 1};
	static const struct want2 w_b = {1, 0, 1};
	static const struct want2 w5_none = {1, -1, -1};
	static const struct want2 w5_e = {1, -1, 4};
	static const struct want2 w6_be = {1, 1, 4};
	BOOLEAN_t b;
	asn_int_t e = 4;

	{
		Sq3_t s;
		memset(&s, 0, sizeof(s));
		s.a = 1;
		s.e = 1;
		check_encoding(&asn_DEF_Sq3, &s, &sq3);
		check_decoding(&asn_DEF_Sq3, chk2_Sq3, &sq3, &w_none, 0, 0);
		/* Sq4 without b is what Sq3 is */
		check_decoding(&asn_DEF_Sq4, chk2_Sq4, &sq3, &w_none, "Sq3", "Sq4");
		/* Sq4 with b: Sq3 skips it, which is before e */
		check_decoding(&asn_DEF_Sq3, chk2_Sq3, &sq4_b, &w_none, "Sq4", "Sq3");
	}
	{
		Sq4_t s;
		memset(&s, 0, sizeof(s));
		s.a = 1;
		s.e = 1;
		check_encoding(&asn_DEF_Sq4, &s, &sq4_none);
		check_decoding(&asn_DEF_Sq4, chk2_Sq4, &sq4_none, &w_none, 0, 0);
		b = 0;
		s.b = &b;
		check_encoding(&asn_DEF_Sq4, &s, &sq4_b);
		check_decoding(&asn_DEF_Sq4, chk2_Sq4, &sq4_b, &w_b, 0, 0);
	}
	{
		Sq5_t s;
		memset(&s, 0, sizeof(s));
		s.a = 1;
		check_encoding(&asn_DEF_Sq5, &s, &sq5_none);
		check_decoding(&asn_DEF_Sq5, chk2_Sq5, &sq5_none, &w5_none, 0, 0);
		s.e = &e;
		check_encoding(&asn_DEF_Sq5, &s, &sq5_e);
		check_decoding(&asn_DEF_Sq5, chk2_Sq5, &sq5_e, &w5_e, 0, 0);
		/* Sq6 reads what Sq5 writes, Sq5 skips the b of Sq6 */
		check_decoding(&asn_DEF_Sq6, chk2_Sq6, &sq5_e, &w5_e, "Sq5", "Sq6");
		check_decoding(&asn_DEF_Sq5, chk2_Sq5, &sq6_be, &w5_e, "Sq6", "Sq5");
	}
	{
		Sq6_t s;
		memset(&s, 0, sizeof(s));
		s.a = 1;
		b = 1;
		s.b = &b;
		s.e = &e;
		check_encoding(&asn_DEF_Sq6, &s, &sq6_be);
		check_decoding(&asn_DEF_Sq6, chk2_Sq6, &sq6_be, &w6_be, 0, 0);
	}
}

/* Octets written by hand, as another encoder may write them */
static void
decode_hand(const asn_TYPE_descriptor_t *td, chk_f chk, const uint8_t *b,
            size_t n, const struct want *w) {
	void *st = 0;
	asn_dec_rval_t dr = asn_decode(0, ATS_BER, td, &st, b, n);
	assert(dr.code == RC_OK);
	assert(dr.consumed == n);
	chk(st, w);
	ASN_STRUCT_FREE(*td, st);
}

static int
decodes(const asn_TYPE_descriptor_t *td, const uint8_t *b, size_t n) {
	void *st = 0;
	asn_dec_rval_t dr = asn_decode(0, ATS_BER, td, &st, b, n);
	ASN_STRUCT_FREE(*td, st);
	return dr.code == RC_OK;
}

static void
check_hand(void) {
	/* Sq2, indefinite length: a, b, the group, e, f, g */
	ARR(indef, 0x30, 0x80, 0x80, 0x01, 0x01, 0x84, 0x01, 0xff, 0x85, 0x01,
	    0x02, 0x86, 0x01, 0x03, 0x81, 0x02, 'h', 'i', 0x82, 0x01, 0x09,
	    0x83, 0x01, 0x05, 0x00, 0x00);
	/* Sq2 with b only: f, g and the group absent */
	ARR(noopt, 0x30, 0x0a, 0x80, 0x01, 0x01, 0x84, 0x01, 0xff, 0x81, 0x02,
	    'h', 'i');
	/* Sq1: an addition of a later version, [9] BOOLEAN, before e */
	ARR(unknown_before, 0x30, 0x0a, 0x80, 0x01, 0x01, 0x89, 0x01, 0x00,
	    0x81, 0x02, 'h', 'i');
	/* ... and after e, where no addition may be inserted */
	ARR(unknown_after, 0x30, 0x0a, 0x80, 0x01, 0x01, 0x81, 0x02, 'h', 'i',
	    0x89, 0x01, 0x00);
	/* ... and several, one of them constructed, before e and f */
	ARR(unknown_several, 0x30, 0x12, 0x80, 0x01, 0x01, 0x89, 0x01, 0x00,
	    0xaa, 0x03, 0x02, 0x01, 0x05, 0x81, 0x02, 'h', 'i', 0x82, 0x01,
	    0x09);
	/* the mandatory e missing */
	ARR(no_e, 0x30, 0x03, 0x80, 0x01, 0x01);
	/* the SET: in the order of the definition, not by the tags */
	ARR(set_text, 0x31, 0x16, 0x80, 0x01, 0x01, 0x84, 0x01, 0xff, 0x85,
	    0x01, 0x02, 0x86, 0x01, 0x03, 0x81, 0x02, 'h', 'i', 0x82, 0x01,
	    0x09, 0x83, 0x01, 0x05);
	static const struct want w_noopt = {1, 1, -1, -1, "hi", -1, 7};
	static const struct want w_hi = {1, -1, -1, -1, "hi", -1, 7};
	static const struct want w_hi9 = {1, -1, -1, -1, "hi", 9, 7};

	decode_hand(&asn_DEF_Sq2, chk_Sq2, indef, sizeof(indef), &w_all);
	decode_hand(&asn_DEF_Sq1, chk_Sq1, indef, sizeof(indef), &w_all);
	decode_hand(&asn_DEF_Sq2, chk_Sq2, noopt, sizeof(noopt), &w_noopt);
	decode_hand(&asn_DEF_Sq1, chk_Sq1, noopt, sizeof(noopt), &w_hi);
	decode_hand(&asn_DEF_Sq1, chk_Sq1, unknown_before, sizeof(unknown_before),
	            &w_hi);
	assert(!decodes(&asn_DEF_Sq1, unknown_after, sizeof(unknown_after)));
	decode_hand(&asn_DEF_Sq1, chk_Sq1, unknown_several,
	            sizeof(unknown_several), &w_hi9);
	assert(!decodes(&asn_DEF_Sq1, no_e, sizeof(no_e)));
	assert(!decodes(&asn_DEF_Sq2, no_e, sizeof(no_e)));
	decode_hand(&asn_DEF_St2, chk_St2, set_text, sizeof(set_text), &w_all);
}

/* Types with trailing roots as components of another type */
static void
check_wrap(void) {
	/* x [0] Sq2 (24 octets), y [1] Sq1 (15 octets) */
	ARR(der, 0x30, 0x27, 0xa0, 0x16, 0x80, 0x01, 0x01, 0x84, 0x01, 0xff,
	    0x85, 0x01, 0x02, 0x86, 0x01, 0x03, 0x81, 0x02, 'h', 'i', 0x82,
	    0x01, 0x09, 0x83, 0x01, 0x05, 0xa1, 0x0d, 0x80, 0x01, 0x01, 0x81,
	    0x02, 'h', 'i', 0x82, 0x01, 0x09, 0x83, 0x01, 0x05);
	static const char xer[] =
	    "<Wrap><x><a>1</a><b><true/></b><c>2</c><d>3</d><e>hi</e><f>9</f>"
	    "<g>5</g></x><y><a>1</a><e>hi</e><f>9</f><g>5</g></y></Wrap>";
	static const enum asn_transfer_syntax syn[] = {
		ATS_BER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
		ATS_BASIC_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED};
	Wrap_t w;
	asn_int_t f = 9, g = 5;
	BOOLEAN_t b = 1;
	struct Sq2__ext1 x;
	uint8_t buf[512];
	size_t i, n;

	memset(&w, 0, sizeof(w));
	w.x.a = 1;
	set_e(&w.x.e);
	w.x.f = &f;
	w.x.g = &g;
	w.x.b = &b;
	memset(&x, 0, sizeof(x));
	x.c = 2;
	x.d = 3;
	w.x.ext1 = &x;
	w.y.a = 1;
	set_e(&w.y.e);
	w.y.f = &f;
	w.y.g = &g;

	n = encode(ATS_DER, &asn_DEF_Wrap, &w, buf, sizeof(buf));
	same_bytes("DER", "Wrap", buf, n, der, sizeof(der));
	n = encode(ATS_CANONICAL_XER, &asn_DEF_Wrap, &w, buf, sizeof(buf));
	buf[n] = '\0';
	if(strcmp((const char *)buf, xer)) fail("XER", "Wrap", (const char *)buf, xer);

	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		Wrap_t *d = 0;
		asn_dec_rval_t dr;
		n = encode(syn[i], &asn_DEF_Wrap, &w, buf, sizeof(buf));
		dr = asn_decode(0, syn[i], &asn_DEF_Wrap, (void **)&d, buf, n);
		assert(dr.code == RC_OK);
		chk_Sq2(&d->x, &w_all);
		chk_Sq1(&d->y, &w_all);
		assert(d->z == 0);
		assert(asn_check_constraints(&asn_DEF_Wrap, d, 0, 0) == 0);
		ASN_STRUCT_FREE(asn_DEF_Wrap, d);
	}
	free(w.x.e.buf);
	free(w.y.e.buf);
}

/* A type defined as a type with trailing roots is encoded in the same order */
static void
check_alias(void) {
	Alias_t a;
	Alias_t *d = 0;
	asn_int_t f = 9, g = 5;
	BOOLEAN_t b = 1;
	struct Sq2__ext1 x;
	uint8_t buf[512];
	size_t n;
	asn_dec_rval_t dr;

	memset(&a, 0, sizeof(a));
	a.a = 1;
	set_e(&a.e);
	a.f = &f;
	a.g = &g;
	a.b = &b;
	memset(&x, 0, sizeof(x));
	x.c = 2;
	x.d = 3;
	a.ext1 = &x;
	n = encode(ATS_DER, &asn_DEF_Alias, &a, buf, sizeof(buf));
	same_bytes("DER", "Alias", buf, n, sq2_all_der, sizeof(sq2_all_der));
	dr = asn_decode(0, ATS_BER, &asn_DEF_Alias, (void **)&d, sq2_all_der,
	                sizeof(sq2_all_der));
	assert(dr.code == RC_OK);
	chk_Sq2(d, &w_all);
	ASN_STRUCT_FREE(asn_DEF_Alias, d);
	free(a.e.buf);
}

int
main(void) {
	check_sq2();
	check_st2();
	check_booleans();
	check_hand();
	check_wrap();
	check_alias();
	return 0;
}
