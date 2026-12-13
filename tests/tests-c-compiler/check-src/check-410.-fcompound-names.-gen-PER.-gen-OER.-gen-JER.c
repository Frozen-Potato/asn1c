/*
 * Members, list elements and alternatives typed by one class field whose
 * type is a constructed type with a constrained INTEGER inside are separate
 * copies, each with constraint functions and tables of its own (the C file
 * did not compile). Each copy checks its own constraint, and every syntax
 * carries the values. See 410-class-field-seq-copies-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Q1.h>
#include <Q2.h>
#include <Q3.h>
#include <Q4.h>

static const enum asn_transfer_syntax syn[] = {
	ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_CANONICAL_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_JER
};
#define	NSYN	(sizeof(syn) / sizeof(syn[0]))

static int
valid(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[200];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el) == 0;
}

/* The value is valid and is the same after every transfer syntax */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *p) {
	unsigned s;

	assert(valid(td, p));
	for(s = 0; s < NSYN; s++) {
		asn_encode_to_new_buffer_result_t nb;
		void *q = 0;
		asn_dec_rval_t rv;

		nb = asn_encode_to_new_buffer(0, syn[s], td, p);
		assert(nb.buffer && nb.result.encoded > 0);
		rv = asn_decode(0, syn[s], td, &q, nb.buffer,
		                (size_t)nb.result.encoded);
		assert(rv.code == RC_OK && q);
		assert(valid(td, q));
		assert(td->op->compare_struct(td, p, q) == 0);
		free(nb.buffer);
		ASN_STRUCT_FREE(*td, q);
	}
}

#define	NEW(p)	do { (p) = calloc(1, sizeof(*(p))); assert(p); } while(0)

/* a is 3 in a copy that is valid, and 10 in one that is not */
#define	SEQ(c, v)	do { (c).a = (v); (c).b = 1; } while(0)

static void
test_q1(void) {
	Q1_t q;
	asn_int_t *a[3];

	memset(&q, 0, sizeof(q));
	NEW(q.x);
	NEW(q.z);
	SEQ(*q.x, 1);
	SEQ(*q.z, 2);
	SEQ(q.y, 3);
	roundtrip(&asn_DEF_Q1, &q);
	a[0] = &q.x->a;
	a[1] = &q.z->a;
	a[2] = &q.y.a;
	{
		int i;
		for(i = 0; i < 3; i++) {
			asn_int_t save = *a[i];
			*a[i] = 10;
			assert(!valid(&asn_DEF_Q1, &q));
			*a[i] = save;
			assert(valid(&asn_DEF_Q1, &q));
		}
	}
	ASN_STRUCT_RESET(asn_DEF_Q1, &q);
}

static void
test_q2(void) {
	Q2_t q;
	Q2__l__Member *l;
	Q2__v__Member *v;

	memset(&q, 0, sizeof(q));
	NEW(l);
	NEW(v);
	SEQ(*l, 4);
	SEQ(*v, 5);
	SEQ(q.w, 6);
	assert(ASN_SEQUENCE_ADD(&q.l.list, l) == 0);
	assert(ASN_SET_ADD(&q.v.list, v) == 0);
	roundtrip(&asn_DEF_Q2, &q);
	l->a = 10;
	assert(!valid(&asn_DEF_Q2, &q));
	l->a = 4;
	v->a = 10;
	assert(!valid(&asn_DEF_Q2, &q));
	v->a = 5;
	q.w.a = 10;
	assert(!valid(&asn_DEF_Q2, &q));
	q.w.a = 6;
	assert(valid(&asn_DEF_Q2, &q));
	ASN_STRUCT_RESET(asn_DEF_Q2, &q);
}

static void
test_q3(void) {
	Q3_t q;
	asn_int_t *f[2];

	memset(&q, 0, sizeof(q));
	NEW(q.z);
	q.x.f = 1; q.x.g = 1;
	q.z->f = 2; q.z->g = 0;
	q.y.present = Q3__y_PR_h;
	q.y.choice.h = 7;
	q.u.present = Q3__u_PR_i;
	q.u.choice.i = 15;
	SEQ(q.t, 8);
	ASN_SET_MKPRESENT(&q.x._presence_map, 0);
	ASN_SET_MKPRESENT(&q.x._presence_map, 1);
	ASN_SET_MKPRESENT(&q.z->_presence_map, 0);
	ASN_SET_MKPRESENT(&q.z->_presence_map, 1);
	roundtrip(&asn_DEF_Q3, &q);
	f[0] = &q.x.f;
	f[1] = &q.z->f;
	{
		int i;
		for(i = 0; i < 2; i++) {
			asn_int_t save = *f[i];
			*f[i] = 10;
			assert(!valid(&asn_DEF_Q3, &q));
			*f[i] = save;
		}
	}
	q.y.choice.h = 10;
	assert(!valid(&asn_DEF_Q3, &q));
	q.y.choice.h = 7;
	q.u.present = Q3__u_PR_h;
	q.u.choice.h = 3;
	assert(valid(&asn_DEF_Q3, &q));
	q.u.choice.h = 10;
	assert(!valid(&asn_DEF_Q3, &q));
	q.u.choice.h = 3;
	q.t.a = 10;
	assert(!valid(&asn_DEF_Q3, &q));
	ASN_STRUCT_RESET(asn_DEF_Q3, &q);
}

static void
test_q4(void) {
	Q4_t q;

	memset(&q, 0, sizeof(q));
	q.present = Q4_PR_x;
	SEQ(q.choice.x, 1);
	roundtrip(&asn_DEF_Q4, &q);
	q.choice.x.a = 10;
	assert(!valid(&asn_DEF_Q4, &q));
	ASN_STRUCT_RESET(asn_DEF_Q4, &q);
	q.present = Q4_PR_z;
	SEQ(q.choice.z, 2);
	roundtrip(&asn_DEF_Q4, &q);
	q.choice.z.a = 10;
	assert(!valid(&asn_DEF_Q4, &q));
	ASN_STRUCT_RESET(asn_DEF_Q4, &q);
	q.present = Q4_PR_y;
	q.choice.y.present = Q4__y_PR_i;
	q.choice.y.choice.i = 12;
	roundtrip(&asn_DEF_Q4, &q);
	q.choice.y.choice.i = 9;
	assert(!valid(&asn_DEF_Q4, &q));
	ASN_STRUCT_RESET(asn_DEF_Q4, &q);
	q.present = Q4_PR_u;
	q.choice.u.present = Q4__u_PR_h;
	q.choice.u.choice.h = 9;
	roundtrip(&asn_DEF_Q4, &q);
	q.choice.u.choice.h = 10;
	assert(!valid(&asn_DEF_Q4, &q));
	ASN_STRUCT_RESET(asn_DEF_Q4, &q);
}

int
main(void) {
	test_q1();
	test_q2();
	test_q3();
	test_q4();
	return 0;
}
