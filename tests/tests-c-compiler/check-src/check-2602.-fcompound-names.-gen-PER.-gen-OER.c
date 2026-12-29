/*
 * Two modules of one name with different OBJECT IDENTIFIERs which define
 * types of one name (X.680 13.10, NOTE): the encodings are those which the
 * same modules give under two names.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <A.h>

static const char value[] =
	"<A><k><a>5</a><b>70000</b><c><id>1</id><v><T>7</T></v></c><d"
	"><id>1</id><v><T>80000</T></v></d><e><x>90000</x><t>9</t></e"
	"><f><x><true/></x><t>99</t></f></k></A>";

static void
check(enum asn_transfer_syntax syntax, const unsigned char *want, size_t n) {
	unsigned char out[256], xml[512];
	A_t *a = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	rv = asn_decode(0, syntax, &asn_DEF_A, (void **)&a, want, n);
	assert(rv.code == RC_OK && rv.consumed == n);
	er = asn_encode_to_buffer(0, syntax, &asn_DEF_A, a, out, sizeof(out));
	assert(er.encoded == (ssize_t)n);
	assert(memcmp(out, want, n) == 0);
	er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, &asn_DEF_A, a, xml,
				  sizeof(xml));
	assert(er.encoded == (ssize_t)strlen(value));
	assert(memcmp(xml, value, er.encoded) == 0);
	ASN_STRUCT_FREE(asn_DEF_A, a);
}

int
main(void) {
	static const unsigned char der[] = {
		0x30, 0x36, 0xa0, 0x34, 0x80, 0x01, 0x05, 0x81, 0x03, 0x01,
		0x11, 0x70, 0xa2, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03, 0x02,
		0x01, 0x07, 0xa3, 0x0a, 0x80, 0x01, 0x01, 0xa1, 0x05, 0x02,
		0x03, 0x01, 0x38, 0x80, 0xa4, 0x0a, 0xa0, 0x05, 0x02, 0x03,
		0x01, 0x5f, 0x90, 0x81, 0x01, 0x09, 0xa5, 0x08, 0xa0, 0x03,
		0x01, 0x01, 0xff, 0x81, 0x01, 0x63
	};
	static const unsigned char uper[] = {
		0x05, 0x88, 0xb8, 0x00, 0x80, 0x80, 0x83, 0x80, 0x80, 0x81,
		0xce, 0x20, 0x00, 0x57, 0xe4, 0x02, 0x6c, 0x60
	};
	static const unsigned char oer[] = {
		0x05, 0x00, 0x01, 0x11, 0x70, 0x01, 0x01, 0x01, 0x07, 0x01,
		0x01, 0x04, 0x00, 0x01, 0x38, 0x80, 0x00, 0x01, 0x5f, 0x90,
		0x09, 0xff, 0x63
	};

	check(ATS_DER, der, sizeof(der));
	check(ATS_UNALIGNED_BASIC_PER, uper, sizeof(uper));
	check(ATS_BASIC_OER, oer, sizeof(oer));
	return 0;
}
