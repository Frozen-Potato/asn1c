/*
 * The EMBEDDED PDV and CHARACTER STRING codecs on well and ill formed input
 * (KNOWN-ISSUES row 558).
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <EMBEDDED_PDV.h>
#include <CHARACTER_STRING.h>

struct input {
	const char *bytes;
	size_t size;
};
#define IN(s) { s, sizeof(s) - 1 }

static void *
decode(enum asn_transfer_syntax syntax, asn_TYPE_descriptor_t *td,
       const void *buf, size_t size) {
	/* an exact copy: a read past the end is seen by the sanitizers */
	uint8_t *copy = malloc(size ? size : 1);
	void *st = NULL;
	asn_dec_rval_t rv;

	assert(copy);
	memcpy(copy, buf, size);
	rv = asn_decode(NULL, syntax, td, &st, copy, size);
	free(copy);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return NULL;
	}
	assert(st);
	return st;
}

static void
expect_der(asn_TYPE_descriptor_t *td, const struct input *in,
	   const struct input *der) {
	void *st = decode(ATS_BER, td, in->bytes, in->size);
	uint8_t buf[128];
	asn_enc_rval_t er;

	assert(st);
	er = der_encode_to_buffer(td, st, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)der->size);
	assert(!memcmp(buf, der->bytes, der->size));
	ASN_STRUCT_FREE(*td, st);
}

static void
check_ber_forms(void) {
	static const struct input der
		= IN("\x2b\x0a\xa0\x04\x81\x02\x2a\x03\x82\x02" "ab");
	/* indefinite lengths, the octets in two segments */
	static const struct input ber
		= IN("\x2b\x80\xa0\x80\x81\x02\x2a\x03\x00\x00\xa2\x80"
		     "\x04\x01" "a" "\x04\x01" "b" "\x00\x00\x00\x00");
	static const struct input str_der
		= IN("\x3d\x08\xa0\x02\x85\x00\x82\x02" "ab");
	static const struct input str_ber
		= IN("\x3d\x81\x08\xa0\x02\x85\x00\x82\x02" "ab");
	static const struct input bad[] = {
		/* no identification, no data-value */
		IN("\x2b\x04\x82\x02" "ab"),
		IN("\x2b\x06\xa0\x04\x81\x02\x2a\x03"),
		/* the data-value is [2], not [1] (X.680 36.5) */
		IN("\x2b\x0a\xa0\x04\x81\x02\x2a\x03\x81\x02" "ab"),
		/* a data-value-descriptor is not part of the type */
		IN("\x2b\x0d\xa0\x04\x81\x02\x2a\x03\x07\x01" "d"
		   "\x82\x02" "ab"),
		/* no alternative, two of them, an unknown one */
		IN("\x2b\x06\xa0\x00\x82\x02" "ab"),
		IN("\x2b\x0c\xa0\x06\x81\x02\x2a\x03\x85\x00\x82\x02" "ab"),
		IN("\x2b\x08\xa0\x02\x86\x00\x82\x02" "ab"),
		/* identification without its own tag [0] */
		IN("\x2b\x08\x81\x02\x2a\x03\x82\x02" "ab"),
		/* the other type's tag */
		IN("\x3d\x08\xa0\x02\x85\x00\x82\x02" "ab"),
	};
	size_t i;

	expect_der(&asn_DEF_EMBEDDED_PDV, &ber, &der);
	expect_der(&asn_DEF_EMBEDDED_PDV, &der, &der);
	expect_der(&asn_DEF_CHARACTER_STRING, &str_ber, &str_der);
	for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		assert(!decode(ATS_BER, &asn_DEF_EMBEDDED_PDV,
			       bad[i].bytes, bad[i].size));
}

/* Every shorter input fails, every changed bit leaves a usable decoder */
static void
check_damaged(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
	      const void *st) {
	static const enum asn_transfer_syntax all[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER,
		ATS_CANONICAL_XER };
	asn_encode_to_new_buffer_result_t r
		= asn_encode_to_new_buffer(NULL, syntax, td, st);
	uint8_t *buf = r.buffer;
	size_t size = (size_t)r.result.encoded;
	size_t i, a;
	void *got;

	assert(r.result.encoded > 0);
	for(i = 0; i < size; i++) {
		got = decode(syntax, td, buf, i);
		assert(!got);
	}
	for(i = 0; i < size * 8; i++) {
		buf[i / 8] ^= 1 << (i % 8);
		got = decode(syntax, td, buf, size);
		if(got) {
			(void)asn_check_constraints(td, got, NULL, NULL);
			for(a = 0; a < sizeof(all) / sizeof(all[0]); a++) {
				asn_encode_to_new_buffer_result_t o
					= asn_encode_to_new_buffer(NULL,
						all[a], td, got);
				free(o.buffer);
			}
			ASN_STRUCT_FREE(*td, got);
		}
		buf[i / 8] ^= 1 << (i % 8);
	}
	free(buf);
}

static void
check_type(asn_TYPE_descriptor_t *td) {
	static const enum asn_transfer_syntax syntaxes[] = {
		ATS_BER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER,
		ATS_CANONICAL_XER };
	/* context-negotiation and syntaxes, in DER, with the data "ab" */
	static const struct input values[] = {
		IN("\x0f\xa0\x09\xa3\x07\x80\x01\x05\x81\x02\x51\x01"
		   "\x82\x02" "ab"),
		IN("\x10\xa0\x0a\xa0\x08\x80\x02\x2a\x03\x81\x02\x51\x01"
		   "\x82\x02" "ab"),
	};
	size_t v, i;

	for(v = 0; v < sizeof(values) / sizeof(values[0]); v++) {
		uint8_t der[32];
		void *st;

		/* the tag of the type */
		der[0] = td == &asn_DEF_EMBEDDED_PDV ? 0x2b : 0x3d;
		memcpy(der + 1, values[v].bytes, values[v].size);
		st = decode(ATS_BER, td, der, values[v].size + 1);
		assert(st);
		assert(asn_check_constraints(td, st, NULL, NULL) == 0);
		for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
			/* BER is written as DER */
			check_damaged(td, syntaxes[i] == ATS_BER
					? ATS_DER : syntaxes[i], st);
		}
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	check_ber_forms();
	check_type(&asn_DEF_EMBEDDED_PDV);
	check_type(&asn_DEF_CHARACTER_STRING);
	printf("OK\n");
	return 0;
}
