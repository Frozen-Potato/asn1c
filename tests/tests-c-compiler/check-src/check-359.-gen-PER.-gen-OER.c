/*
 * P { NULL }: NULL as the actual parameter of a parameter without a governor
 * is the type NULL (X.683 9.6; see 359-param-null-actual-OK.asn1). The
 * instance has an optional NULL member, present and absent, and a member of
 * P { INTEGER } next to it.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T.h>
#include <V.h>

static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st, int per) {
	uint8_t buf[512];
	void *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	size_t n;

	if(per) {
		er = uper_encode_to_buffer(td, 0, st, buf, sizeof(buf));
		assert(er.encoded > 0);
		n = (size_t)(er.encoded + 7) / 8;
		dr = uper_decode_complete(0, td, &back, buf, n);
	} else {
		er = der_encode_to_buffer(td, st, buf, sizeof(buf));
		assert(er.encoded > 0);
		n = (size_t)er.encoded;
		dr = ber_decode(0, td, &back, buf, n);
	}
	assert(dr.code == RC_OK);
	assert(asn_check_constraints(td, back, 0, 0) == 0);
	{
		uint8_t buf2[512];
		if(per) {
			er = uper_encode_to_buffer(td, 0, back, buf2, sizeof(buf2));
			assert((size_t)(er.encoded + 7) / 8 == n);
		} else {
			er = der_encode_to_buffer(td, back, buf2, sizeof(buf2));
			assert((size_t)er.encoded == n);
		}
		assert(memcmp(buf, buf2, n) == 0);
	}
	ASN_STRUCT_FREE(*td, back);
}

int
main(void) {
	int k, present = 0, absent = 0;

	for(k = 0; k < 200; k++) {
		T_t *t = 0;
		V_t *v = 0;
		assert(asn_random_fill(&asn_DEF_T, (void **)&t, 16) == 0);
		assert(asn_random_fill(&asn_DEF_V, (void **)&v, 16) == 0);
		if(t->x) present++; else absent++;
		roundtrip(&asn_DEF_T, t, 0);
		roundtrip(&asn_DEF_T, t, 1);
		roundtrip(&asn_DEF_V, v, 0);
		roundtrip(&asn_DEF_V, v, 1);
		ASN_STRUCT_FREE(asn_DEF_T, t);
		ASN_STRUCT_FREE(asn_DEF_V, v);
	}
	assert(present > 0 && absent > 0);
	return 0;
}
