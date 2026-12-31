/*
 * The fields of a dummy object whose actual parameter is a parameterized
 * object, "Q{pob{3}}", or an object written out, "Q{{ID 4 DF 6}}"
 * (X.683 9.2, 9.5): each instance takes the values of its own object.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <T10.h>

static int
valid(const asn_TYPE_descriptor_t *td, const void *st) {
	return asn_check_constraints(td, st, NULL, NULL) == 0;
}

/* Of -1..40, only lo..hi are accepted */
static void
only(const asn_TYPE_descriptor_t *td, const void *st, asn_int_t *field,
		int lo, int hi) {
	asn_int_t kept = *field;
	int v;
	for(v = -1; v <= 40; v++) {
		*field = v;
		assert(valid(td, st) == (v >= lo && v <= hi));
	}
	*field = kept;
}

/* "g INTEGER (o.&d), x INTEGER (o.&id)" of Q{o} */
#define	Q_CHECK(td, s, d, id) do {				\
	(s).g = (d); (s).x = (id);				\
	assert(valid(&(td), &(s)));				\
	only(&(td), &(s), &(s).g, (d), (d));			\
	only(&(td), &(s), &(s).x, (id), (id));			\
} while(0)

/* "g INTEGER (o.&o.&id), v INTEGER (o.&Vs)" of Q2{o} */
#define	Q2_CHECK(td, s, id, lo, hi) do {			\
	(s).g = (id); (s).v = (lo);				\
	assert(valid(&(td), &(s)));				\
	only(&(td), &(s), &(s).g, (id), (id));			\
	only(&(td), &(s), &(s).v, (lo), (hi));			\
} while(0)

int
main() {
	T1_t t1; T2_t t2; T3_t t3; T4_t t4; T5_t t5; T6_t t6; T7_t t7;
	T8_t t8; T9_t t9; T10_t t10;
	unsigned char buf[128];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	T2_t *back = NULL;

	memset(&t1, 0, sizeof(t1)); memset(&t2, 0, sizeof(t2));
	memset(&t3, 0, sizeof(t3)); memset(&t4, 0, sizeof(t4));
	memset(&t5, 0, sizeof(t5)); memset(&t6, 0, sizeof(t6));
	memset(&t7, 0, sizeof(t7)); memset(&t8, 0, sizeof(t8));
	memset(&t9, 0, sizeof(t9)); memset(&t10, 0, sizeof(t10));

	Q_CHECK(asn_DEF_T1, t1, 5, 3);
	Q_CHECK(asn_DEF_T2, t2, 6, 4);
	Q2_CHECK(asn_DEF_T3, t3, 30, 1, 3);
	assert(OCTET_STRING_fromBuf(&t4.t, "a", 1) == 0);
	Q2_CHECK(asn_DEF_T4, t4, 7, 8, 9);
	Q_CHECK(asn_DEF_T7, t7, 5, 1);
	Q_CHECK(asn_DEF_T8, t8, 5, 15);

	/* passed on through a second template */
	t5.q.g = 5; t5.q.x = 13;
	assert(valid(&asn_DEF_T5, &t5));
	only(&asn_DEF_T5, &t5, &t5.q.x, 13, 13);
	t6.q.g = 9; t6.q.x = 14;	/* &d is left out: its DEFAULT */
	assert(valid(&asn_DEF_T6, &t6));
	only(&asn_DEF_T6, &t6, &t6.q.g, 9, 9);
	only(&asn_DEF_T6, &t6, &t6.q.x, 14, 14);

	/* recursion */
	t9.g = 16;
	only(&asn_DEF_T9, &t9, &t9.g, 16, 16);
	t10.g = 17;
	only(&asn_DEF_T10, &t10, &t10.g, 17, 17);

	/* "t o.&TY" is the OCTET STRING of the object written out */
	assert(OCTET_STRING_fromBuf(&t2.t, "ab", 2) == 0);
	er = uper_encode_to_buffer(&asn_DEF_T2, NULL, &t2, buf, sizeof(buf));
	assert(er.encoded > 0);
	rv = uper_decode_complete(NULL, &asn_DEF_T2, (void **)&back, buf,
		(er.encoded + 7) / 8);
	assert(rv.code == RC_OK);
	assert(back->t.size == 2 && back->g == 6 && back->x == 4);
	ASN_STRUCT_FREE(asn_DEF_T2, back);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &t2.t);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_IA5String, &t4.t);
	return 0;
}
