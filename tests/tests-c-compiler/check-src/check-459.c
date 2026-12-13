/*
 * A value reference given as the actual parameter of a parameter with a
 * governor (G ::= F { lim }) is a value: the constraint (0..l), (l..10) and
 * the DEFAULT l are those of lim, whichever type or module it is of. See
 * 459-param-value-ref-no-warning-OK.asn1 and check-param-warning.sh.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <AR.h>
#include <AI.h>
#include <AB.h>
#include <AO.h>
#include <AM.h>
#include <AQ.h>
#include <AS.h>

static int
check(asn_TYPE_descriptor_t *td, const void *sptr) {
	char errbuf[128];
	size_t len = sizeof(errbuf);
	return asn_check_constraints(td, sptr, errbuf, &len);
}

int
main(void) {
	AI_t i = 0;
	AM_t m = 0;
	AR_t r = 0;
	AS_t s;
	AQ_t q;
	AB_t *b = 0;
	AO_t *o = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	uint8_t out[32];

	/* limi = 5: INTEGER (0..5) */
	i = 5;
	assert(check(&asn_DEF_AI, &i) == 0);
	i = 6;
	assert(check(&asn_DEF_AI, &i) != 0);
	i = -1;
	assert(check(&asn_DEF_AI, &i) != 0);

	/* impv = 9, imported: INTEGER (0..9) */
	m = 9;
	assert(check(&asn_DEF_AM, &m) == 0);
	m = 10;
	assert(check(&asn_DEF_AM, &m) != 0);

	/* limr = 5.5: REAL (5.5..10) */
	r = 5.5;
	assert(check(&asn_DEF_AR, &r) == 0);
	r = 5.0;
	assert(check(&asn_DEF_AR, &r) != 0);
	r = 10.5;
	assert(check(&asn_DEF_AR, &r) != 0);


	/* two instances in one SEQUENCE */
	s.z = 5;
	s.y = 6.0;
	assert(check(&asn_DEF_AS, &s) == 0);
	s.z = 6;
	assert(check(&asn_DEF_AS, &s) != 0);
	

	/* the value reference passed through a second parameterized type */
	q.f = 5;
	q.g = 5.5;
	assert(check(&asn_DEF_AQ, &q) == 0);
	q.f = 6;
	assert(check(&asn_DEF_AQ, &q) != 0);
	

	/* DEFAULT limb (TRUE) and DEFAULT limo ({ 1 2 3 }) are omitted by DER */
	rv = asn_decode(0, ATS_DER, &asn_DEF_AB, (void **)&b, "\x30\x00", 2);
	assert(rv.code == RC_OK && b && b->x && *b->x);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_AB, b, out, sizeof(out));
	assert(er.encoded == 2 && !memcmp(out, "\x30\x00", 2));
	*b->x = 0;
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_AB, b, out, sizeof(out));
	assert(er.encoded == 5 && !memcmp(out, "\x30\x03\x80\x01\x00", 5));
	ASN_STRUCT_FREE(asn_DEF_AB, b);

	rv = asn_decode(0, ATS_DER, &asn_DEF_AO, (void **)&o, "\x30\x00", 2);
	assert(rv.code == RC_OK && o && o->x);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_AO, o, out, sizeof(out));
	assert(er.encoded == 2 && !memcmp(out, "\x30\x00", 2));
	ASN_STRUCT_FREE(asn_DEF_AO, o);
	return 0;
}
