/*
 * A tag number given by a value reference (X.680 31.2.1, 31.2.3) is the
 * number: the octets are worked out by hand (X.690 8.1.2).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Pick.h>
#include <Nest.h>
#include <List.h>
#include <P1.h>
#include <P2.h>
#include <Q1.h>
#include <R.h>
#include <Comp.h>
#include <Frames.h>

#define V(s) (s), sizeof(s) - 1

static void
same(const asn_TYPE_descriptor_t *td, const char *der, size_t size) {
	uint8_t out[128];
	void *st = 0;
	asn_dec_rval_t rv = ber_decode(0, td, &st, der, size);
	asn_enc_rval_t er;

	if(rv.code != RC_OK || rv.consumed != size) {
		fprintf(stderr, "%s: not decoded\n", td->name);
		assert(!"decoded");
	}
	er = der_encode_to_buffer(td, st, out, sizeof(out));
	if(er.encoded != (ssize_t)size || memcmp(out, der, size)) {
		fprintf(stderr, "%s: encoded differently\n", td->name);
		assert(!"same");
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main() {
	same(&asn_DEF_Pick, V("\x83\x01\x01"));
	same(&asn_DEF_Pick, V("\x49\x01\x01"));
	same(&asn_DEF_Pick, V("\xc4\x01\x01"));
	same(&asn_DEF_Pick, V("\x8b\x01\x01"));
	same(&asn_DEF_Pick, V("\x8c\x01\x01"));
	same(&asn_DEF_Pick, V("\x85\x01\x01"));
	same(&asn_DEF_Pick, V("\x91\x01\x01"));
	same(&asn_DEF_Pick, V("\x87\x01\x01"));
	same(&asn_DEF_Pick, V("\x9f\x90\x80\x80\x80\x00\x01\x01"));
	same(&asn_DEF_Nest, V("\x63\x05\xe4\x03\x85\x01\x01"));
	same(&asn_DEF_List, V("\x30\x03\x85\x01\x01"));
	same(&asn_DEF_P1, V("\x30\x03\x83\x01\x01"));
	same(&asn_DEF_P2, V("\x30\x03\x84\x01\x01"));
	same(&asn_DEF_Q1,
	     V("\x30\x0a\x30\x03\x85\x01\x01\x30\x03\x85\x01\x02"));
	same(&asn_DEF_R, V("\x30\x03\x89\x01\x01"));
	same(&asn_DEF_Comp, V("\x30\x06\x83\x01\x01\x84\x01\x02"));
	/* the settings of the objects: id [3], value [4] EXPLICIT */
	same(&asn_DEF_Frames, V("\x30\x08\x83\x01\x02\xa4\x03\x84\x01\x07"));
	same(&asn_DEF_Frames,
	     V("\x30\x0a\x83\x01\x03\xa4\x05\x30\x03\x85\x01\x07"));
	same(&asn_DEF_Frames, V("\x30\x08\x83\x01\x04\xa4\x03\x85\x01\x07"));
	same(&asn_DEF_Frames,
	     V("\x30\x0a\x83\x01\x05\xa4\x05\x30\x03\x89\x01\x07"));
	/* DEFAULT [n9] INTEGER */
	same(&asn_DEF_Frames, V("\x30\x08\x83\x01\x01\xa4\x03\x89\x01\x07"));
	return 0;
}
