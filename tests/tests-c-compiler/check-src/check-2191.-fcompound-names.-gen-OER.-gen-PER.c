/*
 * A SIZE lower bound above 9223372036854775807 is one no length reaches:
 * the PER encoders refuse every value, and asn_random_fill() makes none and
 * asks for no memory for one (KNOWN-ISSUES row 670).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Fix.h>
#include <Semi.h>
#include <Rng.h>
#include <Bits.h>
#include <Named.h>
#include <List.h>
#include <Ia5.h>
#include <Holder.h>
#include <Pick.h>

static void
refused(const asn_TYPE_descriptor_t *td, const void *st) {
	uint8_t out[16];
	asn_enc_rval_t er;

	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, st, out,
	                          sizeof(out));
	assert(er.encoded == -1);
	er = asn_encode_to_buffer(0, ATS_ALIGNED_BASIC_PER, td, st, out,
	                          sizeof(out));
	assert(er.encoded == -1);
}

/* A short value: the decoders take it, the constraint check does not */
static void
decode_short(const asn_TYPE_descriptor_t *td, const char *octets, size_t n) {
	static const enum asn_transfer_syntax rules[] = {
		ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER};
	size_t i;

	for(i = 0; i < 2; i++) {
		void *st = 0;
		asn_dec_rval_t rv =
			asn_decode(0, rules[i], td, &st, octets, n);
		assert(rv.code == RC_OK);
		assert(asn_check_constraints(td, st, 0, 0) == -1);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	static const asn_TYPE_descriptor_t *none[] = {
		&asn_DEF_Fix, &asn_DEF_Semi, &asn_DEF_Rng, &asn_DEF_Bits,
		&asn_DEF_Named, &asn_DEF_List, &asn_DEF_Ia5};
	static const size_t lengths[] = {0, 1, 100, 100000};
	uint8_t octets[2] = {0x80, 0x41};
	OCTET_STRING_t os;
	BIT_STRING_t bs;
	List_t list;
	size_t i, j;
	int made;

	memset(&os, 0, sizeof(os));
	os.buf = octets;
	os.size = 2;
	refused(&asn_DEF_Fix, &os);
	refused(&asn_DEF_Semi, &os);
	refused(&asn_DEF_Rng, &os);
	refused(&asn_DEF_Ia5, &os);
	os.size = 0;
	refused(&asn_DEF_Semi, &os);

	memset(&bs, 0, sizeof(bs));
	bs.buf = octets;
	bs.size = 1;
	refused(&asn_DEF_Bits, &bs);
	/* NamedBitList: no 0 bits are added up to such a bound */
	refused(&asn_DEF_Named, &bs);
	{
		void *st = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_DER, &asn_DEF_Named,
		                               &st, "\x03\x02\x07\x80", 4);
		assert(rv.code == RC_OK);
		assert(((BIT_STRING_t *)st)->size == 1);
		ASN_STRUCT_FREE(asn_DEF_Named, st);
	}

	memset(&list, 0, sizeof(list));
	refused(&asn_DEF_List, &list);

	decode_short(&asn_DEF_Fix, "\x02" "AA", 3);
	decode_short(&asn_DEF_Semi, "\x02" "AA", 3);
	decode_short(&asn_DEF_Bits, "\x08" "A", 2);
	decode_short(&asn_DEF_List, "\x02\xc0", 2);

	for(i = 0; i < sizeof(none) / sizeof(none[0]); i++) {
		for(j = 0; j < sizeof(lengths) / sizeof(lengths[0]); j++) {
			void *st = 0;
			assert(asn_random_fill(none[i], &st, lengths[j]) == -1);
			assert(!st);
		}
	}

	/* an OPTIONAL one is left out, another alternative is chosen */
	made = 0;
	for(i = 0; i < 100; i++) {
		Holder_t *h = 0;
		Pick_t *p = 0;
		if(!asn_random_fill(&asn_DEF_Holder, (void **)&h, 100)) {
			assert(!h->a);
			made++;
			ASN_STRUCT_FREE(asn_DEF_Holder, h);
		}
		if(!asn_random_fill(&asn_DEF_Pick, (void **)&p, 100)) {
			assert(p->present == Pick_PR_b);
			made++;
			ASN_STRUCT_FREE(asn_DEF_Pick, p);
		}
	}
	assert(made == 200);
	return 0;
}
