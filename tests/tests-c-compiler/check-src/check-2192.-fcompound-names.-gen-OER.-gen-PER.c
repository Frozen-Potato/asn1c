/*
 * A SIZE root that no length reaches, with an extension marker: every value
 * is outside the root, the extension bit is 1 and the length has no bounds
 * (X.691 16.6, 17.3, 20.4; KNOWN-ISSUES row 670).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Semi.h>
#include <Rng.h>
#include <Bits.h>
#include <List.h>
#include <Fix.h>

static void
check(const asn_TYPE_descriptor_t *td, const void *st,
      enum asn_transfer_syntax rules, const char *want, int want_len) {
	uint8_t out[16];
	void *back = 0;
	uint8_t again[16];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	er = asn_encode_to_buffer(0, rules, td, st, out, sizeof(out));
	if(er.encoded != want_len || memcmp(out, want, want_len)) {
		fprintf(stderr, "%s, syntax %d: %zd %02x %02x\n", td->name,
		        (int)rules, er.encoded, out[0], out[1]);
		assert(!"encoding");
	}
	rv = asn_decode(0, rules, td, &back, out, want_len);
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, rules, td, back, again, sizeof(again));
	assert(er.encoded == want_len && !memcmp(again, want, want_len));
	ASN_STRUCT_FREE(*td, back);
}

int
main(void) {
	static const asn_TYPE_descriptor_t *types[] = {
		&asn_DEF_Semi, &asn_DEF_Rng, &asn_DEF_Bits, &asn_DEF_List,
		&asn_DEF_Fix};
	uint8_t octets[2] = {0x41, 0x41};
	OCTET_STRING_t os;
	BIT_STRING_t bs;
	List_t list;
	BOOLEAN_t yes = 1;
	size_t i;
	int n;

	memset(&os, 0, sizeof(os));
	os.buf = octets;
	os.size = 2;
	check(&asn_DEF_Semi, &os, ATS_UNALIGNED_BASIC_PER, "\x81\x20\xa0\x80", 4);
	check(&asn_DEF_Semi, &os, ATS_ALIGNED_BASIC_PER, "\x80\x02" "AA", 4);
	check(&asn_DEF_Rng, &os, ATS_UNALIGNED_BASIC_PER, "\x81\x20\xa0\x80", 4);
	check(&asn_DEF_Rng, &os, ATS_ALIGNED_BASIC_PER, "\x80\x02" "AA", 4);

	memset(&bs, 0, sizeof(bs));
	bs.buf = octets;
	bs.size = 1;
	check(&asn_DEF_Bits, &bs, ATS_UNALIGNED_BASIC_PER, "\x84\x20\x80", 3);
	check(&asn_DEF_Bits, &bs, ATS_ALIGNED_BASIC_PER, "\x80\x08" "A", 3);

	memset(&list, 0, sizeof(list));
	ASN_SEQUENCE_ADD(&list.list, &yes);
	check(&asn_DEF_List, &list, ATS_UNALIGNED_BASIC_PER, "\x80\xc0", 2);
	check(&asn_DEF_List, &list, ATS_ALIGNED_BASIC_PER, "\x80\x01\x80", 3);
	check(&asn_DEF_Fix, &list, ATS_UNALIGNED_BASIC_PER, "\x80\xc0", 2);
	free(list.list.array);

	/* values of an extension are filled, of a length that memory holds */
	for(i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
		for(n = 0; n < 100; n++) {
			void *st = 0;
			assert(!asn_random_fill(types[i], &st, 100));
			assert(!asn_check_constraints(types[i], st, 0, 0));
			ASN_STRUCT_FREE(*types[i], st);
		}
	}
	return 0;
}
