/*
 * The EXTERNAL codecs on well and ill formed input (KNOWN-ISSUES row 558).
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <EXTERNAL_type.h>

struct input {
	const char *bytes;
	size_t size;
};
#define IN(s) { s, sizeof(s) - 1 }

static EXTERNAL_t *
decode(enum asn_transfer_syntax syntax, const void *buf, size_t size,
       enum asn_dec_rval_code_e *code) {
	/* an exact copy: a read past the end is seen by the sanitizers */
	uint8_t *copy = malloc(size ? size : 1);
	void *st = NULL;
	asn_dec_rval_t rv;

	assert(copy);
	memcpy(copy, buf, size);
	rv = asn_decode(NULL, syntax, &asn_DEF_EXTERNAL, &st, copy, size);
	free(copy);
	if(code) *code = rv.code;
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(asn_DEF_EXTERNAL, st);
		return NULL;
	}
	assert(st);
	return st;
}

/* DER of the decoded value */
static void
expect_der(enum asn_transfer_syntax syntax, const struct input *in,
           const struct input *der) {
	EXTERNAL_t *e = decode(syntax, in->bytes, in->size, NULL);
	uint8_t buf[128];
	asn_enc_rval_t er;

	assert(e);
	er = der_encode_to_buffer(&asn_DEF_EXTERNAL, e, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)der->size);
	assert(!memcmp(buf, der->bytes, der->size));
	ASN_STRUCT_FREE(asn_DEF_EXTERNAL, e);
}

static void
check_ber_forms(void) {
	static const struct input der = IN("\x28\x07\x02\x01\x05\x81\x02" "ab");
	/* indefinite length, the octets in two segments */
	static const struct input ber = IN("\x28\x80\x02\x01\x05\xa1\x80"
					   "\x04\x01" "a" "\x04\x01" "b"
					   "\x00\x00\x00\x00");
	static const struct input single = IN("\x28\x09\x06\x02\x2a\x03"
					      "\xa0\x03\x02\x01\x05");

	expect_der(ATS_BER, &ber, &der);
	expect_der(ATS_BER, &der, &der);
	expect_der(ATS_BER, &single, &single);
}

static void
check_bad(void) {
	static const struct input ber[] = {
		IN("\x28\x00"),
		/* no encoding */
		IN("\x28\x03\x02\x01\x05"),
		/* no reference */
		IN("\x28\x04\x81\x02" "ab"),
		/* two encodings */
		IN("\x28\x0b\x02\x01\x05\x81\x02" "ab" "\x81\x02" "cd"),
		/* an alternative [3] */
		IN("\x28\x07\x02\x01\x05\x83\x02" "ab"),
		/* a SEQUENCE where EXTERNAL is meant */
		IN("\x30\x07\x02\x01\x05\x81\x02" "ab"),
		/* two values in [0] */
		IN("\x28\x0b\x02\x01\x05\xa0\x06\x02\x01\x05\x02\x01\x06"),
		/* an empty [0] */
		IN("\x28\x05\x02\x01\x05\xa0\x00"),
	};
	static const struct input oer[] = {
		IN("\x00\x81\x02" "ab"),		/* no reference */
		IN("\x40\x01\x05\x83\x02" "ab"),	/* an alternative [3] */
		IN("\x40\x01\x05\x80\xff"),		/* a bad length */
		IN("\x40\x01\x05\x80\x05" "ab"),	/* truncated */
	};
	static const struct input uper[] = {
		IN("\x08\x13\x0b\x10"),		/* no reference */
		IN("\x40\x20\xac\x00"),		/* a fourth alternative */
	};
	enum asn_dec_rval_code_e code;
	size_t i;

	for(i = 0; i < sizeof(ber) / sizeof(ber[0]); i++) {
		if(decode(ATS_BER, ber[i].bytes, ber[i].size, &code)) {
			fprintf(stderr, "BER %d accepted\n", (int)i);
			assert(0);
		}
	}
	for(i = 0; i < sizeof(oer) / sizeof(oer[0]); i++) {
		if(decode(ATS_CANONICAL_OER, oer[i].bytes, oer[i].size, &code)) {
			fprintf(stderr, "OER %d accepted\n", (int)i);
			assert(0);
		}
	}
	for(i = 0; i < sizeof(uper) / sizeof(uper[0]); i++) {
		if(decode(ATS_UNALIGNED_CANONICAL_PER, uper[i].bytes,
			  uper[i].size, &code)) {
			fprintf(stderr, "UPER %d accepted\n", (int)i);
			assert(0);
		}
	}
}

/* Every prefix of a value fails and every single bit flip is survived */
static void
check_damaged(void) {
	static const struct {
		enum asn_transfer_syntax syntax;
		struct input in;
	} v[] = {
		{ ATS_DER, IN("\x28\x0e\x06\x02\x2a\x03\x02\x01\x05\x07\x01"
			      "d\x82\x02\x05\xa0") },
		{ ATS_DER, IN("\x28\x09\x06\x02\x2a\x03\xa0\x03\x02\x01\x05") },
		{ ATS_UNALIGNED_CANONICAL_PER,
		  IN("\xe0\x45\x40\x60\x20\xa0\x2c\x90\x1d") },
		{ ATS_UNALIGNED_CANONICAL_PER,
		  IN("\x80\x45\x40\x60\x10\x08\x28") },
		{ ATS_ALIGNED_CANONICAL_PER,
		  IN("\x80\x02\x2a\x03\x00\x02\x01\x05") },
		{ ATS_CANONICAL_OER,
		  IN("\xe0\x02\x2a\x03\x01\x05\x01" "d\x82\x02\x05\xa0") },
		{ ATS_CANONICAL_OER, IN("\x80\x02\x2a\x03\x80\x02\x01\x05") },
		{ ATS_BASIC_XER, IN("<SEQUENCE><indirect-reference>5"
				    "</indirect-reference><encoding>"
				    "<octet-aligned>6162</octet-aligned>"
				    "</encoding></SEQUENCE>") },
		{ ATS_JER, IN("{\"indirect-reference\":5,\"encoding\":"
			      "{\"octet-aligned\":\"6162\"}}") },
	};
	size_t i, n;
	int bit;

	for(i = 0; i < sizeof(v) / sizeof(v[0]); i++) {
		EXTERNAL_t *e = decode(v[i].syntax, v[i].in.bytes,
				       v[i].in.size, NULL);
		uint8_t *m = malloc(v[i].in.size);
		int text = v[i].syntax == ATS_BASIC_XER
			   || v[i].syntax == ATS_JER;

		if(!e) fprintf(stderr, "value %d not decoded\n", (int)i);
		assert(e && m);
		ASN_STRUCT_FREE(asn_DEF_EXTERNAL, e);
		for(n = 0; n < v[i].in.size; n++) {
			e = decode(v[i].syntax, v[i].in.bytes, n, NULL);
			assert(!e);
		}
		for(n = 0; n < v[i].in.size && !(text && n); n++) {
			for(bit = 0; bit < 8; bit++) {
				memcpy(m, v[i].in.bytes, v[i].in.size);
				m[n] ^= 1 << bit;
				e = decode(v[i].syntax, m, v[i].in.size, NULL);
				ASN_STRUCT_FREE(asn_DEF_EXTERNAL, e);
			}
		}
		free(m);
	}
}

int
main(void) {
	check_ber_forms();
	check_bad();
	check_damaged();
	return 0;
}
