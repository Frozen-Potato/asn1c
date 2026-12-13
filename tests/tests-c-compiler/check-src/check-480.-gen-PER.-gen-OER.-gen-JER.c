/*
 * Member typed by a fixed-type value or value set field of a constructed type
 * (including all-capitals type names and SEQUENCE OF) with WITH COMPONENT(S).
 * See 480-class-ftvfs-constructed-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
check_roundtrip(const asn_TYPE_descriptor_t *td, const void *src,
		enum asn_transfer_syntax syn) {
	uint8_t buf[1024];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	void *dec = NULL;

	er = asn_encode_to_buffer(0, syn, td, src, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, syn, td, &dec, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(dec != NULL);
	assert(td->op->compare_struct(td, src, dec) == 0);
	ASN_STRUCT_FREE(*td, dec);
}

int
main(void) {
	T_t t;
	asn_int_t v1 = 5;
	asn_int_t v2 = 15;
	asn_int_t bad = 99;
	OCTET_STRING_t opt = { (uint8_t *)"x", 1 };

	memset(&t, 0, sizeof(t));
	t.m1.a = 1;
	t.m4.a = 5;
	assert(ASN_SEQUENCE_ADD(&t.m2.list, &v1) == 0);
	assert(ASN_SEQUENCE_ADD(&t.m3.list, &v1) == 0);
	assert(ASN_SEQUENCE_ADD(&t.m5.list, &v2) == 0);

	assert(chk(&asn_DEF_T, &t) == 0);

	check_roundtrip(&asn_DEF_T, &t, ATS_DER);
	check_roundtrip(&asn_DEF_T, &t, ATS_CANONICAL_OER);
	check_roundtrip(&asn_DEF_T, &t, ATS_UNALIGNED_CANONICAL_PER);
	check_roundtrip(&asn_DEF_T, &t, ATS_ALIGNED_CANONICAL_PER);
	check_roundtrip(&asn_DEF_T, &t, ATS_CANONICAL_XER);
	check_roundtrip(&asn_DEF_T, &t, ATS_JER);

	/* Violating WITH COMPONENTS on m4 (a out of range) */
	t.m4.a = 99;
	assert(chk(&asn_DEF_T, &t) != 0);
	t.m4.a = 5;

	/* Violating WITH COMPONENTS on m4 (b must be ABSENT) */
	t.m4.b = &opt;
	assert(chk(&asn_DEF_T, &t) != 0);
	t.m4.b = NULL;

	/* Violating WITH COMPONENT on m5 */
	t.m5.list.array[0] = &bad;
	assert(chk(&asn_DEF_T, &t) != 0);
	t.m5.list.array[0] = &v2;

	/* Clean up stack-pointed array entries before exit */
	t.m2.list.count = 0;
	t.m3.list.count = 0;
	t.m5.list.count = 0;
	ASN_STRUCT_RESET(asn_DEF_T, &t);

	return 0;
}
