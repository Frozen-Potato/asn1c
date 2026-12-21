#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <E.h>
#include <F.h>
#include <H1.h>
#include <H3.h>
#include <K.h>
#include <K2.h>
#include <L1.h>
#include <L2.h>
#include <O1.h>
#include <O2.h>
#include <Al.h>
#include <At1.h>
#include <At2.h>
#include <P1.h>

/*
 * Row 536: types that contain each other through the object set of an open
 * type (two types with an open type of one set; a cycle of three types
 * through two sets; a cycle through a CHOICE, a SEQUENCE OF and a SET OF; an
 * OPTIONAL open type; an extensible set; a list of open types). The
 * alternative of the CHOICE of an open type is a pointer whenever its type can
 * contain the type with the open type again, and every decoder (BER, XER, OER,
 * UPER, APER, JER) allocates the value and stores it there; a type that holds
 * no open type stays embedded. The values are read from JER, written and read
 * again by every codec, then every prefix and every input with one bit flipped
 * must be refused or decoded without a fault (the test is built with the
 * address sanitizer on the CI machines).
 */

static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_JER, ATS_BASIC_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *json;
} cases[] = {
	/* two types in the open type of each other */
	{ &asn_DEF_E, "{\"id\":1,\"v\":true}" },
	{ &asn_DEF_E, "{\"id\":2,\"v\":{\"id\":3,\"v\":{\"id\":2,\"v\":{\"id\":1,\"v\":true}}}}" },
	{ &asn_DEF_E, "{\"id\":3,\"v\":{\"id\":3,\"v\":{\"id\":2,\"v\":{\"id\":3,\"v\":{\"id\":1,\"v\":false}}}}}" },
	{ &asn_DEF_F, "{\"id\":3,\"v\":{\"id\":2,\"v\":{\"id\":1,\"v\":false}}}" },
	/* a cycle of three types through two object sets */
	{ &asn_DEF_H1, "{\"id\":2,\"v\":{\"x\":{\"id\":2,\"v\":{\"id\":2,\"v\":{\"x\":{\"id\":1,\"v\":true}}}}}}" },
	{ &asn_DEF_H3, "{\"id\":2,\"v\":{\"id\":2,\"v\":{\"x\":{\"id\":1,\"v\":false}}}}" },
	/* through a CHOICE */
	{ &asn_DEF_K, "{\"id\":2,\"v\":{\"k\":{\"id\":2,\"v\":{\"id\":2,\"v\":{\"k\":{\"id\":1,\"v\":true}}}}}}" },
	{ &asn_DEF_K, "{\"id\":2,\"v\":{\"b\":true}}" },
	{ &asn_DEF_K2, "{\"id\":2,\"v\":{\"id\":2,\"v\":{\"b\":false}}}" },
	/* through SEQUENCE OF and SET OF */
	{ &asn_DEF_L1, "{\"id\":2,\"v\":[{\"id\":2,\"v\":{\"id\":2,\"v\":[{\"id\":1,\"v\":true}]}},"
	  "{\"id\":3,\"v\":[{\"id\":1,\"v\":false},{\"id\":2,\"v\":{\"id\":1,\"v\":true}}]}]}" },
	{ &asn_DEF_L1, "{\"id\":2,\"v\":[]}" },
	{ &asn_DEF_L2, "{\"id\":3,\"v\":[{\"id\":1,\"v\":true}]}" },
	/* OPTIONAL open types, an extensible set, an alias, a type of the object */
	{ &asn_DEF_O1, "{\"id\":3,\"v\":{\"id\":1,\"v\":true,\"z\":true}}" },
	{ &asn_DEF_O1, "{\"id\":2}" },
	{ &asn_DEF_O1, "{\"id\":2,\"v\":{\"id\":4,\"v\":{\"id\":2}}}" },
	{ &asn_DEF_O1, "{\"id\":5,\"v\":{\"o\":{\"id\":2,\"v\":{\"id\":3,\"v\":{\"id\":1,"
	  "\"v\":false,\"z\":true}},\"z\":false},\"n\":3}}" },
	{ &asn_DEF_O2, "{\"id\":5,\"v\":{\"o\":{\"id\":1,\"v\":true,\"z\":false},\"n\":9},\"z\":true}" },
	{ &asn_DEF_Al, "{\"id\":4,\"v\":{\"id\":2,\"v\":{\"id\":2}}}" },
	/* a list of open types in the type of the other */
	{ &asn_DEF_At1, "{\"type\":1,\"values\":[true,false]}" },
	{ &asn_DEF_At1, "{\"type\":2,\"values\":[{\"type\":3,\"values\":[{\"type\":4,\"values\":[1,2]}]},"
	  "{\"type\":1,\"values\":[true]}]}" },
	{ &asn_DEF_At2, "{\"type\":3,\"values\":[{\"type\":2,\"values\":[{\"type\":1,\"values\":[true]}]}]}" },
	/* a type that holds no open type stays embedded in the union */
	{ &asn_DEF_P1, "{\"id\":3,\"v\":{\"id\":2,\"v\":{\"a\":5,\"b\":true}}}" },
	{ &asn_DEF_P1, "{\"id\":2,\"v\":{\"a\":1,\"b\":false}}" },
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
	printf("check-1380: ok\n");
	return 0;
}
