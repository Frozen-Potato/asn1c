#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Ti.h>
#include <Td.h>
#include <Ui.h>
#include <Ud.h>
#include <Vi.h>
#include <Vd.h>
#include <Xi.h>

/* Types written as actual parameters of object sets keep their defaults */

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER
};

/* Decode the XER and check that the codec gives the value back */
static size_t
encode(enum asn_transfer_syntax s, const asn_TYPE_descriptor_t *td,
	const char *xml, uint8_t *buf, size_t size) {
	void *st = 0, *back = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	rv = xer_decode(0, td, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	er = asn_encode_to_buffer(0, s, td, st, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	rv = asn_decode(0, s, td, &back, buf, er.encoded);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*td, back);
	return er.encoded;
}

static void
same(const asn_TYPE_descriptor_t *inl, const char *x,
	const asn_TYPE_descriptor_t *named, const char *y,
	const char *der, size_t der_len) {
	uint8_t a[128], b[128];
	unsigned int i;

	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		size_t n = encode(syntax[i], inl, x, a, sizeof(a));
		size_t m = encode(syntax[i], named, y, b, sizeof(b));
		assert(n == m && memcmp(a, b, n) == 0);
		if(syntax[i] == ATS_DER)
			assert(n == der_len && memcmp(a, der, n) == 0);
	}
}

#define	V(t, e, x)	"<" #t "><i>1</i><v><" e ">" x "</" e "></v></" #t ">"
#define	ABM		"<a>1</a><b><true/></b><m>2</m>"
#define	W		"<x>" ABM "</x><z><w>6</w></z>"

int
main(void) {
	/* the actual writes a tag, so no automatic tagging; max is 5 */
	same(&asn_DEF_Ti, V(Ti, "SEQUENCE", ABM),
		&asn_DEF_Td, V(Td, "Nm", ABM),
		"\x30\x10\x80\x01\x01\xa1\x0b\x30\x09"
		"\x81\x01\x01\x01\x01\xff\x02\x01\x02", 18);
	/* x [2] on the dummy is explicit, z [3] is the body's */
	same(&asn_DEF_Ui, V(Ui, "SEQUENCE", W),
		&asn_DEF_Ud, V(Ud, "SEQUENCE", W),
		"\x30\x19\x80\x01\x01\xa1\x14\x30\x12"
		"\xa2\x0b\x30\x09\x81\x01\x01\x01\x01\xff\x02\x01\x02"
		"\xa3\x03\x02\x01\x06", 27);
	same(&asn_DEF_Vi, V(Vi, "SEQUENCE", ABM),
		&asn_DEF_Vd, V(Vd, "Nm", ABM),
		"\x30\x10\x80\x01\x01\xa1\x0b\x30\x09"
		"\x81\x01\x01\x01\x01\xff\x02\x01\x02", 18);
	/* [5] of the user's set is implicit, [4] of the body's explicit */
	{
		uint8_t a[32];
		size_t n = encode(ATS_DER, &asn_DEF_Xi,
			V(Xi, "BOOLEAN", "<true/>"), a, sizeof(a));
		assert(n == 10 && !memcmp(a,
			"\x30\x08\x80\x01\x01\xa1\x03\x85\x01\xff", 10));
	}
	return 0;
}
