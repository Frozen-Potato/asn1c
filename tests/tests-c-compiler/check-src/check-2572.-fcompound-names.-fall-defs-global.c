/*
 * 2572: an object set whose inline types no open type holds: the table has
 * no entry naming a descriptor which is not defined, with and without
 * -fall-defs-global.
 */
#undef NDEBUG
#include <assert.h>

#include <A.h>
#include <B.h>

static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st) {
	uint8_t buf[256];
	void *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	er = der_encode_to_buffer(td, st, buf, sizeof(buf));
	assert(er.encoded > 0);
	rv = ber_decode(0, td, &back, buf, er.encoded);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, back);
}

int
main(void) {
	A_t a = {0};
	B_t b = {0};
	long id;

	for(id = 0; id < 7; id++) {
		a.id = id;
		a.id2 = 1;
		assert(asn_check_constraints(&asn_DEF_A, &a, 0, 0)
		       == (id >= 1 && id <= 5 ? 0 : -1));
	}
	a.id = 3;
	round_trip(&asn_DEF_A, &a);

	b.id = 2;
	b.v.present = B__v_PR_SEQUENCE_z_INTEGER_;
	b.v.choice.SEQUENCE_z_INTEGER_.z = 9;
	assert(asn_check_constraints(&asn_DEF_B, &b, 0, 0) == 0);
	round_trip(&asn_DEF_B, &b);
	return 0;
}
