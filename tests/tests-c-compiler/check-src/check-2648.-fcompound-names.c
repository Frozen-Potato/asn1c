/*
 * Arcs of an OBJECT IDENTIFIER written as their registered names (X.680 32.7,
 * 32.8): a member equal to such a DEFAULT is left out by the DER encoder
 * (X.690 11.5), another one is not, and constraints know the numbers.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>

#include <Arcs.h>
#include <One.h>

static void
set(OBJECT_IDENTIFIER_t **oid, const asn_oid_arc_t *arcs, size_t n) {
	if(!*oid) *oid = calloc(1, sizeof(**oid));
	assert(*oid);
	assert(!OBJECT_IDENTIFIER_set_arcs(*oid, arcs, n));
}

static ssize_t
der_size(const Arcs_t *a) {
	uint8_t buf[128];
	asn_enc_rval_t er = der_encode_to_buffer(&asn_DEF_Arcs, a, buf,
						 sizeof(buf));
	return er.encoded;
}

int
main(void) {
	static const asn_oid_arc_t std[] = { 1, 0, 3 }, body[] = { 1, 2, 840 },
		org[] = { 1, 3, 5 }, rec[] = { 0, 0, 24, 5 },
		letter[] = { 0, 0, 8, 225 }, quest[] = { 0, 1, 7 },
		ref[] = { 1, 1, 2 }, other[] = { 1, 2, 3 };
	Arcs_t a;
	One_t *one = 0;

	memset(&a, 0, sizeof(a));
	set(&a.std, std, 3);
	set(&a.body, body, 3);
	set(&a.org, org, 3);
	set(&a.rec, rec, 4);
	set(&a.letter, letter, 4);
	set(&a.quest, quest, 3);
	set(&a.ref, ref, 3);
	assert(der_size(&a) == 2);	/* all are the DEFAULT: 30 00 */
	set(&a.std, other, 3);
	assert(der_size(&a) == 6);

	set(&one, std, 3);
	assert(!asn_check_constraints(&asn_DEF_One, one, NULL, NULL));
	set(&one, ref, 3);
	assert(!asn_check_constraints(&asn_DEF_One, one, NULL, NULL));
	set(&one, other, 3);
	assert(asn_check_constraints(&asn_DEF_One, one, NULL, NULL));

	ASN_STRUCT_RESET(asn_DEF_Arcs, &a);
	ASN_STRUCT_FREE(asn_DEF_One, one);
	return 0;
}
