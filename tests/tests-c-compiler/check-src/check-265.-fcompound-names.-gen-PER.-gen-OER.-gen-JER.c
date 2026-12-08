/*
 * Two open type members of one SEQUENCE, and two lists of open type
 * elements, that use the same object set (see 265-open-type-same-alt-OK.asn1)
 * have the same alternatives; each member needs its own tables and helpers
 * (before, the C file defined the tables of an alternative twice and did not
 * compile). X.682 10.9, 10.19: each member is a value of the type the
 * "type" component selects. Round trips of every alternative in both members
 * in every codec, an out of range value in either member (and in the plain
 * member of the same constrained type) is refused by the constraint check
 * and by the encoders that check it.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Two.h>
#include <Lists.h>

/* An alternative: kind 1 INTEGER (0..255), 2 IA5String (SIZE(1..4)),
 * 3 SEQUENCE { x INTEGER (1..9), y BOOLEAN OPTIONAL } (y when has_y),
 * 4 ENUMERATED { a, b }, 5 BIT STRING (SIZE(8)) */
struct val {
	int kind;
	asn_int_t iv;
	const char *sv;
	int has_y;
};

#define SETV(NAME, M, PFX)                                                  \
	static void NAME(M *m, const struct val *v) {                           \
		switch(v->kind) {                                                   \
		case 1:                                                             \
			m->present = PFX##_PR_INTEGER_0_255_;                           \
			m->choice.INTEGER_0_255_ = v->iv;                               \
			break;                                                          \
		case 2:                                                             \
			m->present = PFX##_PR_IA5String_SIZE_1_4_;                      \
			assert(OCTET_STRING_fromString(                                 \
			           &m->choice.IA5String_SIZE_1_4_, v->sv) == 0);        \
			break;                                                          \
		case 3:                                                             \
			m->present = PFX##_PR_SEQUENCE_x_INTEGER_1_9_y_BOOLEAN_OPTIONAL_; \
			m->choice.SEQUENCE_x_INTEGER_1_9_y_BOOLEAN_OPTIONAL_.x = v->iv; \
			if(v->has_y) {                                                  \
				m->choice.SEQUENCE_x_INTEGER_1_9_y_BOOLEAN_OPTIONAL_.y =    \
				    (BOOLEAN_t *)calloc(1, sizeof(BOOLEAN_t));              \
				*m->choice.SEQUENCE_x_INTEGER_1_9_y_BOOLEAN_OPTIONAL_.y = 1;\
			}                                                               \
			break;                                                          \
		case 4:                                                             \
			m->present = PFX##_PR_ENUMERATED_a_b_;                          \
			m->choice.ENUMERATED_a_b_ = v->iv;                              \
			break;                                                          \
		case 5:                                                             \
			m->present = PFX##_PR_BIT_STRING_SIZE_8_;                       \
			m->choice.BIT_STRING_SIZE_8_.buf = (uint8_t *)calloc(1, 1);     \
			m->choice.BIT_STRING_SIZE_8_.buf[0] = (uint8_t)v->iv;           \
			m->choice.BIT_STRING_SIZE_8_.size = 1;                          \
			m->choice.BIT_STRING_SIZE_8_.bits_unused = 0;                   \
			break;                                                          \
		}                                                                   \
	}

#define GETV(NAME, M, PFX)                                                  \
	static int NAME(const M *m, const struct val *v) {                      \
		switch(v->kind) {                                                   \
		case 1:                                                             \
			return m->present == PFX##_PR_INTEGER_0_255_                    \
			       && m->choice.INTEGER_0_255_ == v->iv;                    \
		case 2:                                                             \
			return m->present == PFX##_PR_IA5String_SIZE_1_4_               \
			       && m->choice.IA5String_SIZE_1_4_.size == strlen(v->sv)   \
			       && !memcmp(m->choice.IA5String_SIZE_1_4_.buf, v->sv,     \
			                  strlen(v->sv));                               \
		case 3:                                                             \
			return m->present                                               \
			           == PFX##_PR_SEQUENCE_x_INTEGER_1_9_y_BOOLEAN_OPTIONAL_ \
			       && m->choice.SEQUENCE_x_INTEGER_1_9_y_BOOLEAN_OPTIONAL_.x \
			              == v->iv                                          \
			       && (m->choice.SEQUENCE_x_INTEGER_1_9_y_BOOLEAN_OPTIONAL_.y \
			               != 0) == (v->has_y != 0);                        \
		case 4:                                                             \
			return m->present == PFX##_PR_ENUMERATED_a_b_                   \
			       && m->choice.ENUMERATED_a_b_ == v->iv;                   \
		case 5:                                                             \
			return m->present == PFX##_PR_BIT_STRING_SIZE_8_                \
			       && m->choice.BIT_STRING_SIZE_8_.size == 1                \
			       && m->choice.BIT_STRING_SIZE_8_.buf[0] == (uint8_t)v->iv;\
		}                                                                   \
		return 0;                                                           \
	}

SETV(set_v1, struct Two__v1, Two__v1)
SETV(set_v2, struct Two__v2, Two__v2)
SETV(set_l1, Lists__l1__Member, Lists__l1__Member)
SETV(set_l2, Lists__l2__Member, Lists__l2__Member)
GETV(get_v1, struct Two__v1, Two__v1)
GETV(get_v2, struct Two__v2, Two__v2)
GETV(get_l1, Lists__l1__Member, Lists__l1__Member)
GETV(get_l2, Lists__l2__Member, Lists__l2__Member)

static Two_t *
mk_two(const struct val *a, const struct val *b, asn_int_t p) {
	Two_t *t = (Two_t *)calloc(1, sizeof(*t));
	t->type = a->kind;
	set_v1(&t->v1, a);
	set_v2(&t->v2, b);
	t->p = p;
	return t;
}

static int
same_two(const Two_t *t, const struct val *a, const struct val *b, asn_int_t p) {
	return t->type == a->kind && get_v1(&t->v1, a) && get_v2(&t->v2, b)
	       && t->p == p;
}

static Lists_t *
mk_lists(const struct val *a, const struct val *b) {
	Lists_t *t = (Lists_t *)calloc(1, sizeof(*t));
	Lists__l1__Member *m1 = (Lists__l1__Member *)calloc(1, sizeof(*m1));
	Lists__l2__Member *m2 = (Lists__l2__Member *)calloc(1, sizeof(*m2));
	t->type = a->kind;
	set_l1(m1, a);
	set_l2(m2, b);
	assert(ASN_SEQUENCE_ADD(&t->l1.list, m1) == 0);
	assert(ASN_SEQUENCE_ADD(&t->l2.list, m2) == 0);
	return t;
}

static int
same_lists(const Lists_t *t, const struct val *a, const struct val *b) {
	return t->type == a->kind && t->l1.list.count == 1
	       && t->l2.list.count == 1 && get_l1(t->l1.list.array[0], a)
	       && get_l2(t->l2.list.array[0], b);
}

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BASIC_XER, ATS_JER_MINIFIED
};
#define NALL (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

/* PER checks the constraints of the value it encodes; OER only refuses a
 * value that does not fit the width of its INTEGER (oer_too) */
static int
encoder_checks(enum asn_transfer_syntax s, int oer_too) {
	return s == ATS_UNALIGNED_BASIC_PER || s == ATS_ALIGNED_BASIC_PER
	       || (s == ATS_BASIC_OER && oer_too);
}

static int
check_ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen) == 0;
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

static void
check_round_trips(void) {
	static const struct val vals[] = {
		{1, 200, 0, 0}, {1, 0, 0, 0}, {1, 255, 0, 0}, {2, 0, "ab", 0},
		{2, 0, "wxyz", 0}, {3, 3, 0, 0}, {3, 9, 0, 1}, {4, 1, 0, 0},
		{5, 0xa5, 0, 0}
	};
	size_t i, j, s;

	for(i = 0; i < sizeof(vals) / sizeof(vals[0]); i++) {
		for(j = 0; j < sizeof(vals) / sizeof(vals[0]); j++) {
			/* the id selects the alternative: both members use it */
			struct val a = vals[i];
			struct val b = vals[j];
			Two_t *t;
			Lists_t *l;
			if(a.kind != b.kind) continue;
			t = mk_two(&a, &b, 77);
			l = mk_lists(&a, &b);
			assert(check_ok(&asn_DEF_Two, t));
			assert(check_ok(&asn_DEF_Lists, l));
			for(s = 0; s < NALL; s++) {
				Two_t *t2 = (Two_t *)round_trip(&asn_DEF_Two, all_syntaxes[s], t);
				Lists_t *l2 =
				    (Lists_t *)round_trip(&asn_DEF_Lists, all_syntaxes[s], l);
				assert(same_two(t2, &a, &b, 77));
				assert(same_lists(l2, &a, &b));
				ASN_STRUCT_FREE(asn_DEF_Two, t2);
				ASN_STRUCT_FREE(asn_DEF_Lists, l2);
			}
			ASN_STRUCT_FREE(asn_DEF_Two, t);
			ASN_STRUCT_FREE(asn_DEF_Lists, l);
		}
	}
}

/* An out of range value in one member is refused, in either member */
static void
check_refused_two(const struct val *ok, const struct val *bad, asn_int_t p,
                  int oer_too) {
	size_t s;
	int w;
	for(w = 0; w < 2; w++) {
		Two_t *t = mk_two(w ? bad : ok, w ? ok : bad, p);
		/* the id of both members is the one of the first */
		assert(!check_ok(&asn_DEF_Two, t));
		for(s = 0; s < NALL; s++) {
			if(encoder_checks(all_syntaxes[s], oer_too)) {
				asn_encode_to_new_buffer_result_t er =
				    asn_encode_to_new_buffer(0, all_syntaxes[s], &asn_DEF_Two,
				                             t);
				assert(er.result.encoded < 0);
				free(er.buffer);
			}
		}
		ASN_STRUCT_FREE(asn_DEF_Two, t);
	}
}

static void
check_refused(void) {
	static const struct val i_ok = {1, 7, 0, 0};
	static const struct val i_bad = {1, 300, 0, 0};
	static const struct val s_ok = {2, 0, "abc", 0};
	static const struct val s_bad = {2, 0, "abcde", 0};
	static const struct val x_ok = {3, 5, 0, 0};
	static const struct val x_bad = {3, 10, 0, 0};
	Two_t *t;
	Lists_t *l;
	size_t s;
	int w;

	check_refused_two(&i_ok, &i_bad, 5, 1);
	check_refused_two(&s_ok, &s_bad, 5, 0);
	check_refused_two(&x_ok, &x_bad, 5, 0);

	/* the plain member of the same constrained type */
	t = mk_two(&i_ok, &i_ok, 256);
	assert(!check_ok(&asn_DEF_Two, t));
	for(s = 0; s < NALL; s++) {
		if(encoder_checks(all_syntaxes[s], 1)) {
			asn_encode_to_new_buffer_result_t er = asn_encode_to_new_buffer(
			    0, all_syntaxes[s], &asn_DEF_Two, t);
			assert(er.result.encoded < 0);
			free(er.buffer);
		}
	}
	ASN_STRUCT_FREE(asn_DEF_Two, t);

	/* the lists: the element of the SET OF, then of the SEQUENCE OF */
	for(w = 0; w < 2; w++) {
		l = mk_lists(w ? &i_bad : &i_ok, w ? &i_ok : &i_bad);
		assert(!check_ok(&asn_DEF_Lists, l));
		for(s = 0; s < NALL; s++) {
			if(encoder_checks(all_syntaxes[s], 1)) {
				asn_encode_to_new_buffer_result_t er =
				    asn_encode_to_new_buffer(0, all_syntaxes[s],
				                             &asn_DEF_Lists, l);
				assert(er.result.encoded < 0);
				free(er.buffer);
			}
		}
		ASN_STRUCT_FREE(asn_DEF_Lists, l);
	}
}

int
main(void) {
	check_round_trips();
	check_refused();
	return 0;
}
