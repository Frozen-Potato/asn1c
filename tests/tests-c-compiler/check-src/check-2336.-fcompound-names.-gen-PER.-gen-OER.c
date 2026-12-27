#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>

/*
 * in decodes, all of it, its XER holds "value", and it encodes to the same
 * octets.
 */
static void
check(const asn_TYPE_descriptor_t *td, const uint8_t *in, size_t len,
      const char *value) {
	void *v = 0;
	uint8_t buf[64];
	char xer[512];
	asn_enc_rval_t er;
	asn_dec_rval_t rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, td, &v,
				       in, len);
	assert(rv.code == RC_OK && rv.consumed == len);
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, v,
				  buf, sizeof(buf));
	assert(er.encoded == (ssize_t)len && !memcmp(buf, in, len));
	er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, v,
				  xer, sizeof(xer) - 1);
	assert(er.encoded > 0 && er.encoded < (ssize_t)sizeof(xer));
	xer[er.encoded] = 0;
	if(!strstr(xer, value)) {
		fprintf(stderr, "%s: %s not in %s\n", td->name, value, xer);
		assert(!"value");
	}
	ASN_STRUCT_FREE(*td, v);
}

#define	O(...)	(const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__})

int
main(void) {
	/* ID ::= INTEGER (0..7), TYPE ::= BOOLEAN */
	check(&asn_DEF_T1, O(1, 1, 1, 0xA0), ">5<");
	check(&asn_DEF_T1, O(1, 2, 1, 0x80), "<true/>");
	/* FLAG ::= INTEGER (0..3) */
	check(&asn_DEF_T2, O(1, 1, 1, 0xA0), ">5<");
	check(&asn_DEF_T2, O(1, 2, 1, 0x80), ">2<");
	check(&asn_DEF_T2, O(1, 4, 1, 0xC0), ">3<");
	check(&asn_DEF_T3, O(1, 1, 1, 0xA0), ">5<");
	check(&asn_DEF_T4, O(1, 1, 1, 0xB0), "<a>5</a><b><true/></b>");
	/* Wide ::= INTEGER (0..100), of the module of the set */
	check(&asn_DEF_T5, O(1, 1, 1, 0xC8), ">100<");
	check(&asn_DEF_T6, O(1, 1, 1, 0x80), "<true/>");
	return 0;
}
