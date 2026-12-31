/*
 * The fields of a parameterized object, object set or object class written
 * with its actual parameters before them (X.681 14.1, 15.1, X.683 9.2):
 * the values are those of the objects which the actuals make.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <U.h>

static T_t t;
static asn_int_t n_value = 2;

static int
valid(const asn_TYPE_descriptor_t *td, const void *st) {
	return asn_check_constraints(td, st, NULL, NULL) == 0;
}

/* v is accepted when listed, no other value of -1..60 is */
static void
only(asn_int_t *field, const int *listed, int n) {
	asn_int_t kept = *field;
	int v, i;
	for(v = -1; v <= 60; v++) {
		for(i = 0; i < n && listed[i] != v; i++)
			;
		*field = v;
		assert(valid(&asn_DEF_T, &t) == (i < n));
	}
	*field = kept;
}

static void
round_trip(enum asn_transfer_syntax syntax) {
	unsigned char buf[512];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	T_t *back = NULL;

	er = asn_encode_to_buffer(NULL, syntax, &asn_DEF_T, &t, buf,
		sizeof(buf));
	assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(buf));
	rv = asn_decode(NULL, syntax, &asn_DEF_T, (void **)&back, buf,
		er.encoded);
	assert(rv.code == RC_OK);
	assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, &t, back) == 0);
	ASN_STRUCT_FREE(asn_DEF_T, back);
}

int
main() {
	static const int a[] = { 3 }, b[] = { 3, 8 }, f[] = { 1, 3, 6, 30 },
		g[] = { 1, 2, 3 }, h[] = { 30 }, j[] = { 3 },
		k[] = { 0, 1, 2, 3, 4, 5 };
	U_t u;

	t.a = 3; t.b = 8; t.c = 1234; t.d = 1;
	assert(OCTET_STRING_fromBuf(&t.e, "abc", 3) == 0);
	t.f = 30; t.g = 2; t.h = 30; t.i = 1; t.j = 3; t.k = 5; t.m = 3;
	t.n = &n_value;
	assert(valid(&asn_DEF_T, &t));

	only(&t.a, a, 1);
	only(&t.b, b, 2);
	only(&t.f, f, 4);
	only(&t.g, g, 3);
	only(&t.h, h, 1);
	only(&t.j, j, 1);
	only(&t.k, k, 6);
	only(&t.m, b, 2);
	n_value = 3;	/* pt{NULL, 2}.&id */
	assert(!valid(&asn_DEF_T, &t));
	n_value = 2;

	/* SIZE(3) of the type which is the actual parameter */
	assert(OCTET_STRING_fromBuf(&t.e, "ab", 2) == 0);
	assert(!valid(&asn_DEF_T, &t));
	assert(OCTET_STRING_fromBuf(&t.e, "abc", 3) == 0);

	round_trip(ATS_DER);
	round_trip(ATS_UNALIGNED_BASIC_PER);
	round_trip(ATS_ALIGNED_BASIC_PER);
	round_trip(ATS_BASIC_OER);
	round_trip(ATS_BASIC_XER);

	memset(&u, 0, sizeof(u));
	u.x = 5;
	assert(sizeof(u.y) == sizeof(asn_int_t));
	*(asn_int_t *)&u.y = 5;
	assert(valid(&asn_DEF_U, &u));
	u.x = 4;
	assert(!valid(&asn_DEF_U, &u));
	u.x = 5;
	*(asn_int_t *)&u.y = 6;
	assert(!valid(&asn_DEF_U, &u));

	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &t.e);
	return 0;
}
