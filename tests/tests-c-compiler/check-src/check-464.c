/*
 * Built-in string and time types as parameter governors (Row 326).
 * See 464-param-gov-builtin-OK.asn1.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <I1.h>
#include <I2.h>
#include <I9.h>
#include <I10.h>

int
main(void) {
	I1_t v1;
	I2_t v2;
	I9_t v9;
	I10_t v10;
	uint8_t buf[64];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	I1_t *d1 = NULL;
	char errbuf[128];
	size_t errlen = sizeof(errbuf);

	memset(&v1, 0, sizeof(v1));
	memset(&v2, 0, sizeof(v2));
	memset(&v9, 0, sizeof(v9));
	memset(&v10, 0, sizeof(v10));

	assert(asn_check_constraints(&asn_DEF_I1, &v1, errbuf, &errlen) == 0);
	errlen = sizeof(errbuf);
	assert(asn_check_constraints(&asn_DEF_I2, &v2, errbuf, &errlen) == 0);
	errlen = sizeof(errbuf);
	assert(asn_check_constraints(&asn_DEF_I9, &v9, errbuf, &errlen) == 0);
	errlen = sizeof(errbuf);
	assert(asn_check_constraints(&asn_DEF_I10, &v10, errbuf, &errlen) == 0);

	er = der_encode_to_buffer(&asn_DEF_I1, &v1, buf, sizeof(buf));
	assert(er.encoded > 0);
	rv = ber_decode(NULL, &asn_DEF_I1, (void **)&d1, buf, (size_t)er.encoded);
	assert(rv.code == RC_OK);
	assert(d1 != NULL);
	ASN_STRUCT_FREE(asn_DEF_I1, d1);

	return 0;
}
