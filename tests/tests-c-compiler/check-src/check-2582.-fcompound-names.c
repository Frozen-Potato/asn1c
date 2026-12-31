/*
 * A parameterized type written directly in objects of two modules which
 * import from each other, see 2582-parameterized-type-two-modules-OK.asn1:
 * the object which the id selects gives the type with its own parameter.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>

static void
check(const asn_TYPE_descriptor_t *td, int id, int max) {
	int a;
	for(a = max; a <= max + 1; a++) {
		char xml[128], err[128];
		uint8_t der[64];
		size_t errlen = sizeof(err);
		void *st = 0;
		asn_dec_rval_t rv;
		asn_enc_rval_t er;
		int len = snprintf(xml, sizeof(xml),
			"<%s><id>%d</id><v><SEQUENCE><a>%d</a></SEQUENCE></v></%s>",
			td->xml_tag, id, a, td->xml_tag);
		rv = xer_decode(0, td, &st, xml, (size_t)len);
		assert(rv.code == RC_OK);
		assert(!asn_check_constraints(td, st, err, &errlen) == (a <= max));
		er = der_encode_to_buffer(td, st, der, sizeof(der));
		assert(er.encoded > 0);
		ASN_STRUCT_FREE(*td, st);
		st = 0;
		rv = ber_decode(0, td, &st, der, (size_t)er.encoded);
		assert(rv.code == RC_OK && rv.consumed == (size_t)er.encoded);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	const asn_TYPE_descriptor_t *both[2] = {&asn_DEF_A, &asn_DEF_B};
	int i;

	for(i = 0; i < 2; i++) {
		check(both[i], 1, 5);
		check(both[i], 2, 7);
		check(both[i], 3, 9);
		check(both[i], 4, 11);
	}
	return 0;
}
