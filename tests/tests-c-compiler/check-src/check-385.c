/*
 * A type used inside a parameterized type that is not parameterized itself
 * (an ENUMERATED E named with capital letters, a class field type CL.&id, a
 * BOOLEAN) is used as before: the instances encode and decode, the DEFAULT
 * that names the parameter n is the actual parameter b. See
 * 385-param-no-spurious-warning-OK.asn1 and check-param-warning.sh.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <QI.h>
#include <PI.h>

int
main(void) {
	QI_t *q = 0;
	PI_t *p = 0;
	asn_dec_rval_t rv;
	uint8_t out[32];
	asn_enc_rval_t er;

	/* every member of QI is a default but p */
	rv = asn_decode(0, ATS_DER, &asn_DEF_QI, (void **)&q,
			"\x30\x03\x82\x01\xff", 5);
	assert(rv.code == RC_OK && q);
	assert(q->z && *q->z == 1);
	assert(q->e && *q->e == E_b);
	assert(q->p);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_QI, q, out, sizeof(out));
	assert(er.encoded == 5 && !memcmp(out, "\x30\x03\x82\x01\xff", 5));
	*q->e = E_c;
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_QI, q, out, sizeof(out));
	assert(er.encoded == 8 && !memcmp(out, "\x30\x06\x81\x01\x02\x82\x01\xff", 8));
	ASN_STRUCT_FREE(asn_DEF_QI, q);

	rv = asn_decode(0, ATS_DER, &asn_DEF_PI, (void **)&p,
			"\x30\x09\x80\x01\x07\x81\x01\x05\x82\x01\x00", 11);
	assert(rv.code == RC_OK && p);
	assert(p->x == 7 && p->y == 5 && !p->p);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_PI, p, out, sizeof(out));
	assert(er.encoded == 11);
	assert(!memcmp(out, "\x30\x09\x80\x01\x07\x81\x01\x05\x82\x01\x00", 11));
	ASN_STRUCT_FREE(asn_DEF_PI, p);
	return 0;
}
