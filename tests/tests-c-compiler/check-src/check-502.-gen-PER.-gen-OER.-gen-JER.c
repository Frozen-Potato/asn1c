/*
 * Legal intersections of WITH COMPONENTS where values remain (X.680 49.7, 51.8).
 * See 502-wcomps-isect-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SOptDisjoint.h>
#include <SUnion.h>
#include <SMandOverlap.h>
#include <CExt.h>
#include <SExcept.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

int
main(void) {
	SOptDisjoint_t sd;
	SUnion_t su;
	SMandOverlap_t sm;
	CExt_t ce;
	SExcept_t sx;
	asn_int_t val = 2;
	uint8_t buf[128];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	SOptDisjoint_t *sd_dec = NULL;

	/* SOptDisjoint: accepts without a, refuses with a */
	memset(&sd, 0, sizeof(sd));
	assert(chk(&asn_DEF_SOptDisjoint, &sd) == 0);
	sd.a = &val;
	assert(chk(&asn_DEF_SOptDisjoint, &sd) != 0);

	/* SUnion: accepts without a, refuses with a */
	memset(&su, 0, sizeof(su));
	assert(chk(&asn_DEF_SUnion, &su) == 0);
	su.a = &val;
	assert(chk(&asn_DEF_SUnion, &su) != 0);

	/* SMandOverlap: accepts 3..5, refuses 1 or 7 */
	memset(&sm, 0, sizeof(sm));
	sm.a = 4;
	assert(chk(&asn_DEF_SMandOverlap, &sm) == 0);
	sm.a = 1;
	assert(chk(&asn_DEF_SMandOverlap, &sm) != 0);
	sm.a = 7;
	assert(chk(&asn_DEF_SMandOverlap, &sm) != 0);

	/* CExt: refuses x and y */
	memset(&ce, 0, sizeof(ce));
	ce.present = CExt_PR_x;
	ce.choice.x = 1;
	assert(chk(&asn_DEF_CExt, &ce) != 0);
	ce.present = CExt_PR_y;
	ce.choice.y = 1;
	assert(chk(&asn_DEF_CExt, &ce) != 0);

	/* SExcept: accepts 6..10, refuses 1..5 */
	memset(&sx, 0, sizeof(sx));
	sx.a = 7;
	assert(chk(&asn_DEF_SExcept, &sx) == 0);
	sx.a = 3;
	assert(chk(&asn_DEF_SExcept, &sx) != 0);

	/* UPER round-trip on SOptDisjoint without a */
	memset(&sd, 0, sizeof(sd));
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER,
		&asn_DEF_SOptDisjoint, &sd, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, ATS_UNALIGNED_BASIC_PER,
		&asn_DEF_SOptDisjoint, (void **)&sd_dec, buf, er.encoded);
	assert(dr.code == RC_OK);
	assert(sd_dec->a == NULL);
	ASN_STRUCT_FREE(asn_DEF_SOptDisjoint, sd_dec);

	return 0;
}
