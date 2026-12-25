#undef	NDEBUG
#include <assert.h>

#include <P.h>

static int
drop(const void *buf, size_t size, void *key) {
	(void)buf;
	(void)size;
	(void)key;
	return 0;
}

int
main(void) {
	static const char xer[] =
		"<P><id>1</id><c><v><INTEGER>5</INTEGER></v></c></P>";
	P_t *st = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_P, (void **)&st, xer,
	                sizeof(xer) - 1);
	assert(rv.code == RC_OK);
	er = asn_encode(0, ATS_CANONICAL_OER, &asn_DEF_P, st, drop, 0);
	assert(er.encoded == -1);
	ASN_STRUCT_FREE(asn_DEF_P, st);
	return 0;
}
