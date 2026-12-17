#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <P.h>

/*
 * The setting of &Type ends where the type ends, with no literal after it:
 * the XER value of each id decodes as that type and encodes to DER.
 */
static void
check(const char *xer, const uint8_t *der, size_t der_size) {
	P_t *st = 0;
	uint8_t buf[64];
	asn_dec_rval_t dr;
	asn_enc_rval_t er;

	fprintf(stderr, "%s\n", xer);
	dr = asn_decode(0, ATS_BASIC_XER, &asn_DEF_P, (void **)&st, xer,
			strlen(xer));
	assert(dr.code == RC_OK);
	assert(asn_check_constraints(&asn_DEF_P, st, 0, 0) == 0);
	er = der_encode_to_buffer(&asn_DEF_P, st, buf, sizeof(buf));
	assert(er.encoded >= 0);
	assert((size_t)er.encoded == der_size);
	assert(memcmp(buf, der, der_size) == 0);
	ASN_STRUCT_FREE(asn_DEF_P, st);
}

int
main() {
	/* [0] id, [1] EXPLICIT open type (X.680 31.2.7): INTEGER 5 */
	static const uint8_t v1[] = { 0x30, 0x08, 0x80, 0x01, 0x01,
		0xa1, 0x03, 0x02, 0x01, 0x05 };
	/* id -2: SEQUENCE OF BOOLEAN { TRUE } */
	static const uint8_t v2[] = { 0x30, 0x0a, 0x80, 0x01, 0xfe,
		0xa1, 0x05, 0x30, 0x03, 0x01, 0x01, 0xff };
	/* id 3: OCTET STRING '41'H */
	static const uint8_t v3[] = { 0x30, 0x08, 0x80, 0x01, 0x03,
		0xa1, 0x03, 0x04, 0x01, 0x41 };

	check("<P><id>1</id><v><INTEGER>5</INTEGER></v></P>", v1, sizeof(v1));
	check("<P><id>-2</id><v><SEQUENCE_OF><true/></SEQUENCE_OF></v></P>",
	      v2, sizeof(v2));
	check("<P><id>3</id><v><OCTET_STRING>41</OCTET_STRING></v></P>",
	      v3, sizeof(v3));

	return 0;
}
