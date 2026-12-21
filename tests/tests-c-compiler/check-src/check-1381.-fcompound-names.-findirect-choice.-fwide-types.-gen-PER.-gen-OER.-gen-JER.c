#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <E.h>
#include <F.h>
#include <Ch.h>

/*
 * Row 536: the types that contain each other through one object set are in two
 * modules, and the test is built with -findirect-choice and -fwide-types. The
 * alternative of the CHOICE of the open type that holds the type with the open
 * type is a pointer in every case; every codec round-trips nested values, and
 * every prefix and every input with one bit flipped is refused or decoded
 * without a fault (the test is built with the address sanitizer on the CI
 * machines).
 */

static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_JER, ATS_BASIC_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *json;
} cases[] = {
	{ &asn_DEF_E, "{\"id\":1,\"v\":true}" },
	{ &asn_DEF_E, "{\"id\":2,\"v\":{\"id\":3,\"v\":{\"id\":2,\"v\":{\"id\":1,\"v\":true}}}}" },
	{ &asn_DEF_E, "{\"id\":4,\"v\":{\"f\":{\"id\":2,\"v\":{\"id\":1,\"v\":true}}}}" },
	{ &asn_DEF_F, "{\"id\":3,\"v\":{\"id\":3,\"v\":{\"id\":2,\"v\":{\"id\":4,"
	  "\"v\":{\"n\":7}}},\"z\":true},\"z\":false}" },
	{ &asn_DEF_F, "{\"id\":1,\"v\":true}" },
	{ &asn_DEF_Ch, "{\"f\":{\"id\":4,\"v\":{\"f\":{\"id\":1,\"v\":true}}}}" },
	{ &asn_DEF_Ch, "{\"n\":200}" },
};

static void
check_one(size_t n, const asn_TYPE_descriptor_t *td, void *src) {
	size_t c;
	for(c = 0; c < sizeof(codecs) / sizeof(codecs[0]); c++) {
		asn_encode_to_new_buffer_result_t er;
		void *dst = NULL;
		asn_dec_rval_t rv;
		size_t k, size;
		unsigned char *buf;

		er = asn_encode_to_new_buffer(NULL, codecs[c], td, src);
		if(er.result.encoded <= 0 || !er.buffer) {
			fprintf(stderr, "case %lu codec %lu: encode failed\n", (unsigned long)n, (unsigned long)c);
			abort();
		}
		buf = (unsigned char *)er.buffer;
		size = (size_t)er.result.encoded;

		rv = asn_decode(NULL, codecs[c], td, &dst, buf, size);
		if(rv.code != RC_OK
		   || td->op->compare_struct(td, src, dst) != 0) {
			fprintf(stderr, "case %lu codec %lu: round trip failed (%d)\n",
			        (unsigned long)n, (unsigned long)c, (int)rv.code);
			abort();
		}
		ASN_STRUCT_FREE(*td, dst);

		/* every prefix: refused (or accepted when the rest is only
		 * insignificant), never a fault or a leak */
		for(k = 0; k < size; k++) {
			void *part = NULL;
			(void)asn_decode(NULL, codecs[c], td, &part, buf, k);
			ASN_STRUCT_FREE(*td, part);
		}
		/* every bit flipped once */
		for(k = 0; k < size; k++) {
			int bit;
			for(bit = 0; bit < 8; bit++) {
				void *bad = NULL;
				buf[k] ^= (unsigned char)(1 << bit);
				(void)asn_decode(NULL, codecs[c], td, &bad, buf, size);
				ASN_STRUCT_FREE(*td, bad);
				buf[k] ^= (unsigned char)(1 << bit);
			}
		}
		free(er.buffer);
	}
}

int
main(void) {
	size_t n;
	for(n = 0; n < sizeof(cases) / sizeof(cases[0]); n++) {
		void *src = NULL;
		asn_dec_rval_t rv = asn_decode(NULL, ATS_JER, cases[n].td, &src,
		                               cases[n].json, strlen(cases[n].json));
		if(rv.code != RC_OK) {
			fprintf(stderr, "case %lu: the JER source does not decode\n", (unsigned long)n);
			abort();
		}
		check_one(n, cases[n].td, src);
		ASN_STRUCT_FREE(*cases[n].td, src);
	}
	printf("check-1381: ok\n");
	return 0;
}
