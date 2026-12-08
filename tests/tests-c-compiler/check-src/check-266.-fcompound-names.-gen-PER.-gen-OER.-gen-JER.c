/*
 * Alternatives of one object set that are inline SEQUENCE, SET or CHOICE
 * types with components of the same name (see 266-open-type-inline-alt-OK.asn1)
 * need tables, helpers and nested definitions of their own (before, the
 * components of an object's inline type all had the same unique index, the
 * C file defined asn_OER_memb_x_constr_0 and the like twice and did not
 * compile). X.680 51.1: a constraint applies to its own type. Round trips of
 * every alternative in every codec, values at and beyond each constraint:
 * refused by the constraint check and by the PER encoders for each
 * alternative separately (a swapped or shared table would accept one).
 * OER only refuses what does not fit the width of its INTEGER, so it takes
 * part in the round trips only.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <One.h>
#include <Two.h>

#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)

/* the alternatives (the member names of the union) */
#define A1 SEQUENCE_x_INTEGER_1_9_
#define A2 SEQUENCE_x_INTEGER_0_3_
#define A3 SET_x_INTEGER_10_20_n_SEQUENCE_z_IA5String_SIZE_1_4_
#define A4 CHOICE_x_INTEGER_0_1_y_BOOLEAN_
#define A5 SEQUENCE_n_SEQUENCE_z_IA5String_SIZE_2_3_x_INTEGER_100_200_
#define A6 SEQUENCE_a_SEQUENCE_x_INTEGER_1_5_x_INTEGER_1_6_

/* kind 1..6 is the alternative; x is the component x (of the alternative 6:
 * the one outside a), ax the x inside a, z the string z (kinds 3 and 5) */
struct val {
	int kind;
	asn_int_t x;
	asn_int_t ax;
	const char *z;
};

#define PRES(PFX, A) CAT(CAT(PFX, _PR_), A)
#define NPRES(PFX, A, S) CAT(CAT(CAT(PFX, __), A), S)

#define SETV(NAME, M, PFX)                                                  \
	static void NAME(M *m, const struct val *v) {                           \
		switch(v->kind) {                                                   \
		case 1:                                                             \
			m->present = PRES(PFX, A1);                                     \
			m->choice.A1.x = v->x;                                          \
			break;                                                          \
		case 2:                                                             \
			m->present = PRES(PFX, A2);                                     \
			m->choice.A2.x = v->x;                                          \
			break;                                                          \
		case 3:                                                             \
			m->present = PRES(PFX, A3);                                     \
			m->choice.A3.x = v->x;                                          \
			assert(OCTET_STRING_fromString(&m->choice.A3.n.z, v->z) == 0);  \
			ASN_SET_MKPRESENT(&m->choice.A3._presence_map,                  \
			                  NPRES(PFX, A3, _PR_x));                       \
			ASN_SET_MKPRESENT(&m->choice.A3._presence_map,                  \
			                  NPRES(PFX, A3, _PR_n));                       \
			break;                                                          \
		case 4:                                                             \
			m->present = PRES(PFX, A4);                                     \
			m->choice.A4.present = NPRES(PFX, A4, _PR_x);                   \
			m->choice.A4.choice.x = v->x;                                   \
			break;                                                          \
		case 5:                                                             \
			m->present = PRES(PFX, A5);                                     \
			assert(OCTET_STRING_fromString(&m->choice.A5.n.z, v->z) == 0);  \
			m->choice.A5.x = v->x;                                          \
			break;                                                          \
		case 6:                                                             \
			m->present = PRES(PFX, A6);                                     \
			m->choice.A6.a.x = v->ax;                                       \
			m->choice.A6.x = v->x;                                          \
			break;                                                          \
		}                                                                   \
	}

#define GETV(NAME, M, PFX)                                                  \
	static int NAME(const M *m, const struct val *v) {                      \
		switch(v->kind) {                                                   \
		case 1:                                                             \
			return m->present == PRES(PFX, A1) && m->choice.A1.x == v->x;   \
		case 2:                                                             \
			return m->present == PRES(PFX, A2) && m->choice.A2.x == v->x;   \
		case 3:                                                             \
			return m->present == PRES(PFX, A3) && m->choice.A3.x == v->x    \
			       && streq(&m->choice.A3.n.z, v->z);                       \
		case 4:                                                             \
			return m->present == PRES(PFX, A4)                              \
			       && m->choice.A4.present == NPRES(PFX, A4, _PR_x)         \
			       && m->choice.A4.choice.x == v->x;                        \
		case 5:                                                             \
			return m->present == PRES(PFX, A5) && m->choice.A5.x == v->x    \
			       && streq(&m->choice.A5.n.z, v->z);                       \
		case 6:                                                             \
			return m->present == PRES(PFX, A6) && m->choice.A6.x == v->x    \
			       && m->choice.A6.a.x == v->ax;                            \
		}                                                                   \
		return 0;                                                           \
	}

static int
streq(const OCTET_STRING_t *s, const char *z) {
	return s->size == strlen(z) && !memcmp(s->buf, z, s->size);
}

SETV(set_one, struct One__v, One__v)
SETV(set_v1, struct Two__v1, Two__v1)
SETV(set_v2, struct Two__v2, Two__v2)
GETV(get_one, struct One__v, One__v)
GETV(get_v1, struct Two__v1, Two__v1)
GETV(get_v2, struct Two__v2, Two__v2)

static One_t *
mk_one(const struct val *a) {
	One_t *t = (One_t *)calloc(1, sizeof(*t));
	t->type = a->kind;
	set_one(&t->v, a);
	return t;
}

static Two_t *
mk_two(const struct val *a, const struct val *b) {
	Two_t *t = (Two_t *)calloc(1, sizeof(*t));
	t->type = a->kind;
	set_v1(&t->v1, a);
	set_v2(&t->v2, b);
	return t;
}

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BASIC_XER, ATS_JER_MINIFIED
};
#define NALL (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

static int
check_ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen) == 0;
}

static int
per_encodes(asn_TYPE_descriptor_t *td, const void *st) {
	size_t s;
	int ok = 1;
	for(s = 0; s < 2; s++) {	/* the two PER variants */
		asn_encode_to_new_buffer_result_t er =
		    asn_encode_to_new_buffer(0, all_syntaxes[s], td, st);
		if(er.result.encoded < 0) ok = 0;
		free(er.buffer);
	}
	return ok;
}

/* Encode and decode in a syntax; returns the decoded value */
static void *
round_trip(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
           const void *st) {
	asn_encode_to_new_buffer_result_t er, er2;
	void *back = 0;
	asn_dec_rval_t rv;

	er = asn_encode_to_new_buffer(0, syn, td, st);
	assert(er.buffer && er.result.encoded > 0);
	rv = asn_decode(0, syn, td, &back, er.buffer, (size_t)er.result.encoded);
	assert(rv.code == RC_OK);
	er2 = asn_encode_to_new_buffer(0, syn, td, back);
	assert(er2.buffer && er2.result.encoded == er.result.encoded);
	assert(!memcmp(er.buffer, er2.buffer, (size_t)er.result.encoded));
	free(er.buffer);
	free(er2.buffer);
	return back;
}

/* values at (and inside) every constraint */
static const struct val good[] = {
	{1, 1, 0, 0}, {1, 5, 0, 0}, {1, 9, 0, 0},
	{2, 0, 0, 0}, {2, 3, 0, 0},
	{3, 10, 0, "a"}, {3, 20, 0, "abcd"}, {3, 15, 0, "xyz"},
	{4, 0, 0, 0}, {4, 1, 0, 0},
	{5, 100, 0, "ab"}, {5, 200, 0, "abc"},
	{6, 1, 1, 0}, {6, 6, 5, 0}, {6, 3, 2, 0}
};
#define NGOOD (sizeof(good) / sizeof(good[0]))

/* values just beyond a constraint of the alternative */
static const struct val bad[] = {
	{1, 0, 0, 0}, {1, 10, 0, 0},
	{2, -1, 0, 0}, {2, 4, 0, 0},
	{3, 9, 0, "a"}, {3, 21, 0, "a"}, {3, 15, 0, ""}, {3, 15, 0, "abcde"},
	{4, -1, 0, 0}, {4, 2, 0, 0},
	{5, 99, 0, "ab"}, {5, 201, 0, "ab"}, {5, 150, 0, "a"},
	{5, 150, 0, "abcd"},
	{6, 0, 1, 0}, {6, 7, 1, 0}, {6, 1, 0, 0}, {6, 1, 6, 0}
};
#define NBAD (sizeof(bad) / sizeof(bad[0]))

static void
check_round_trips(void) {
	size_t i, j, s;

	for(i = 0; i < NGOOD; i++) {
		One_t *o = mk_one(&good[i]);
		assert(check_ok(&asn_DEF_One, o));
		assert(per_encodes(&asn_DEF_One, o));
		for(s = 0; s < NALL; s++) {
			One_t *o2 = (One_t *)round_trip(&asn_DEF_One, all_syntaxes[s], o);
			assert(o2->type == good[i].kind && get_one(&o2->v, &good[i]));
			ASN_STRUCT_FREE(asn_DEF_One, o2);
		}
		ASN_STRUCT_FREE(asn_DEF_One, o);

		for(j = 0; j < NGOOD; j++) {
			Two_t *t;
			/* the id selects the alternative of both members */
			if(good[j].kind != good[i].kind) continue;
			t = mk_two(&good[i], &good[j]);
			assert(check_ok(&asn_DEF_Two, t));
			assert(per_encodes(&asn_DEF_Two, t));
			for(s = 0; s < NALL; s++) {
				Two_t *t2 =
				    (Two_t *)round_trip(&asn_DEF_Two, all_syntaxes[s], t);
				assert(t2->type == good[i].kind && get_v1(&t2->v1, &good[i])
				       && get_v2(&t2->v2, &good[j]));
				ASN_STRUCT_FREE(asn_DEF_Two, t2);
			}
			ASN_STRUCT_FREE(asn_DEF_Two, t);
		}
	}
}

static void
check_refused(void) {
	size_t i, j;

	for(i = 0; i < NBAD; i++) {
		One_t *o = mk_one(&bad[i]);
		assert(!check_ok(&asn_DEF_One, o));
		assert(!per_encodes(&asn_DEF_One, o));
		ASN_STRUCT_FREE(asn_DEF_One, o);

		/* the bad value in either member of the same alternative */
		for(j = 0; j < NGOOD; j++) {
			Two_t *t;
			if(good[j].kind != bad[i].kind) continue;
			t = mk_two(&bad[i], &good[j]);
			assert(!check_ok(&asn_DEF_Two, t));
			assert(!per_encodes(&asn_DEF_Two, t));
			ASN_STRUCT_FREE(asn_DEF_Two, t);
			t = mk_two(&good[j], &bad[i]);
			assert(!check_ok(&asn_DEF_Two, t));
			assert(!per_encodes(&asn_DEF_Two, t));
			ASN_STRUCT_FREE(asn_DEF_Two, t);
		}
	}
}

int
main(void) {
	check_round_trips();
	check_refused();
	return 0;
}
