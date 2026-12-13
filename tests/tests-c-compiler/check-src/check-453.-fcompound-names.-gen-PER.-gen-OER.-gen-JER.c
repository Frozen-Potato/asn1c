/*
 * Random filling with the inner constraints of X.680 51.8 (unions, EXCEPT,
 * nested, DEFAULT components): the values that it draws satisfy them and are
 * encoded and decoded by every codec to the same value. See
 * 453-inner-phase3-fill-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <U.h>
#include <X.h>
#include <D.h>
#include <NN.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
round_trips(const asn_TYPE_descriptor_t *td, const void *p) {
	enum asn_transfer_syntax ts[] = { ATS_DER, ATS_UNALIGNED_BASIC_PER,
		ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER, ATS_JER };
	unsigned i;
	for(i = 0; i < sizeof(ts) / sizeof(ts[0]); i++) {
		uint8_t buf[4096];
		asn_enc_rval_t er = asn_encode_to_buffer(0, ts[i], td, p, buf, sizeof(buf));
		void *out = NULL;
		asn_dec_rval_t dr;
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		dr = asn_decode(0, ts[i], td, &out, buf, (size_t)er.encoded);
		assert(dr.code == RC_OK);
		assert(chk(td, out) == 0);
		assert(td->op->compare_struct(td, p, out) == 0);
		ASN_STRUCT_FREE(*td, out);
	}
}

static void
fill_ok(const asn_TYPE_descriptor_t *td) {
	int i;
	for(i = 0; i < 25; i++) {
		void *p = NULL;
		assert(asn_random_fill(td, &p, 100) == 0);
		assert(p != NULL);
		assert(chk(td, p) == 0);
		round_trips(td, p);
		ASN_STRUCT_FREE(*td, p);
	}
}

int
main(void) {
	fill_ok(&asn_DEF_U);
	fill_ok(&asn_DEF_X);
	fill_ok(&asn_DEF_D);
	fill_ok(&asn_DEF_NN);
	printf("check-453 done\n");
	return 0;
}
