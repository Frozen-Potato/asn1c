/*
 * A type field with a default type (&V DEFAULT BOOLEAN, X.681 9.3): an object
 * that leaves the field out has the default as its type, which the table
 * constraint selects and the open type carries (see
 * 335-type-field-default-type-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>

#define NFILL 200

static int
ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

static void
fill(const asn_TYPE_descriptor_t *td) {
	int k;
	for(k = 0; k < NFILL; k++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 64) == 0);
		assert(ok(td, st) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

/* DER, UPER and OER of the value decode and encode to the same bytes */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st) {
	enum asn_transfer_syntax syn[] = { ATS_DER, ATS_UNALIGNED_BASIC_PER,
					   ATS_BASIC_OER };
	size_t i;
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		asn_encode_to_new_buffer_result_t e1, e2;
		void *back = 0;
		asn_dec_rval_t dr;
		e1 = asn_encode_to_new_buffer(0, syn[i], td, st);
		assert(e1.buffer && e1.result.encoded > 0);
		dr = asn_decode(0, syn[i], td, &back, e1.buffer,
				(size_t)e1.result.encoded);
		assert(dr.code == RC_OK);
		assert(ok(td, back) == 0);
		e2 = asn_encode_to_new_buffer(0, syn[i], td, back);
		assert(e2.buffer && e2.result.encoded == e1.result.encoded);
		assert(memcmp(e1.buffer, e2.buffer, (size_t)e1.result.encoded) == 0);
		free(e1.buffer);
		free(e2.buffer);
		ASN_STRUCT_FREE(*td, back);
	}
}

static void
t1(void) {
	T1_t t;
	memset(&t, 0, sizeof(t));
	/* ID 2 leaves &V out: its type is BOOLEAN */
	t.id = 2;
	t.v.present = T1__v_PR_BOOLEAN;
	t.v.choice.BOOLEAN = 1;
	assert(ok(&asn_DEF_T1, &t) == 0);
	roundtrip(&asn_DEF_T1, &t);
	t.v.present = T1__v_PR_NULL;
	assert(ok(&asn_DEF_T1, &t) != 0);
	t.v.present = T1__v_PR_INTEGER_0_9_;
	t.v.choice.INTEGER_0_9_ = 3;
	assert(ok(&asn_DEF_T1, &t) != 0);
	/* the objects that wrote the type */
	t.id = 1;
	assert(ok(&asn_DEF_T1, &t) == 0);
	roundtrip(&asn_DEF_T1, &t);
	t.v.choice.INTEGER_0_9_ = 10;
	assert(ok(&asn_DEF_T1, &t) != 0);
	t.id = 3;
	t.v.present = T1__v_PR_NULL;
	assert(ok(&asn_DEF_T1, &t) == 0);
	roundtrip(&asn_DEF_T1, &t);
	t.id = 4;
	assert(ok(&asn_DEF_T1, &t) != 0);
}

static void
t2(void) {
	T2_t t;
	memset(&t, 0, sizeof(t));
	/* ID 1 leaves all of &A, &B, &C out: Small, INTEGER (0..99), SEQUENCE */
	t.id = 1;
	t.a.present = T2__a_PR_Small;
	t.a.choice.Small = 7;
	t.b.present = T2__b_PR__B;
	t.b.choice._B = 99;
	t.c.present = T2__c_PR__C;
	t.c.choice._C.x = 1;
	t.c.choice._C.y = 5;
	assert(ok(&asn_DEF_T2, &t) == 0);
	roundtrip(&asn_DEF_T2, &t);
	t.a.choice.Small = 8;
	assert(ok(&asn_DEF_T2, &t) != 0);
	t.a.choice.Small = 7;
	t.b.choice._B = 100;
	assert(ok(&asn_DEF_T2, &t) != 0);
	t.b.choice._B = 99;
	t.c.choice._C.y = 8;
	assert(ok(&asn_DEF_T2, &t) != 0);
	t.c.choice._C.y = 5;
	/* the default types are not the types of the object that wrote them */
	t.a.present = T2__a_PR_BOOLEAN;
	t.a.choice.BOOLEAN = 1;
	assert(ok(&asn_DEF_T2, &t) != 0);
	t.a.present = T2__a_PR_Small;
	/* ID 2 wrote all of them */
	t.id = 2;
	assert(ok(&asn_DEF_T2, &t) != 0);
	t.a.present = T2__a_PR_BOOLEAN;
	t.a.choice.BOOLEAN = 1;
	t.b.present = T2__b_PR_NULL;
	t.c.present = T2__c_PR_Pair;
	t.c.choice.Pair.a = 3;
	t.c.choice.Pair.b = 1;
	assert(ok(&asn_DEF_T2, &t) == 0);
	roundtrip(&asn_DEF_T2, &t);
}

static void
t3(void) {
	T3_t t;
	memset(&t, 0, sizeof(t));
	t.id = 4;
	t.v.present = T3__v_PR_Small;
	t.v.choice.Small = 7;
	assert(ok(&asn_DEF_T3, &t) == 0);
	roundtrip(&asn_DEF_T3, &t);
	t.v.choice.Small = 8;
	assert(ok(&asn_DEF_T3, &t) != 0);
	t.id = 5;
	t.v.present = T3__v_PR_BOOLEAN;
	t.v.choice.BOOLEAN = 0;
	assert(ok(&asn_DEF_T3, &t) == 0);
	t.v.present = T3__v_PR_Small;
	assert(ok(&asn_DEF_T3, &t) != 0);
}

static void
t4(void) {
	T4_t t;
	memset(&t, 0, sizeof(t));
	t.id = 1;
	t.v.present = T4__v_PR_BOOLEAN;
	t.v.choice.BOOLEAN = 1;
	assert(ok(&asn_DEF_T4, &t) == 0);
	roundtrip(&asn_DEF_T4, &t);
	t.id = 2;
	assert(ok(&asn_DEF_T4, &t) != 0);
	t.v.present = T4__v_PR_NULL;
	assert(ok(&asn_DEF_T4, &t) == 0);
	roundtrip(&asn_DEF_T4, &t);
	fill(&asn_DEF_T4);
}

int
main(void) {
	t1();
	t2();
	t3();
	t4();
	printf("OK\n");
	return 0;
}
