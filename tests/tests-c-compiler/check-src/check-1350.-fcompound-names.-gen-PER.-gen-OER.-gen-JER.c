#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <E.h>
#include <F.h>
#include <G.h>
#include <Attr.h>
#include <Attr2.h>

/*
 * Row 528: an open type whose object set has a type that refers back to the
 * type with the open type. The alternative of the CHOICE the compiler makes
 * for the open type is a pointer; every decoder (BER, XER, OER, UPER, APER,
 * JER) allocates the value and stores it there. The values are read from JER,
 * written and read again by every codec, then every prefix and every input
 * with one bit flipped must be refused or decoded without a fault (the test
 * is built with the address sanitizer on the CI machines).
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
	{ &asn_DEF_E, "{\"id\":2,\"v\":{\"a\":{\"id\":1,\"v\":false},\"b\":{\"id\":2,"
	  "\"v\":{\"a\":{\"id\":1,\"v\":true},\"b\":{\"id\":8,\"v\":5},\"c\":{\"id\":1,"
	  "\"v\":true}}},\"c\":{\"id\":8,\"v\":3}}}" },
	{ &asn_DEF_E, "{\"id\":3,\"v\":[{\"id\":1,\"v\":true},{\"id\":3,\"v\":[{\"id\":8,"
	  "\"v\":1},{\"id\":6,\"v\":{\"id\":1,\"v\":false}}]},{\"id\":4,\"v\":[{\"id\":1,"
	  "\"v\":true}]}]}" },
	{ &asn_DEF_E, "{\"id\":4,\"v\":[{\"id\":6,\"v\":{\"id\":6,\"v\":{\"id\":1,\"v\":true}}}]}" },
	{ &asn_DEF_E, "{\"id\":5,\"v\":{\"x\":{\"id\":5,\"v\":{\"y\":true}}}}" },
	{ &asn_DEF_E, "{\"id\":5,\"v\":{\"y\":false}}" },
	{ &asn_DEF_E, "{\"id\":6,\"v\":{\"id\":2,\"v\":{\"a\":{\"id\":6,\"v\":{\"id\":1,"
	  "\"v\":true}},\"b\":{\"id\":1,\"v\":true},\"c\":{\"id\":1,\"v\":true}}}}" },
	{ &asn_DEF_F, "{\"id\":7,\"v\":{\"id\":1,\"v\":true,\"z\":true},\"z\":false}" },
	{ &asn_DEF_F, "{\"id\":7,\"v\":{\"id\":7,\"z\":true},\"z\":false}" },
	{ &asn_DEF_G, "{\"f\":{\"id\":7,\"v\":{\"id\":7,\"z\":true},\"z\":false},\"e\":[{\"id\":7,"
	  "\"v\":{\"id\":1,\"v\":true,\"z\":false},\"z\":true},{\"id\":1,\"v\":false,"
	  "\"z\":true}]}" },
	{ &asn_DEF_Attr, "{\"type\":1,\"values\":[true,false]}" },
	{ &asn_DEF_Attr, "{\"type\":2,\"values\":[{\"type\":3,\"values\":[1,2]},{\"type\":2,"
	  "\"values\":[{\"type\":1,\"values\":[true]},{\"type\":2,\"values\":[]}]}]}" },
	{ &asn_DEF_Attr2, "{\"type\":3,\"values\":[]}" },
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
	printf("check-1350: ok\n");
	return 0;
}
