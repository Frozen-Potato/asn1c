/*
 * Two types of the objects of a set which differ only in white space are one
 * alternative of the open type. The octets are made by hand (X.690, X.691,
 * X.696).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <S.h>

static const uint8_t der[] = { 0x30, 0x0a, 0x80, 0x01, 0x00, 0xa1, 0x05,
							   0x30, 0x03, 0x80, 0x01, 0x04 };
static const uint8_t per[] = { 0x01, 0x00, 0x01, 0x40 };
static const uint8_t oer[] = { 0x01, 0x00, 0x02, 0x00, 0x04 };

static void
check(int id, enum asn_transfer_syntax syntax, const uint8_t *tmpl,
	  size_t size, size_t id_at) {
	uint8_t want[32], buf[32];
	S_t s, *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	memcpy(want, tmpl, size);
	want[id_at] = id;
	memset(&s, 0, sizeof(s));
	s.id = id;
	s.v.present = S__v_PR_SEQUENCE_m_INTEGER_0_5_n_BOOLEAN_OPTIONAL_;
	s.v.choice.SEQUENCE_m_INTEGER_0_5_n_BOOLEAN_OPTIONAL_.m = 4;
	assert(asn_check_constraints(&asn_DEF_S, &s, 0, 0) == 0);
	er = asn_encode_to_buffer(0, syntax, &asn_DEF_S, &s, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)size);
	assert(!memcmp(buf, want, size));
	rv = asn_decode(0, syntax, &asn_DEF_S, (void **)&back, buf, size);
	assert(rv.code == RC_OK && rv.consumed == size);
	assert(back->id == id && back->v.present == s.v.present);
	assert(back->v.choice.SEQUENCE_m_INTEGER_0_5_n_BOOLEAN_OPTIONAL_.m == 4);
	ASN_STRUCT_FREE(asn_DEF_S, back);
}

int
main(void) {
	int id;

	for(id = 1; id <= 2; id++) {
		check(id, ATS_DER, der, sizeof(der), 4);
		check(id, ATS_UNALIGNED_BASIC_PER, per, sizeof(per), 1);
		check(id, ATS_ALIGNED_BASIC_PER, per, sizeof(per), 1);
		check(id, ATS_BASIC_OER, oer, sizeof(oer), 1);
	}
	return 0;
}
