/*
 * XER decoding of an INTEGER of any length (X.693 on INTEGER: the value is
 * its decimal digits; X.680 3.8.48: any whole number). A value beyond 64 bits
 * decodes into INTEGER_t and re-encodes to the same text; a native integer
 * type still refuses a value it cannot hold; malformed text is still refused.
 * See 245-xer-wide-integer-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <INTEGER.h>
#include <Small.h>
#include <Unsig.h>

static char outbuf[512];
static size_t outlen;

static int
consume(const void *b, size_t n, void *key) {
	(void)key;
	assert(outlen + n < sizeof(outbuf));
	memcpy(outbuf + outlen, b, n);
	outlen += n;
	outbuf[outlen] = 0;
	return 0;
}

static void
enc(const asn_TYPE_descriptor_t *td, const void *st, enum xer_encoder_flags_e f) {
	asn_enc_rval_t er;
	outlen = 0;
	outbuf[0] = 0;
	er = xer_encode(td, st, f, consume, 0);
	assert(er.encoded != -1);
	/* BASIC-XER ends the element with a newline */
	while(outlen && outbuf[outlen - 1] == '\n') outbuf[--outlen] = 0;
}

static asn_dec_rval_t
dec(const asn_TYPE_descriptor_t *td, void **st, const char *name,
    const char *body) {
	char xml[600];
	int n = snprintf(xml, sizeof(xml), "<%s>%s</%s>", name, body, name);
	assert(n > 0 && (size_t)n < sizeof(xml));
	return xer_decode(0, td, st, xml, (size_t)n);
}

struct vec {
	const char *text;
	const char *bytes;	/* the expected big-endian two's complement */
	size_t size;
};

int
main(void) {
	static const struct vec v[] = {
		{ "0", "\x00", 1 },
		{ "-1", "\xff", 1 },
		{ "9223372036854775807", "\x7f\xff\xff\xff\xff\xff\xff\xff", 8 },
		{ "9223372036854775808", "\x00\x80\x00\x00\x00\x00\x00\x00\x00", 9 },
		{ "18446744073709551615", "\x00\xff\xff\xff\xff\xff\xff\xff\xff", 9 },
		{ "18446744073709551616", "\x01\x00\x00\x00\x00\x00\x00\x00\x00", 9 },
		{ "-9223372036854775808", "\x80\x00\x00\x00\x00\x00\x00\x00", 8 },
		{ "-9223372036854775809", "\xff\x7f\xff\xff\xff\xff\xff\xff\xff", 9 },
		{ "-18446744073709551617", "\xfe\xff\xff\xff\xff\xff\xff\xff\xff", 9 },
		{ "10000000000000000000000000000000000000000",
		  "\x1d\x63\x29\xf1\xc3\x5c\xa4\xbf\xab\xb9\xf5\x61\x00\x00\x00\x00\x00", 17 },
		{ "-10000000000000000000000000000000000000000",
		  "\xe2\x9c\xd6\x0e\x3c\xa3\x5b\x40\x54\x46\x0a\x9f\x00\x00\x00\x00\x00", 17 },
	};
	static const char *const bad[] = {
		"", "-", "1z", "--1", " 1 2", "1-", "+", "- 1", "1.5", "0x10"
	};
	static const enum xer_encoder_flags_e flags[] = {
		XER_F_BASIC, XER_F_CANONICAL
	};
	size_t i, k;

	for(i = 0; i < sizeof(v) / sizeof(v[0]); i++) {
		for(k = 0; k < 2; k++) {
			INTEGER_t *w = 0;
			INTEGER_t exp;
			asn_dec_rval_t rv;
			char want[600];

			rv = dec(&asn_DEF_INTEGER, (void **)&w, "INTEGER", v[i].text);
			if(rv.code != RC_OK)
				fprintf(stderr, "FAIL decode %s\n", v[i].text);
			assert(rv.code == RC_OK);
			assert(w);

			memset(&exp, 0, sizeof(exp));
			exp.buf = (uint8_t *)malloc(v[i].size + 1);
			assert(exp.buf);
			memcpy(exp.buf, v[i].bytes, v[i].size);
			exp.size = v[i].size;
			assert(asn_DEF_INTEGER.op->compare_struct(&asn_DEF_INTEGER, w, &exp) == 0);
			free(exp.buf);

			enc(&asn_DEF_INTEGER, w, flags[k]);
			snprintf(want, sizeof(want), "<INTEGER>%s</INTEGER>", v[i].text);
			if(strcmp(outbuf, want))
				fprintf(stderr, "FAIL encode: %s vs %s\n", outbuf, want);
			assert(strcmp(outbuf, want) == 0);
			ASN_STRUCT_FREE(asn_DEF_INTEGER, w);
		}
	}

	/* Leading and trailing whitespace are still accepted */
	{
		INTEGER_t *w = 0;
		asn_dec_rval_t rv = dec(&asn_DEF_INTEGER, (void **)&w, "INTEGER",
		                        " 18446744073709551616 ");
		assert(rv.code == RC_OK);
		enc(&asn_DEF_INTEGER, w, XER_F_CANONICAL);
		assert(strcmp(outbuf, "<INTEGER>18446744073709551616</INTEGER>") == 0);
		ASN_STRUCT_FREE(asn_DEF_INTEGER, w);
	}

	/* Malformed text stays refused */
	for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
		INTEGER_t *w = 0;
		asn_dec_rval_t rv = dec(&asn_DEF_INTEGER, (void **)&w, "INTEGER", bad[i]);
		if(rv.code == RC_OK)
			fprintf(stderr, "FAIL accepted \"%s\"\n", bad[i]);
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(asn_DEF_INTEGER, w);
	}
	{
		INTEGER_t *w = 0;
		asn_dec_rval_t rv = dec(&asn_DEF_INTEGER, (void **)&w, "INTEGER",
		                        "100000000000000000000x");
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(asn_DEF_INTEGER, w);
		w = 0;
		rv = dec(&asn_DEF_INTEGER, (void **)&w, "INTEGER",
		         "-100000000000000000000-");
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(asn_DEF_INTEGER, w);
	}

	/* A native integer type still refuses a value it cannot hold */
	{
		static const char *const big[] = {
			"18446744073709551616", "-9223372036854775809",
			"-18446744073709551617",
			"10000000000000000000000000000000000000000",
			"-10000000000000000000000000000000000000000"
		};
		Small_t *s = 0;
		Unsig_t *u = 0;
		asn_dec_rval_t rv;

		for(i = 0; i < sizeof(big) / sizeof(big[0]); i++) {
			s = 0;
			u = 0;
			rv = dec(&asn_DEF_Small, (void **)&s, "Small", big[i]);
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(asn_DEF_Small, s);
			rv = dec(&asn_DEF_Unsig, (void **)&u, "Unsig", big[i]);
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(asn_DEF_Unsig, u);
		}
		s = 0;
		u = 0;
		rv = dec(&asn_DEF_Small, (void **)&s, "Small", "-100");
		assert(rv.code == RC_OK && s && *s == -100);
		ASN_STRUCT_FREE(asn_DEF_Small, s);
		rv = dec(&asn_DEF_Unsig, (void **)&u, "Unsig", "4294967295");
		assert(rv.code == RC_OK && u && *u == 4294967295u);
		ASN_STRUCT_FREE(asn_DEF_Unsig, u);
	}

	printf("check-245: PASS\n");
	return 0;
}
