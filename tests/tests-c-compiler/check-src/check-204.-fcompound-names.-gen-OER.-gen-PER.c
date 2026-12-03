/*
 * A SEQUENCE { ... } with no component still has the extension bit in APER,
 * UPER (X.691 19.1) and OER (X.696 16.2.2: a preamble octet); see
 * 204-seq-empty-ext-OK.asn1. The exact bytes are checked in both directions,
 * and so is the decoding of a value from a later version that has an
 * extension addition in the inline SEQUENCE: the unknown addition is skipped.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <E.h>
#include <E2.h>
#include <S.h>
#include <W.h>

enum codec { C_APER, C_UPER, C_OER };

static asn_enc_rval_t
enc(enum codec c, const asn_TYPE_descriptor_t *td, const void *p,
    uint8_t *buf, size_t size) {
	switch(c) {
	case C_APER:
		return aper_encode_to_buffer(td, 0, p, buf, size);
	case C_UPER:
		return uper_encode_to_buffer(td, 0, p, buf, size);
	default:
		return oer_encode_to_buffer(td, 0, p, buf, size);
	}
}

static asn_dec_rval_t
dec(enum codec c, const asn_TYPE_descriptor_t *td, void **p,
    const uint8_t *buf, size_t size) {
	switch(c) {
	case C_APER:
		return aper_decode(0, td, p, buf, size, 0, 0);
	case C_UPER:
		return uper_decode(0, td, p, buf, size, 0, 0);
	default:
		return oer_decode(0, td, p, buf, size);
	}
}

/* The value encodes to exactly want[], and want[] decodes (all of it). */
static void
check_bytes(enum codec c, const asn_TYPE_descriptor_t *td, const void *value,
            const uint8_t *want, size_t want_size) {
	uint8_t buf[32];
	asn_enc_rval_t er = enc(c, td, value, buf, sizeof(buf));
	void *back = 0;
	asn_dec_rval_t dr;

	assert(er.encoded >= 0);
	/* PER counts bits, OER counts octets */
	if(c == C_OER) {
		assert((size_t)er.encoded == want_size);
	} else {
		assert((size_t)er.encoded > 8 * (want_size - 1));
		assert((size_t)er.encoded <= 8 * want_size);
	}
	assert(memcmp(buf, want, want_size) == 0);

	dr = dec(c, td, &back, want, want_size);
	assert(dr.code == RC_OK);
	assert(back != 0);
	ASN_STRUCT_FREE(*td, back);
}

static void
check_all(const asn_TYPE_descriptor_t *td, const void *value,
          const uint8_t *aper, size_t aper_size,
          const uint8_t *uper, size_t uper_size,
          const uint8_t *oer, size_t oer_size) {
	check_bytes(C_APER, td, value, aper, aper_size);
	check_bytes(C_UPER, td, value, uper, uper_size);
	check_bytes(C_OER, td, value, oer, oer_size);
}

int main(void) {
	static const uint8_t e_bytes[] = { 0x00 };
	static const uint8_t s_true_per[] = { 0x40 };
	static const uint8_t s_false_per[] = { 0x00 };
	static const uint8_t s_true_oer[] = { 0x00, 0xff };
	static const uint8_t s_false_oer[] = { 0x00, 0x00 };
	/* from a later version: e has an addition x BOOLEAN TRUE, a is TRUE */
	static const uint8_t w_aper[] = { 0x80, 0x80, 0x01, 0x80, 0x80 };
	static const uint8_t w_uper[] = { 0x80, 0x80, 0xc0, 0x40 };
	static const uint8_t w_oer[] = { 0x80, 0x02, 0x07, 0x80, 0x01, 0xff, 0xff };
	E_t e;
	E2_t e2;
	S_t s;
	enum codec c;
	const uint8_t *later[3];
	size_t later_size[3];
	static const size_t later_consumed[3] = { 33, 26, 7 };

	memset(&e, 0, sizeof(e));
	memset(&e2, 0, sizeof(e2));
	memset(&s, 0, sizeof(s));

	/* the PDU itself: one 0 bit (PER, padded to one octet), one octet in OER */
	check_all(&asn_DEF_E, &e, e_bytes, 1, e_bytes, 1, e_bytes, 1);
	check_all(&asn_DEF_E2, &e2, e_bytes, 1, e_bytes, 1, e_bytes, 1);

	/* the inline one, then a BOOLEAN: the 0 extension bit comes first */
	s.a = 1;
	check_all(&asn_DEF_S, &s, s_true_per, 1, s_true_per, 1, s_true_oer, 2);
	s.a = 0;
	check_all(&asn_DEF_S, &s, s_false_per, 1, s_false_per, 1, s_false_oer, 2);

	/* an unknown addition in the inline SEQUENCE is skipped; a is read */
	later[C_APER] = w_aper;
	later_size[C_APER] = sizeof(w_aper);
	later[C_UPER] = w_uper;
	later_size[C_UPER] = sizeof(w_uper);
	later[C_OER] = w_oer;
	later_size[C_OER] = sizeof(w_oer);
	for(c = C_APER; c <= C_OER; c++) {
		S_t *got = 0;
		asn_dec_rval_t dr = dec(c, &asn_DEF_S, (void **)&got, later[c],
		                        later_size[c]);
		assert(dr.code == RC_OK);
		assert(got != 0);
		assert(got->a);
		/* PER reports bits (the last BOOLEAN ends the value), OER octets */
		assert(dr.consumed == later_consumed[c]);
		ASN_STRUCT_FREE(asn_DEF_S, got);
	}

	return 0;
}
