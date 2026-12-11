/*
 * Two tables of one type with an object in common, a defined type that is a
 * string class field with a table constraint, and aliases of a defined type
 * with a table constraint (see 306-table-common-object-alias-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Two.h>
#include <Three.h>
#include <TopS.h>
#include <MemS.h>
#include <DefS.h>
#include <Dt.h>

#define NFILL 1500

static int
check_ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

static int
is_row(asn_int_t id) {
	return id == 7 ? 0 : id == 1500000000 ? 1 : -1;
}

static void
two(void) {
	Two_t t;
	int k, seen7 = 0, seen9 = 0;
	/* the table of v finds the type by id, as the object says */
	memset(&t, 0, sizeof(t));
	t.id = 7;
	t.other = 1500000000;
	t.v.present = Two__v_PR_BOOLEAN;
	t.v.choice.BOOLEAN = 1;
	assert(check_ok(&asn_DEF_Two, &t) == 0);
	for(k = 0; k < NFILL; k++) {
		void *st = 0;
		const Two_t *s;
		assert(asn_random_fill(&asn_DEF_Two, &st, 64) == 0);
		s = (const Two_t *)st;
		assert(check_ok(&asn_DEF_Two, s) == 0);
		assert(s->other == 7 || s->other == 9 || s->other == 1500000000);
		if(s->id == 7) {
			assert(s->v.present == Two__v_PR_BOOLEAN);
			seen7++;
		} else {
			assert(s->id == 9);
			assert(s->v.present == Two__v_PR_IA5String_SIZE_1_3_);
			seen9++;
		}
		ASN_STRUCT_FREE(asn_DEF_Two, st);
	}
	assert(seen7 && seen9);
}

static void
three(void) {
	Three_t t;
	int k, seen2 = 0;
	/* the set of the identifier and of the open type has o2 too */
	memset(&t, 0, sizeof(t));
	t.id = 1500000000;
	t.v.present = Three__v_PR_INTEGER_0_9_;
	t.v.choice.INTEGER_0_9_ = 5;
	assert(check_ok(&asn_DEF_Three, &t) == 0);
	t.v.choice.INTEGER_0_9_ = 10;	/* o2 is INTEGER (0..9) */
	assert(check_ok(&asn_DEF_Three, &t) != 0);
	for(k = 0; k < NFILL; k++) {
		void *st = 0;
		assert(asn_random_fill(&asn_DEF_Three, &st, 64) == 0);
		assert(check_ok(&asn_DEF_Three, st) == 0);
		if(((const Three_t *)st)->id == 1500000000) {
			assert(((const Three_t *)st)->v.present
			       == Three__v_PR_INTEGER_0_9_);
			seen2++;
		}
		ASN_STRUCT_FREE(asn_DEF_Three, st);
	}
	assert(seen2);
}

static void
set_str(IA5String_t *s, const char *v, size_t n) {
	memset(s, 0, sizeof(*s));
	assert(OCTET_STRING_fromBuf(s, v, (int)n) == 0);
}

static void
tops(void) {
	IA5String_t s;
	char big[20];
	int k;
	/* the size of the field and the table are both checked */
	set_str(&s, "abc", 3);
	assert(check_ok(&asn_DEF_TopS, &s) == 0);
	ASN_STRUCT_RESET(asn_DEF_TopS, &s);
	set_str(&s, "hello", 5);
	assert(check_ok(&asn_DEF_TopS, &s) == 0);
	ASN_STRUCT_RESET(asn_DEF_TopS, &s);
	set_str(&s, "zz", 2);	/* of the size, not in the table */
	assert(check_ok(&asn_DEF_TopS, &s) != 0);
	ASN_STRUCT_RESET(asn_DEF_TopS, &s);
	memset(big, 'a', sizeof(big));
	set_str(&s, big, 17);	/* too long */
	assert(check_ok(&asn_DEF_TopS, &s) != 0);
	ASN_STRUCT_RESET(asn_DEF_TopS, &s);
	set_str(&s, "", 0);	/* too short */
	assert(check_ok(&asn_DEF_TopS, &s) != 0);
	ASN_STRUCT_RESET(asn_DEF_TopS, &s);

	for(k = 0; k < 300; k++) {
		void *st = 0;
		const IA5String_t *v;
		assert(asn_random_fill(&asn_DEF_DefS, &st, 64) == 0);
		assert(check_ok(&asn_DEF_DefS, st) == 0);
		v = (const IA5String_t *)st;
		(void)v;
		ASN_STRUCT_FREE(asn_DEF_DefS, st);
		st = 0;
		assert(asn_random_fill(&asn_DEF_MemS, &st, 64) == 0);
		assert(check_ok(&asn_DEF_MemS, st) == 0);
		ASN_STRUCT_FREE(asn_DEF_MemS, st);
	}
}

static void
aliases(void) {
	int k, c[3][2] = {{0, 0}, {0, 0}, {0, 0}};
	for(k = 0; k < NFILL; k++) {
		void *st = 0;
		const Dt_t *s;
		int r0, r1, r2;
		/* an id of a sparse set over a wide range fills every time */
		assert(asn_random_fill(&asn_DEF_Dt, &st, 64) == 0);
		s = (const Dt_t *)st;
		r0 = is_row(s->t);
		r1 = is_row(s->a);
		r2 = is_row(s->b);
		assert(r0 >= 0 && r1 >= 0 && r2 >= 0);
		c[0][r0]++;
		c[1][r1]++;
		c[2][r2]++;
		ASN_STRUCT_FREE(asn_DEF_Dt, st);
	}
	for(k = 0; k < 3; k++)
		assert(c[k][0] && c[k][1]);
}

int
main(void) {
	two();
	three();
	tops();
	aliases();
	printf("OK\n");
	return 0;
}
