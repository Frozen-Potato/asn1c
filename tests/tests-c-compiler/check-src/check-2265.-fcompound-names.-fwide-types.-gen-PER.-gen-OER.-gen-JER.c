#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Holder.h>

static int
valid(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(td, st, err, &len) == 0;
}

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
	ATS_BASIC_OER, ATS_BASIC_XER, ATS_JER
};

static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;

	assert(valid(td, st));
	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		uint8_t buf[512];
		void *back = 0;
		asn_enc_rval_t er;
		asn_dec_rval_t rv;

		er = asn_encode_to_buffer(0, syntax[i], td, st, buf,
		                          sizeof(buf));
		assert(er.encoded > 0 && er.encoded < (ssize_t)sizeof(buf));
		rv = asn_decode(0, syntax[i], td, &back, buf, er.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		assert(valid(td, back));
		ASN_STRUCT_FREE(*td, back);
	}
}

/* A value whose identifier no row has: the encoding, which the encoder
 * makes of the alternative given, is not decoded */
static void
no_row(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;

	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		uint8_t buf[512];
		void *back = 0;
		asn_enc_rval_t er;
		asn_dec_rval_t rv;

		er = asn_encode_to_buffer(0, syntax[i], td, st, buf,
		                          sizeof(buf));
		if(er.encoded < 0) continue;
		assert(er.encoded < (ssize_t)sizeof(buf));
		rv = asn_decode(0, syntax[i], td, &back, buf, er.encoded);
		if(rv.code == RC_OK) {
			printf("%s syntax %d: decoded\n", td->name,
			       (int)syntax[i]);
			assert(!"no row");
		}
		ASN_STRUCT_FREE(*td, back);
		back = 0;
	}
}

/* Octets worked by hand */
static void
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax s,
       const void *data, size_t size, int good) {
	void *back = 0;
	asn_dec_rval_t rv = asn_decode(0, s, td, &back, data, size);
	if((rv.code == RC_OK) != good) {
		printf("%s syntax %d: code %d\n", td->name, (int)s, (int)rv.code);
		assert(!"decode");
	}
	ASN_STRUCT_FREE(*td, back);
}
#define TEXT(s) s, sizeof(s) - 1

int
main(void) {
	Holder_t h;

	memset(&h, 0, sizeof(h));
	h.a = 1;
	h.x.present = Holder__x_PR_BOOLEAN;
	h.x.choice.BOOLEAN = 1;
	round_trip(&asn_DEF_Holder, &h);
	h.a = 3;
	h.x.present = Holder__x_PR_NULL;
	round_trip(&asn_DEF_Holder, &h);
	h.a = 2;
	no_row(&asn_DEF_Holder, &h);
	h.a = 0;	/* what the row beyond the type must not become */
	no_row(&asn_DEF_Holder, &h);

	/* UPER: a (0..5) in 3 bits, the open type in 8 + 8 */
	decode(&asn_DEF_Holder, ATS_UNALIGNED_BASIC_PER, TEXT("\x20\x30\x00"), 1);
	decode(&asn_DEF_Holder, ATS_UNALIGNED_BASIC_PER, TEXT("\x40\x30\x00"), 0);
	decode(&asn_DEF_Holder, ATS_UNALIGNED_BASIC_PER, TEXT("\x00\x30\x00"), 0);
	printf("2265: OK\n");
	return 0;
}
