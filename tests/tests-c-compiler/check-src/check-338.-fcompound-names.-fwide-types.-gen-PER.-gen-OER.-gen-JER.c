/*
 * With -fwide-types the contents octets of a base 10 value are kept as they
 * were received (BER NR1, NR2 and NR3 in any spelling), and DER (X.690
 * 11.3.2), OER and PER (X.691 15.2) write the one NR3 form: no spaces, no
 * plus sign, the first and the last digit of the mantissa not zero, the
 * decimal mark and E right after the mantissa, no leading zeros of the
 * exponent. A base 10 value beyond the range of a double (1E400, 1E-400) is
 * held, checked and written by its digits. See 338-real-canonical-decimal-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Any.h>
#include <Tag.h>
#include <Rec.h>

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

static void
tohex(const char *b, size_t n, char *hex) {
	size_t i;
	for(i = 0; i < n; i++)
		sprintf(hex + 2 * i, "%02x", (unsigned char)b[i]);
	hex[2 * n] = 0;
}

/* A REAL_t with the given contents octets (the buffer is NUL terminated) */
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

static void
hexeq(const char *what, const char *b, size_t n, const char *expected) {
	char hex[2048];
	tohex(b, n, hex);
	if(strcmp(hex, expected)) {
		fprintf(stderr, "%s: %s, expected %s\n", what, hex, expected);
		abort();
	}
}

/*
 * The decimal contents octets in (a BER NR1, NR2 or NR3 spelling) are written
 * by DER, OER, UPER and APER as the contents octets expected (hex, after the
 * contents octets' length).
 */
static void
canon(const char *in, size_t inlen, const char *contents_hex) {
	char out[1024], want[1024];
	REAL_t *p = raw(in, inlen);
	size_t n, clen = strlen(contents_hex) / 2;

	/* DER: 09 <len> contents */
	n = enc(&asn_DEF_Any, p, ATS_DER, out, sizeof(out));
	snprintf(want, sizeof(want), "09%02x%s", (unsigned)clen, contents_hex);
	hexeq("DER", out, n, want);
	/* OER: <len> contents */
	n = enc(&asn_DEF_Any, p, ATS_CANONICAL_OER, out, sizeof(out));
	snprintf(want, sizeof(want), "%02x%s", (unsigned)clen, contents_hex);
	hexeq("OER", out, n, want);
	/* PER: a length determinant of one octet, then contents */
	n = enc(&asn_DEF_Any, p, ATS_UNALIGNED_CANONICAL_PER, out, sizeof(out));
	hexeq("UPER", out, n, want);
	n = enc(&asn_DEF_Any, p, ATS_ALIGNED_CANONICAL_PER, out, sizeof(out));
	hexeq("APER", out, n, want);
	/* the value held is not changed by the encoding */
	assert(p->size == inlen && !memcmp(p->buf, in, inlen));
	ASN_STRUCT_FREE(asn_DEF_Any, p);
}

int
main(void) {
	char out[2048], hex[4096];
	REAL_t *p, *q;
	Rec_t r;
	size_t n;

	/* 1.5 as NR2, NR3, with spaces and a plus sign, a comma, leading zeros */
	/* canonical: 03 "15.E-1" */
#define CANON_15 "03" "31352e452d31"
	canon("\x02" "1.5", 4, CANON_15);
	canon("\x03" "1.5E0", 6, CANON_15);
	canon("\x03" "15E-1", 6, CANON_15);
	canon("\x03" "  +1.5e+0", 10, CANON_15);
	canon("\x02" "1,5", 4, CANON_15);
	canon("\x03" "0015.0E-1", 10, CANON_15);
	canon("\x03" "1.50E+0", 8, CANON_15);
	canon("\x03" "0.15E1", 7, CANON_15);
	/* NR1: 100 is 1 x 10^2 (no plus sign, no exponent zeros) */
	canon("\x01" "100", 4, "03" "312e4532");
	canon("\x01" "-100", 5, "03" "2d312e4532");
	canon("\x01" "7", 2, "03" "372e452b30");
	/* an exponent of 0 is "+0" (11.3.2.6) */
	canon("\x03" "7.0E-0", 7, "03" "372e452b30");
	/* a number that is already canonical is not changed */
	canon("\x03" "15.E-1", 7, CANON_15);
	/* zero is plus zero (no contents) or minus zero (8.5.2, 8.5.9) */
	canon("\x02" "0.0", 4, "");
	canon("\x03" "0.0E5", 6, "");
	canon("\x02" "-0.0", 5, "43");
	/* binary and special values are written as they are */
	canon("\x80\xff\x03", 3, "80ff03");
	canon("\x40", 1, "40");

	/* BER in, DER out: the NR2 text received is written as NR3 */
	{
		static const char ber[] = { 0x09, 0x04, 0x02, '1', '.', '5' };
		p = dec(&asn_DEF_Any, ATS_BER, ber, sizeof(ber));
		assert(p && p->size == 4 && p->buf[0] == 0x02);
		n = enc(&asn_DEF_Any, p, ATS_DER, out, sizeof(out));
		hexeq("BER to DER", out, n, "0907" "03" "31352e452d31");
		/* BER decode of the DER output gives the canonical form */
		q = dec(&asn_DEF_Any, ATS_DER, out, n);
		assert(q && q->size == 7 && q->buf[0] == 0x03);
		ASN_STRUCT_FREE(asn_DEF_Any, q);
		ASN_STRUCT_FREE(asn_DEF_Any, p);
	}

	/* a tagged and a member REAL take the same way */
	{
		Tag_t *t = (Tag_t *)raw("\x02" "1.5", 4);
		n = enc(&asn_DEF_Tag, t, ATS_DER, out, sizeof(out));
		hexeq("tagged", out, n, "4507" "03" "31352e452d31");
		ASN_STRUCT_FREE(asn_DEF_Tag, t);

		memset(&r, 0, sizeof(r));
		r.a.buf = calloc(1, 5); memcpy(r.a.buf, "\x02" "2.5", 4);
		r.a.size = 4;
		r.b = (REAL_t *)raw("\x01" "30", 3);
		n = enc(&asn_DEF_Rec, &r, ATS_DER, out, sizeof(out));
		hexeq("member", out, n,
		      "3010" "8007" "03" "32352e452d31" "8105" "03" "332e4531");
		ASN_STRUCT_RESET(asn_DEF_Rec, &r);
	}

	/*
	 * A base 10 value beyond the range of a double is a value (X.680
	 * 21.3): the XER and JER decoders keep its digits, every encoder writes
	 * them, and a constraint-free type accepts it.
	 */
	{
		static const char *const big[][4] = {
			/* XER text, XER out, DER contents, JER */
			{ "1E400", "1.0E400", "03" "312e45343030", "1e400" },
			{ "-2.5E-400", "-2.5E-400", "03" "2d32352e452d343031",
			  "-2.5e-400" },
			{ "9.99999999E999", "9.99999999E999",
			  "03" "3939393939393939392e45393931", "9.99999999e999" },
		};
		size_t i;
		for(i = 0; i < sizeof(big) / sizeof(big[0]); i++) {
			char text[256], want[256];
			char eb[256];
			size_t el = sizeof(eb);
			snprintf(text, sizeof(text), "<Any>%s</Any>", big[i][0]);
			p = dec(&asn_DEF_Any, ATS_BASIC_XER, text, strlen(text));
			if(!p) { fprintf(stderr, "%s: not decoded\n", big[i][0]); abort(); }
			assert(!asn_REAL_is_base2(p));
			assert(asn_check_constraints(&asn_DEF_Any, p, eb, &el) == 0);
			n = enc(&asn_DEF_Any, p, ATS_BASIC_XER, out, sizeof(out));
			snprintf(want, sizeof(want), "<Any>%s</Any>", big[i][1]);
			if(strcmp(out, want)) {
				fprintf(stderr, "XER %s, expected %s\n", out, want);
				abort();
			}
			n = enc(&asn_DEF_Any, p, ATS_DER, out, sizeof(out));
			assert(n > 2);
			tohex(out + 2, n - 2, hex);
			if(strcmp(hex, big[i][2])) {
				fprintf(stderr, "DER %s, expected %s\n", hex, big[i][2]);
				abort();
			}
			/* DER, OER and PER read it back to the same value */
			{
				static const enum asn_transfer_syntax back[3] = {
					ATS_DER, ATS_CANONICAL_OER,
					ATS_UNALIGNED_CANONICAL_PER };
				int k;
				for(k = 0; k < 3; k++) {
					n = enc(&asn_DEF_Any, p, back[k], out, sizeof(out));
					q = dec(&asn_DEF_Any, back[k], out, n);
					assert(q && q->size == p->size
					       && !memcmp(q->buf, p->buf, p->size));
					assert(asn_DEF_Any.op->compare_struct(&asn_DEF_Any,
					                                     p, q) == 0);
					ASN_STRUCT_FREE(asn_DEF_Any, q);
				}
			}
			/* JER: the object of X.697 23.4, with the same digits */
			n = enc(&asn_DEF_Any, p, ATS_JER_MINIFIED, out, sizeof(out));
			snprintf(want, sizeof(want), "{\"base10Value\":%s}", big[i][3]);
			if(strcmp(out, want)) {
				fprintf(stderr, "JER %s, expected %s\n", out, want);
				abort();
			}
			q = dec(&asn_DEF_Any, ATS_JER, out, n);
			/* the digits are the same, in the NR3 form of the JSON text */
			assert(q && asn_DEF_Any.op->compare_struct(&asn_DEF_Any,
			                                          p, q) == 0);
			ASN_STRUCT_FREE(asn_DEF_Any, q);
			ASN_STRUCT_FREE(asn_DEF_Any, p);
		}
	}

	/* Values beyond the range of a double compare by their digits */
	{
		REAL_t *a = raw("\x03" "1.E400", 7), *b = raw("\x03" "2.E400", 7);
		REAL_t *c = raw("\x03" "1.E-400", 8), *d = raw("\x03" "1.E+0", 6);
		REAL_t *e = raw("\x03" "1.E401", 7);
		const asn_TYPE_descriptor_t *td = &asn_DEF_Any;
		assert(td->op->compare_struct(td, a, a) == 0);
		assert(td->op->compare_struct(td, a, b) < 0);
		assert(td->op->compare_struct(td, b, a) > 0);
		assert(td->op->compare_struct(td, a, e) < 0);
		assert(td->op->compare_struct(td, c, d) < 0);
		assert(td->op->compare_struct(td, d, a) < 0);
		assert(td->op->compare_struct(td, c, a) < 0);
		ASN_STRUCT_FREE(asn_DEF_Any, a); ASN_STRUCT_FREE(asn_DEF_Any, b);
		ASN_STRUCT_FREE(asn_DEF_Any, c); ASN_STRUCT_FREE(asn_DEF_Any, d);
		ASN_STRUCT_FREE(asn_DEF_Any, e);
	}

	/* An exponent has any number of digits (row 286, check-389) */
	{
		void *q = dec(&asn_DEF_Any, ATS_BASIC_XER,
		              "<Any>1E99999999999</Any>", 24);
		assert(q);
		ASN_STRUCT_FREE(asn_DEF_Any, q);
		q = dec(&asn_DEF_Any, ATS_BASIC_XER,
		        "<Any>1E999999999999999999</Any>", 31);
		assert(q);
		ASN_STRUCT_FREE(asn_DEF_Any, q);
	}

	printf("check-338 OK\n");
	return 0;
}
