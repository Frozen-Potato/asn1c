/*
 * Two modules with a parameterized type of one name, both instantiated
 * (see 363-param-instance-modules-OK.asn1): the instances are named with their
 * module, MA363_Flag_P0_t and MB363_Flag_P0_t, in two files of two names; both
 * types are generated and encode.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <UA.h>
#include <UB.h>
#include <MA363_Flag.h>
#include <MB363_Flag.h>

int
main(void) {
	UA_t *a = 0;
	UB_t *b = 0;
	MA363_Flag_P0_t *fa;
	MB363_Flag_P0_t *fb;
	uint8_t buf[256];
	asn_enc_rval_t er;
	void *back = 0;
	asn_dec_rval_t dr;

	assert(asn_random_fill(&asn_DEF_UA, (void **)&a, 16) == 0);
	assert(asn_random_fill(&asn_DEF_UB, (void **)&b, 16) == 0);
	fa = a;		/* UA_t is MA363_Flag_P0_t */
	fb = b;
	assert(fa->f >= 0 && fa->f <= 99);
	assert(fb->h.buf != 0);

	er = der_encode_to_buffer(&asn_DEF_UA, a, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = ber_decode(0, &asn_DEF_UA, &back, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(((UA_t *)back)->f == a->f && !((UA_t *)back)->g == !a->g);
	ASN_STRUCT_FREE(asn_DEF_UA, back);
	back = 0;

	er = der_encode_to_buffer(&asn_DEF_UB, b, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = ber_decode(0, &asn_DEF_UB, &back, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(((UB_t *)back)->h.size == b->h.size);
	ASN_STRUCT_FREE(asn_DEF_UB, back);

	ASN_STRUCT_FREE(asn_DEF_UA, a);
	ASN_STRUCT_FREE(asn_DEF_UB, b);
	return 0;
}
