/*
 * Comments inside a braced DEFAULT (KNOWN-ISSUES row 697): a value equal to
 * the DEFAULT is not encoded in DER (X.690 11.5), CANONICAL-PER (X.691 19.5)
 * and CANONICAL-OER (X.696 31.9), and an absent one is read as the DEFAULT.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <D1.h>
#include <D2.h>
#include <D3.h>
#include <D4.h>
#include <D5.h>
#include <D6.h>
#include <D7.h>
#include <D8.h>
#include <D9.h>
#include <D10.h>
#include <D11.h>
#include <D12.h>
#include <D13.h>
#include <D15.h>
#include <D16.h>

/* The DER with the DEFAULT value written out, and with it left out */
static const struct { asn_TYPE_descriptor_t *td; const char *full, *der; } eq[] = {
	{ &asn_DEF_D1, "300ba0060201010201028101ff", "30038101ff" },
	{ &asn_DEF_D2, "300ba0060201010201028101ff", "30038101ff" },
	{ &asn_DEF_D3, "310ba0068001018101028101ff", "31038101ff" },
	{ &asn_DEF_D4, "300ba0068001018101ff8101ff", "30038101ff" },
	{ &asn_DEF_D5, "300da008a1068001018101028101ff", "30038101ff" },
	{ &asn_DEF_D6, "3015a010a006020101020102a1068001038101048101ff", "30038101ff" },
	{ &asn_DEF_D7, "3007800206c08101ff", "30038101ff" },
	{ &asn_DEF_D8, "300780022a038101ff", "30038101ff" },
	{ &asn_DEF_D9, "300880038001038101ff", "30038101ff" },
	{ &asn_DEF_D10, "300c8007612d2d622f2a638101ff", "30038101ff" },
	{ &asn_DEF_D11, "300ba0060201010201028101ff", "30038101ff" },
	{ &asn_DEF_D12, "300ba0060201010201028101ff", "30038101ff" },
	{ &asn_DEF_D13, "300ea0090201010201020201038101ff", "30038101ff" },
	{ &asn_DEF_D15, "300ba0060201010201028101ff", "30038101ff" },
	{ &asn_DEF_D16, "300c8007612d2d62202f2a8101ff", "30038101ff" },
};

/* Values that are not the DEFAULT: they stay as they are */
static const struct { asn_TYPE_descriptor_t *td; const char *der; } ne[] = {
	{ &asn_DEF_D1, "300ba0060201010201038101ff" },
	{ &asn_DEF_D6, "3015a010a006020101020102a1068001038101058101ff" },
	{ &asn_DEF_D7, "3007800207808101ff" },
	{ &asn_DEF_D13, "300ba0060201010201028101ff" },
	{ &asn_DEF_D10, "30098004612d2d628101ff" },
};

static int failures;

static size_t
from_hex(const char *hex, unsigned char *out) {
	size_t n = 0;
	for(; *hex; hex += 2) {
		unsigned x;
		assert(sscanf(hex, "%2x", &x) == 1);
		out[n++] = (unsigned char)x;
	}
	return n;
}

static void
check(const asn_TYPE_descriptor_t *td, const void *st,
	  enum asn_transfer_syntax syntax, const char *hex) {
	unsigned char expect[100], out[100];
	size_t size = from_hex(hex, expect);
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, st, out, sizeof(out));
	if(er.encoded != (ssize_t)size || memcmp(out, expect, size)) {
		ssize_t i;
		printf("%s: syntax %d: expected %s, got ", td->name, (int)syntax, hex);
		for(i = 0; i < er.encoded; i++) printf("%02x", out[i]);
		printf(" (%d)\n", (int)er.encoded);
		failures++;
	}
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
	   const char *hex) {
	unsigned char buf[100];
	size_t size = from_hex(hex, buf);
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, buf, size);
	if(rv.code != RC_OK || rv.consumed != size) {
		printf("%s: syntax %d: %s not decoded\n", td->name, (int)syntax, hex);
		failures++;
		ASN_STRUCT_FREE(*td, st);
		return 0;
	}
	return st;
}

static void
xer(const asn_TYPE_descriptor_t *td, const void *st, char *out, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, st,
		out, size - 1);
	assert(er.encoded >= 0 && (size_t)er.encoded < size);
	out[er.encoded] = 0;
}

int
main(void) {
	size_t i;

	for(i = 0; i < sizeof(eq) / sizeof(eq[0]); i++) {
		const asn_TYPE_descriptor_t *td = eq[i].td;
		void *full = decode(td, ATS_BER, eq[i].full);
		void *none = decode(td, ATS_BER, eq[i].der);
		char x1[500], x2[500];
		if(!full || !none) continue;
		check(td, full, ATS_DER, eq[i].der);
		check(td, none, ATS_DER, eq[i].der);
		/* what an absent component is read as is the value written out */
		xer(td, full, x1, sizeof(x1));
		xer(td, none, x2, sizeof(x2));
		if(strcmp(x1, x2)) {
			printf("%s: %s differs from %s\n", td->name, x2, x1);
			failures++;
		}
#ifndef ASN_DISABLE_PER_SUPPORT
		check(td, full, ATS_UNALIGNED_CANONICAL_PER, "40");
		{
			void *st = decode(td, ATS_UNALIGNED_CANONICAL_PER, "40");
			if(st) check(td, st, ATS_DER, eq[i].der);
			ASN_STRUCT_FREE(*td, st);
		}
#endif
#ifndef ASN_DISABLE_OER_SUPPORT
		check(td, full, ATS_CANONICAL_OER, "00ff");
		{
			void *st = decode(td, ATS_CANONICAL_OER, "00ff");
			if(st) check(td, st, ATS_DER, eq[i].der);
			ASN_STRUCT_FREE(*td, st);
		}
#endif
		ASN_STRUCT_FREE(*td, full);
		ASN_STRUCT_FREE(*td, none);
	}

	for(i = 0; i < sizeof(ne) / sizeof(ne[0]); i++) {
		void *st = decode(ne[i].td, ATS_BER, ne[i].der);
		if(st) check(ne[i].td, st, ATS_DER, ne[i].der);
		ASN_STRUCT_FREE(*ne[i].td, st);
	}

	printf("%d failures\n", failures);
	return failures != 0;
}
