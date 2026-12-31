/*
 * Tag numbers of up to 62 bits (X.680 31.2.3, X.690 8.1.2.4.2,
 * X.696 8.7.2). The octets are worked out by hand: a number above 30 is
 * written after the first octet in groups of 7 bits, bit 8 set in all
 * but the last.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Pick.h>
#include <Nest.h>
#include <List.h>
#include <Bag.h>
#include <Seq.h>
#include <Tail.h>
#include <Set.h>
#include <Boxed.h>
#include <Parts.h>
#include <Frame.h>

#define T29M "\x81\xff\xff\xff\x7f"	/* 2^29-1 */
#define T29 "\x82\x80\x80\x80\x00"	/* 2^29 */
#define T30M "\x83\xff\xff\xff\x7f"	/* 2^30-1 */
#define T30 "\x84\x80\x80\x80\x00"	/* 2^30 */
#define T31 "\x88\x80\x80\x80\x00"	/* 2^31 */
#define T32 "\x90\x80\x80\x80\x00"	/* 2^32 */
#define T32P "\x90\x80\x80\x80\x01"	/* 2^32+1 */
#define T62MM "\xbf\xff\xff\xff\xff\xff\xff\xff\x7e"	/* 2^62-2 */
#define T62M "\xbf\xff\xff\xff\xff\xff\xff\xff\x7f"	/* 2^62-1 */

#define V(s) (s), sizeof(s) - 1

/* The octets, decoded and encoded again, are the same */
static void
same(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
     const char *octets, size_t size) {
	uint8_t out[256];
	void *st = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	rv = asn_decode(0, syntax, td, &st, octets, size);
	if(rv.code != RC_OK || rv.consumed != size) {
		fprintf(stderr, "%s: not decoded (%d)\n", td->name, rv.code);
		assert(!"decoded");
	}
	er = asn_encode_to_buffer(0, syntax, td, st, out, sizeof(out));
	if(er.encoded != (ssize_t)size || memcmp(out, octets, size)) {
		fprintf(stderr, "%s: encoded differently\n", td->name);
		assert(!"same");
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
refused(const asn_TYPE_descriptor_t *td, const char *octets, size_t size) {
	void *st = 0;
	asn_dec_rval_t rv = ber_decode(0, td, &st, octets, size);
	if(rv.code == RC_OK) {
		fprintf(stderr, "%s: not refused\n", td->name);
		assert(!"refused");
	}
	ASN_STRUCT_FREE(*td, st);
}

/* A CHOICE: the value of the alternative is the same in DER and OER */
static void
pick(Pick_PR present, const char *der, size_t der_size, const char *oer,
     size_t oer_size) {
	Pick_t *st = 0;
	asn_dec_rval_t rv =
		ber_decode(0, &asn_DEF_Pick, (void **)&st, der, der_size);
	assert(rv.code == RC_OK && st->present == present);
	ASN_STRUCT_FREE(asn_DEF_Pick, st);
	same(&asn_DEF_Pick, ATS_DER, der, der_size);
	same(&asn_DEF_Pick, ATS_CANONICAL_OER, oer, oer_size);
}

int
main() {
	assert(sizeof(ber_tlv_tag_t) == 8);

	pick(Pick_PR_a, V("\x9f" T29M "\x01\x05"), V("\xbf" T29M "\x01\x05"));
	pick(Pick_PR_b, V("\x9f" T29 "\x01\x05"), V("\xbf" T29 "\x01\x05"));
	pick(Pick_PR_c, V("\x9f" T30M "\x01\x05"), V("\xbf" T30M "\x01\x05"));
	pick(Pick_PR_d, V("\x9f" T30 "\x01\x05"), V("\xbf" T30 "\x01\x05"));
	pick(Pick_PR_e, V("\x5f" T32 "\x01\xff"), V("\x7f" T32 "\xff"));
	pick(Pick_PR_f, V("\xdf" T62M "\x01\x05"), V("\xff" T62M "\x01\x05"));

	/* explicit tags around an implicit one */
	same(&asn_DEF_Nest, ATS_DER,
	     V("\x7f" T32 "\x13"
	       "\xff" T62M "\x08"
	       "\x9f" T30 "\x01\x05"));
	same(&asn_DEF_Over, ATS_DER, V("\x9f" T30 "\x01\x05"));

	/* [PRIVATE 2^62-1] is a tag as any other: other ones are refused */
	same(&asn_DEF_List, ATS_DER,
	     V("\x30\x0c\xdf" T62M "\x01\x05"));
	refused(&asn_DEF_List, V("\x30\x03\x02\x01\x07"));
	refused(&asn_DEF_List, V("\x30\x0c\x9f" T62M "\x01\x05"));

	same(&asn_DEF_Bag, ATS_DER,
	     V("\x31\x08\x9f" T30 "\x01\x05"));

	same(&asn_DEF_Seq, ATS_DER, V("\x30\x00"));
	same(&asn_DEF_Seq, ATS_DER,
	     V("\x30\x17"
	       "\x9f" T32P "\x01\x01"
	       "\xdf" T62M "\x01\x02"
	       "\x81\x01\x03"));
	same(&asn_DEF_Seq, ATS_DER,
	     V("\x30\x0b\x81\x01\x03\x9f" T30 "\x01\x04"));
	/* unknown additions with large tags are skipped */
	{
		static const char ext[] = "\x30\x1b"
			"\x81\x01\x03"
			"\x5f" T62M "\x01\x02"
			"\x9f" T62M "\x01\x02";
		Seq_t *st = 0;
		asn_dec_rval_t rv = ber_decode(0, &asn_DEF_Seq, (void **)&st,
					       ext, sizeof(ext) - 1);
		assert(rv.code == RC_OK && rv.consumed == sizeof(ext) - 1);
		assert(st->b && *st->b == 3 && !st->a && !st->u);
		ASN_STRUCT_FREE(asn_DEF_Seq, st);
	}
	/* also [PRIVATE 2^62-1] where an untagged CHOICE may come */
	{
		static const char ext[] = "\x30\x0f"
			"\x81\x01\x03"
			"\xdf" T62M "\x01\x02";
		Tail_t *st = 0;
		asn_dec_rval_t rv = ber_decode(0, &asn_DEF_Tail, (void **)&st,
					       ext, sizeof(ext) - 1);
		assert(rv.code == RC_OK && rv.consumed == sizeof(ext) - 1);
		assert(st->b == 3 && !st->u);
		ASN_STRUCT_FREE(asn_DEF_Tail, st);
	}

	/* DER orders the components of a SET by their tags (X.690 10.3) */
	same(&asn_DEF_Set, ATS_DER,
	     V("\x31\x1a"
	       "\x80\x00"
	       "\x9f" T30 "\x01\xff"
	       "\x9f" T32 "\x01\x01"
	       "\x9f" T32P "\x01\x02"));
	/* the same in another order (BER) */
	{
		static const char ber[] = "\x31\x1a"
			"\x9f" T32P "\x01\x02"
			"\x9f" T32 "\x01\x01"
			"\x9f" T30 "\x01\xff"
			"\x80\x00";
		Set_t *st = 0;
		asn_dec_rval_t rv = ber_decode(0, &asn_DEF_Set, (void **)&st,
					       ber, sizeof(ber) - 1);
		assert(rv.code == RC_OK && st->a == 1 && st->b);
		ASN_STRUCT_FREE(asn_DEF_Set, st);
	}

	/* a tag on a dummy type is explicit (X.680 31.2.7) */
	same(&asn_DEF_Boxed, ATS_DER,
	     V("\x30\x0a\xbf" T31 "\x03\x02\x01\x05"));
	same(&asn_DEF_Parts, ATS_DER,
	     V("\x30\x15\xbf" T31 "\x03\x02\x01\x05"
	       "\x9f" T62MM "\x00"));

	/* a component with a tag around an open type: it is explicit */
	same(&asn_DEF_Frame, ATS_DER,
	     V("\x30\x1f"
	       "\x9f" T62MM "\x01\x01"
	       "\xbf" T62M "\x08"
	       "\x9f" T30 "\x01\x05"));
	same(&asn_DEF_Frame, ATS_DER,
	     V("\x30\x1f"
	       "\x9f" T62MM "\x01\x02"
	       "\xbf" T62M "\x08"
	       "\x9f" T32 "\x01\x05"));

	return 0;
}
