/*
 * XER decoding of character strings and references (X.680 12.15):
 * - &quot; and &apos; are accepted (GeneralString and UTF8String paths);
 * - character references accept any number of leading zeros, also when
 *   the reference is split between chunks of input;
 * - an unknown entity reference or a malformed character reference is refused;
 * - for the ISO 2022 types a character above U+00FF stays refused.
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

/*
 * Decode xml feeding it in pieces of at most step bytes (0 = all at once).
 * Returns 0 and compares the value, or -1 if refused.
 */
static int
dec(const asn_TYPE_descriptor_t *td, const char *xml, size_t step,
    const char *want, size_t want_n) {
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
	if(rc == 0) {
		const OCTET_STRING_t *os = (const OCTET_STRING_t *)st;
		assert(os && os->size == want_n);
		assert(want_n == 0 || memcmp(os->buf, want, want_n) == 0);
	}
	ASN_STRUCT_FREE(*td, st);
	return rc;
}

static void
ok(const asn_TYPE_descriptor_t *td, const char *xml, const char *want,
   size_t want_n) {
	size_t step;
	for(step = 0; step <= 9; step++) {
		if(dec(td, xml, step, want, want_n) != 0) {
			fprintf(stderr, "refused (step %u): %s\n",
				(unsigned)step, xml);
			assert(0);
		}
	}
}

static void
bad(const asn_TYPE_descriptor_t *td, const char *xml) {
	size_t step;
	for(step = 0; step <= 9; step++) {
		if(dec(td, xml, step, "", 0) == 0) {
			fprintf(stderr, "accepted (step %u): %s\n",
				(unsigned)step, xml);
			assert(0);
		}
	}
}

#define	W(s)	s, sizeof(s) - 1

static void
check_type(const asn_TYPE_descriptor_t *td, const char *tag, int latin1) {
	char x[256];
#define	X(body)	(snprintf(x, sizeof(x), "<%s>%s</%s>", tag, body, tag), x)

	/* 1: the five predefined entities, including quot and apos */
	ok(td, X("a&quot;b&apos;c&amp;d&lt;e&gt;f"), W("a\"b'c&d<e>f"));
	ok(td, X("&quot;"), W("\""));
	ok(td, X("&apos;&apos;"), W("''"));
	/* The same as character references */
	ok(td, X("&#34;&#x27;"), W("\"'"));

	/* 2: leading zeros, any number, also split between chunks */
	ok(td, X("&#x0000000000041;"), W("A"));
	ok(td, X("&#0000000000000000000000065;"), W("A"));
	ok(td, X("x&#x00000000000000000000000000000041;y"), W("xAy"));
	ok(td, X("&#x0041;&#x41;&#065;&#65;"), W("AAAA"));
	ok(td, X("&#x0000000000026;&#x000000000003c;"), W("&<"));

	/* 3: unknown or malformed references are refused */
	bad(td, X("&foo;"));
	bad(td, X("a&foo;b"));
	bad(td, X("&Amp;"));
	bad(td, X("&ampx;"));
	bad(td, X("&am;"));
	bad(td, X("&quote;"));
	bad(td, X("&;"));
	bad(td, X("&#;"));
	bad(td, X("&#x;"));
	bad(td, X("&#xZ;"));
	bad(td, X("&#12a;"));
	bad(td, X("&#0;"));
	bad(td, X("&#x0000000000000;"));
	bad(td, X("&#x110000;"));
	bad(td, X("&#x00000000000000000000110000;"));
	bad(td, X("&#99999999999999999999999999;"));
	bad(td, X("&amp"));		/* Unterminated */
	bad(td, X("a & b"));
	bad(td, X("&#x41"));

	if(latin1) {
		/* U+0000..U+00FF only (user decision: ISO 2022 types) */
		ok(td, X("&#xe9;&#x000000000000ff;"), W("\xe9\xff"));
		ok(td, X("\xc3\xa9"), W("\xe9"));
		bad(td, X("&#x100;"));
		bad(td, X("&#x0000000000000100;"));
		bad(td, X("\xc4\x80"));
	} else {
		ok(td, X("&#xe9;"), W("\xc3\xa9"));
		ok(td, X("&#x0000000000100;"), W("\xc4\x80"));
		ok(td, X("&#x20ac;"), W("\xe2\x82\xac"));
		ok(td, X("&#x0001F600;"), W("\xf0\x9f\x98\x80"));
		ok(td, X("&#x10FFFF;"), W("\xf4\x8f\xbf\xbf"));
	}
}

int
main(void) {
	check_type(&asn_DEF_Lat, "Lat", 1);
	check_type(&asn_DEF_Utf, "Utf", 0);
	check_type(&asn_DEF_Vis, "Vis", 0);
	check_type(&asn_DEF_Ia5, "Ia5", 0);
	return 0;
}
