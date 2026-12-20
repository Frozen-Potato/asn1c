/*
 * Row 511: the symbols that M1244c imports by name are those of the module of
 * the FROM that names them (X.680 13.16, 13.20), though an earlier FROM
 * (M1244a) has symbols of the same names: the subtype of Pr (1..5, not
 * 10..20), the constraint of the instance PT{5}, and the object set of the
 * table constraint (id 1 holds an INTEGER, not the BOOLEAN of M1244a).
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <M1244a_Pr.h>
#include <M1244b_Pr.h>
#include <PT.h>
#include <Seq.h>
#include <Tab.h>

static int
check(const asn_TYPE_descriptor_t *td, const void *p) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(td, p, err, &len);
}

int
main(void) {
	asn_int_t v;
	Tab_t t;
	uint8_t buf[64];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	Tab_t *dec = 0;

	/* Pr of M1244b is 1..5, the Pr of M1244a is 10..20 */
	v = 3;
	assert(check(&asn_DEF_M1244b_Pr, &v) == 0);
	v = 12;
	assert(check(&asn_DEF_M1244b_Pr, &v) != 0);
	assert(check(&asn_DEF_M1244a_Pr, &v) == 0);
	v = 3;
	assert(check(&asn_DEF_M1244a_Pr, &v) != 0);

	/* PT{5} is INTEGER (1..5) of M1244b */
	v = 5;
	assert(check(&asn_DEF_PT_P0, &v) == 0);
	v = 6;
	assert(check(&asn_DEF_PT_P0, &v) != 0);

	/* the table constraint: id 1 holds an INTEGER */
	memset(&t, 0, sizeof(t));
	t.id = 1;
	t.v.present = v_PR_INTEGER;
	t.v.choice.INTEGER = 77;
	assert(check(&asn_DEF_Tab, &t) == 0);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_Tab, &t, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, ATS_DER, &asn_DEF_Tab, (void **)&dec, buf,
			(size_t)er.encoded);
	assert(dr.code == RC_OK && dec);
	assert(dec->id == 1 && dec->v.present == v_PR_INTEGER
	       && dec->v.choice.INTEGER == 77);
	ASN_STRUCT_FREE(asn_DEF_Tab, dec);
	dec = 0;
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Tab, &t,
				  buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Tab, (void **)&dec,
			buf, (size_t)er.encoded);
	assert(dr.code == RC_OK && dec && dec->v.choice.INTEGER == 77);
	ASN_STRUCT_FREE(asn_DEF_Tab, dec);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Tab, &t);
	return 0;
}
