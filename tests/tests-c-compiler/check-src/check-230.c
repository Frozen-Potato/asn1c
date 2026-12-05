/*
 * XER decoding of character strings, references and tags (X.680 12.15):
 * - a reference to a code point outside the xmlcstring characters of 12.15.1
 *   (0-8, 11, 12, 14-31, D800-DFFF, FFFE, FFFF, above 10FFFF) is refused,
 *   in decimal and hexadecimal, with any number of leading zeros;
 * - references to HT, LF, CR and the other allowed code points are accepted;
 * - all 29 Table 3 tags (12.15.5) are decoded to their code point and
 *   (for the types whose encoder writes them) encoded back.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Lat.h>
#include <Utf.h>
#include <Vis.h>
#include <Ia5.h>
#include <Prn.h>
#include <Num.h>
#include <Bmp.h>
#include <Uni.h>

/* Feed xml in pieces of at most step bytes (0 = all at once). 0 if decoded. */
static int
dec(const asn_TYPE_descriptor_t *td, const char *xml, size_t step, void **out) {
	void *st = 0;
	size_t len = strlen(xml), off = 0, fed = 0;
	int rc = -1;

	for(;;) {
		asn_dec_rval_t rv;
		fed = (step && fed + step < len) ? fed + step : len;
		rv = xer_decode(0, td, &st, xml + off, fed - off);
		off += rv.consumed;
		if(rv.code == RC_WMORE && fed < len) continue;
		if(rv.code == RC_OK) rc = 0;
		break;
	}
	if(rc == 0 && out) {
		*out = st;
	} else {
		ASN_STRUCT_FREE(*td, st);
	}
	return rc;
}

/* The expected stored form of code point cp (an 8-bit or UTF-8 string
 * with the code point, or UCS-2 / UCS-4 big endian). */
static size_t
store(int wide, uint32_t cp, uint8_t *b) {
	if(wide == 2) { b[0] = cp >> 8; b[1] = cp; return 2; }
	if(wide == 4) {
		b[0] = cp >> 24; b[1] = cp >> 16; b[2] = cp >> 8; b[3] = cp;
		return 4;
	}
	if(cp < 0x80) { b[0] = cp; return 1; }
	if(wide == 1) { b[0] = cp; return 1; }	/* 8-bit: never above ff */
	if(cp < 0x800) {
		b[0] = 0xc0 | (cp >> 6); b[1] = 0x80 | (cp & 0x3f); return 2;
	}
	if(cp < 0x10000) {
		b[0] = 0xe0 | (cp >> 12); b[1] = 0x80 | ((cp >> 6) & 0x3f);
		b[2] = 0x80 | (cp & 0x3f); return 3;
	}
	b[0] = 0xf0 | (cp >> 18); b[1] = 0x80 | ((cp >> 12) & 0x3f);
	b[2] = 0x80 | ((cp >> 6) & 0x3f); b[3] = 0x80 | (cp & 0x3f);
	return 4;
}

struct fam {
	const asn_TYPE_descriptor_t *td;
	const char *tag;
	int wide;	/* 0: UTF-8, 1: ISO 2022 (one octet), 2: UCS-2, 4: UCS-4 */
};

static void
ref_refused(const struct fam *f, const char *ref) {
	char x[128];
	size_t step;
	for(step = 0; step <= 7; step++) {
		snprintf(x, sizeof(x), "<%s>a%sb</%s>", f->tag, ref, f->tag);
		if(dec(f->td, x, step, 0) == 0) {
			fprintf(stderr, "%s accepted (step %u): %s\n", f->tag,
				(unsigned)step, x);
			assert(0);
		}
	}
}

static void
ref_accepted(const struct fam *f, const char *ref, uint32_t cp) {
	char x[128];
	uint8_t want[8];
	size_t n, step;

	/* A type that cannot hold the code point refuses it: not tested here */
	for(step = 0; step <= 7; step++) {
		const OCTET_STRING_t *os;
		void *st = 0;
		uint8_t exp[24];
		size_t en = 0, cn;
		snprintf(x, sizeof(x), "<%s>a%sb</%s>", f->tag, ref, f->tag);
		if(dec(f->td, x, step, &st) != 0) {
			fprintf(stderr, "%s refused (step %u): %s\n", f->tag,
				(unsigned)step, x);
			assert(0);
		}
		os = (const OCTET_STRING_t *)st;
		n = store(f->wide, 'a', want); memcpy(exp + en, want, n); en += n;
		cn = store(f->wide, cp, want); memcpy(exp + en, want, cn); en += cn;
		n = store(f->wide, 'b', want); memcpy(exp + en, want, n); en += n;
		assert(os->size == en);
		assert(memcmp(os->buf, exp, en) == 0);
		ASN_STRUCT_FREE(*f->td, st);
	}
}

static const struct { uint32_t cp; } forbidden[] = {
	{0}, {1}, {8}, {11}, {12}, {14}, {31}, {0xD800}, {0xDBFF}, {0xDC00},
	{0xDFFF}, {0xFFFE}, {0xFFFF}, {0x110000}, {0x10FFFF + 0x1000}
};

static const struct { uint32_t cp; } allowed[] = {
	{9}, {10}, {13}, {32}, {0x7E}, {0xD7FF}, {0xE000}, {0xFFFD},
	{0x10000}, {0x10FFFF}
};

static void
check_family(const struct fam *f) {
	char ref[64];
	size_t i;

	for(i = 0; i < sizeof(forbidden) / sizeof(forbidden[0]); i++) {
		uint32_t cp = forbidden[i].cp;
		snprintf(ref, sizeof(ref), "&#%lu;", (unsigned long)cp);
		ref_refused(f, ref);
		snprintf(ref, sizeof(ref), "&#x%lx;", (unsigned long)cp);
		ref_refused(f, ref);
		snprintf(ref, sizeof(ref), "&#x%lX;", (unsigned long)cp);
		ref_refused(f, ref);
		snprintf(ref, sizeof(ref), "&#x0000000%lx;", (unsigned long)cp);
		ref_refused(f, ref);
		snprintf(ref, sizeof(ref), "&#0000000%lu;", (unsigned long)cp);
		ref_refused(f, ref);
	}
	for(i = 0; i < sizeof(allowed) / sizeof(allowed[0]); i++) {
		uint32_t cp = allowed[i].cp;
		/* An 8-bit string cannot hold more than U+00FF, and UCS-2
		 * nothing above U+FFFF: those stay refused. */
		if(f->wide == 1 && cp > 0xff) {
			snprintf(ref, sizeof(ref), "&#x%lx;", (unsigned long)cp);
			ref_refused(f, ref);
			continue;
		}
		if(f->wide == 2 && cp > 0xffff) {
			snprintf(ref, sizeof(ref), "&#x%lx;", (unsigned long)cp);
			ref_refused(f, ref);
			continue;
		}
		snprintf(ref, sizeof(ref), "&#%lu;", (unsigned long)cp);
		ref_accepted(f, ref, cp);
		snprintf(ref, sizeof(ref), "&#x%lx;", (unsigned long)cp);
		ref_accepted(f, ref, cp);
		snprintf(ref, sizeof(ref), "&#x000000%lX;", (unsigned long)cp);
		ref_accepted(f, ref, cp);
		snprintf(ref, sizeof(ref), "&#000000%lu;", (unsigned long)cp);
		ref_accepted(f, ref, cp);
	}
}

static const char *const table3[32] = {
	"nul", "soh", "stx", "etx", "eot", "enq", "ack", "bel", "bs", 0, 0,
	"vt", "ff", 0, "so", "si", "dle", "dc1", "dc2", "dc3", "dc4", "nak",
	"syn", "etb", "can", "em", "sub", "esc", "is4", "is3", "is2", "is1"
};

struct sink { char buf[1024]; size_t n; };

static int
sink_cb(const void *b, size_t n, void *key) {
	struct sink *s = (struct sink *)key;
	assert(s->n + n < sizeof(s->buf));
	memcpy(s->buf + s->n, b, n);
	s->n += n;
	s->buf[s->n] = 0;
	return 0;
}

static void
check_tags(const struct fam *f, int round_trip) {
	int c, count = 0;
	for(c = 0; c < 32; c++) {
		char x[128];
		size_t step;
		if(!table3[c]) continue;
		count++;
		for(step = 0; step <= 7; step++) {
			void *st = 0;
			const OCTET_STRING_t *os;
			uint8_t exp[24], b[8];
			size_t en = 0, n;
			snprintf(x, sizeof(x), "<%s>a<%s/>b</%s>", f->tag,
				 table3[c], f->tag);
			if(dec(f->td, x, step, &st) != 0) {
				fprintf(stderr, "%s refused (step %u): %s\n",
					f->tag, (unsigned)step, x);
				assert(0);
			}
			os = (const OCTET_STRING_t *)st;
			n = store(f->wide, 'a', b); memcpy(exp + en, b, n); en += n;
			n = store(f->wide, (uint32_t)c, b);
			memcpy(exp + en, b, n); en += n;
			n = store(f->wide, 'b', b); memcpy(exp + en, b, n); en += n;
			assert(os->size == en);
			assert(memcmp(os->buf, exp, en) == 0);
			if(round_trip && step == 0) {
				struct sink s;
				asn_enc_rval_t er;
				s.n = 0; s.buf[0] = 0;
				er = xer_encode(f->td, st, XER_F_BASIC,
						sink_cb, &s);
				assert(er.encoded >= 0);
				if(s.n && s.buf[s.n - 1] == '\n') s.buf[--s.n] = 0;
				if(strcmp(s.buf, x) != 0) {
					fprintf(stderr, "encoded %s, want %s\n",
						s.buf, x);
					assert(0);
				}
			}
			ASN_STRUCT_FREE(*f->td, st);
		}
	}
	assert(count == 29);
}

int
main(void) {
	struct fam fams[8];
	size_t i;

	fams[0].td = &asn_DEF_Lat; fams[0].tag = "Lat"; fams[0].wide = 1;
	fams[1].td = &asn_DEF_Utf; fams[1].tag = "Utf"; fams[1].wide = 0;
	fams[2].td = &asn_DEF_Vis; fams[2].tag = "Vis"; fams[2].wide = 0;
	fams[3].td = &asn_DEF_Ia5; fams[3].tag = "Ia5"; fams[3].wide = 0;
	fams[4].td = &asn_DEF_Prn; fams[4].tag = "Prn"; fams[4].wide = 0;
	fams[5].td = &asn_DEF_Num; fams[5].tag = "Num"; fams[5].wide = 0;
	fams[6].td = &asn_DEF_Bmp; fams[6].tag = "Bmp"; fams[6].wide = 2;
	fams[7].td = &asn_DEF_Uni; fams[7].tag = "Uni"; fams[7].wide = 4;

	for(i = 0; i < 8; i++) {
		check_family(&fams[i]);
		/* BMPString and UniversalString encoders do not write tags */
		check_tags(&fams[i], i < 6);
	}
	return 0;
}
