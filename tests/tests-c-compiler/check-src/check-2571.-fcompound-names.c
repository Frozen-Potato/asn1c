/*
 * 2571: types named like skeleton types (OBJECT-IDENTIFIER, EMBEDDED-PDV)
 * are named with their module in C, beside the built-in types.
 */
#undef NDEBUG
#include <string.h>
#include <assert.h>

#include <T.h>

int
main(void) {
	static const char xml[] =
		"<T><oid>5</oid><oid2>1.2.3</oid2><pdv><x>7</x></pdv>"
		"<chs><true/></chs><bits><INTEGER>1</INTEGER></bits>"
		"<bits2>101</bits2><octs><n>3</n></octs><octs2>0A0B</octs2>"
		"<ni><false/></ni><i>9</i></T>";
	T_t *t = 0, *back = 0;
	uint8_t buf[256];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	rv = xer_decode(0, &asn_DEF_T, (void **)&t, xml, strlen(xml));
	assert(rv.code == RC_OK);
	assert(t->oid == 5 && t->pdv.x == 7 && t->chs && !t->ni && t->i == 9);
	assert(t->bits.list.count == 1 && t->bits2.size == 1);
	assert(asn_check_constraints(&asn_DEF_T, t, 0, 0) == 0);

	er = der_encode_to_buffer(&asn_DEF_T, t, buf, sizeof(buf));
	assert(er.encoded > 0);
	rv = ber_decode(0, &asn_DEF_T, (void **)&back, buf, er.encoded);
	assert(rv.code == RC_OK);
	assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, t, back) == 0);
	ASN_STRUCT_FREE(asn_DEF_T, back);
	ASN_STRUCT_FREE(asn_DEF_T, t);
	return 0;
}
