/*
 * As check-394, for a SET, a nested SEQUENCE with a DEFAULT member, a SET OF,
 * and base 2 values that a double holds only inexactly (X.680 21.3): 2^53 + 1
 * and 2^53 are two values. See 395-real-composite-id-base2-more-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <TS.h>
#include <TN.h>
#include <TO.h>
#include <TX.h>

static const enum asn_transfer_syntax syn[] = {
	ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_CANONICAL_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};
#define	NSYN	(sizeof(syn) / sizeof(syn[0]))

static void
dec(REAL_t *r, const char *text) {
	assert(asn_REAL_set_decimal(r, text, strlen(text)) == 0);
}

static void
bin(REAL_t *r, double d) {
	assert(asn_double2REAL(r, d) == 0);
}

/* the contents octets as they are (any base 2, 8 or 16 form) */
static void
raw(REAL_t *r, const char *octets, size_t n) {
	r->buf = (uint8_t *)MALLOC(n + 1);
	assert(r->buf);
	memcpy(r->buf, octets, n);
	r->buf[n] = 0;
	r->size = n;
}

/* The value `present` after encoding and decoding in every syntax, or -1 */
#define	SELECT(TYPE, TD, t, want)					\
	do {								\
		unsigned s;						\
		for(s = 0; s < NSYN; s++) {				\
			asn_encode_to_new_buffer_result_t nb;		\
			TYPE *p = 0;					\
			asn_dec_rval_t rv;				\
			char eb[200];					\
			size_t el = sizeof(eb);				\
			nb = asn_encode_to_new_buffer(0, syn[s], &TD, t);\
			assert(nb.buffer && nb.result.encoded > 0);	\
			rv = asn_decode(0, syn[s], &TD, (void **)&p,	\
			                nb.buffer,			\
			                (size_t)nb.result.encoded);	\
			if(want < 0) {					\
				assert(rv.code != RC_OK			\
				    || asn_check_constraints(&TD, p, eb, &el) != 0);\
			} else {					\
				assert(rv.code == RC_OK && p);		\
				assert(asn_check_constraints(&TD, p, eb, &el) == 0);\
				assert((int)p->v.present == want);	\
			}						\
			free(nb.buffer);				\
			ASN_STRUCT_FREE(TD, p);				\
		}							\
	} while(0)

static TS_t *
ts(long a) {
	TS_t *t = (TS_t *)calloc(1, sizeof(*t));
	assert(t && asn_long2INTEGER(&t->id.a, a) == 0);
	return t;
}

static void
test_set(void) {
	TS_t *t = ts(1);
	dec(&t->id.r, "1.5");
	t->v.present = TS__v_PR_BOOLEAN;
	t->v.choice.BOOLEAN = 1;
	SELECT(TS_t, asn_DEF_TS, t, TS__v_PR_BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_TS, t);
	t = ts(1);
	bin(&t->id.r, 1.5);
	t->v.present = TS__v_PR_NULL;
	SELECT(TS_t, asn_DEF_TS, t, TS__v_PR_NULL);
	ASN_STRUCT_FREE(asn_DEF_TS, t);
}

static TN_t *
tn(int base, int s, int s_present) {
	TN_t *t = (TN_t *)calloc(1, sizeof(*t));
	assert(t && asn_long2INTEGER(&t->id.a, 1) == 0);
	if(base == 2) bin(&t->id.in.r, 3.0);
	else dec(&t->id.in.r, "3");
	if(s_present) {
		t->id.in.s = (BOOLEAN_t *)calloc(1, sizeof(BOOLEAN_t));
		assert(t->id.in.s);
		*t->id.in.s = s;
	}
	return t;
}

static void
test_nested(void) {
	/* base 10 3, s absent (DEFAULT TRUE) */
	TN_t *t = tn(10, 0, 0);
	t->v.present = TN__v_PR_BOOLEAN;
	t->v.choice.BOOLEAN = 1;
	SELECT(TN_t, asn_DEF_TN, t, TN__v_PR_BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_TN, t);
	/* base 2 3, s TRUE or absent: the second object, s FALSE: the third */
	t = tn(2, 1, 0);
	t->v.present = TN__v_PR_NULL;
	SELECT(TN_t, asn_DEF_TN, t, TN__v_PR_NULL);
	ASN_STRUCT_FREE(asn_DEF_TN, t);
	t = tn(2, 1, 1);
	t->v.present = TN__v_PR_NULL;
	SELECT(TN_t, asn_DEF_TN, t, TN__v_PR_NULL);
	ASN_STRUCT_FREE(asn_DEF_TN, t);
	t = tn(2, 0, 1);
	t->v.present = TN__v_PR_INTEGER;
	assert(asn_long2INTEGER(&t->v.choice.INTEGER, 1) == 0);
	SELECT(TN_t, asn_DEF_TN, t, TN__v_PR_INTEGER);
	ASN_STRUCT_FREE(asn_DEF_TN, t);
	/* base 10 3 with s FALSE is in no object */
	t = tn(10, 0, 1);
	t->v.present = TN__v_PR_BOOLEAN;
	SELECT(TN_t, asn_DEF_TN, t, -1);
	ASN_STRUCT_FREE(asn_DEF_TN, t);
}

static void
add(TO_t *t, int base2, const char *text, double d) {
	REAL_t *r = (REAL_t *)calloc(1, sizeof(*r));
	assert(r && ASN_SET_ADD(&t->id.list, r) == 0);
	if(base2) bin(r, d);
	else dec(r, text);
}

static void
test_set_of(void) {
	TO_t *t = (TO_t *)calloc(1, sizeof(*t));
	assert(t);
	/* the order of a SET OF is not significant (X.680 SET OF) */
	add(t, 0, "0.25", 0); add(t, 0, "1.5", 0);
	t->v.present = TO__v_PR_BOOLEAN;
	t->v.choice.BOOLEAN = 1;
	SELECT(TO_t, asn_DEF_TO, t, TO__v_PR_BOOLEAN);
	ASN_STRUCT_RESET(asn_DEF_TO, t);
	add(t, 1, 0, 0.75 * 2.0); add(t, 1, 0, 0.25);
	t->v.present = TO__v_PR_NULL;
	SELECT(TO_t, asn_DEF_TO, t, TO__v_PR_NULL);
	ASN_STRUCT_RESET(asn_DEF_TO, t);
	add(t, 1, 0, 0.25); add(t, 0, "1.5", 0);
	t->v.present = TO__v_PR_INTEGER;
	assert(asn_long2INTEGER(&t->v.choice.INTEGER, 1) == 0);
	SELECT(TO_t, asn_DEF_TO, t, TO__v_PR_INTEGER);
	ASN_STRUCT_RESET(asn_DEF_TO, t);
	add(t, 0, "1.5", 0); add(t, 1, 0, 0.25);
	t->v.present = TO__v_PR_INTEGER;
	assert(asn_long2INTEGER(&t->v.choice.INTEGER, 1) == 0);
	SELECT(TO_t, asn_DEF_TO, t, TO__v_PR_INTEGER);
	ASN_STRUCT_FREE(asn_DEF_TO, t);
}

static void
test_exact(void) {
	TX_t *t = (TX_t *)calloc(1, sizeof(*t));
	assert(t);
	/* 2^53 + 1 (7 octets of mantissa) */
	raw(&t->id.r, "\x80\x00\x20\x00\x00\x00\x00\x00\x01", 9);
	t->v.present = TX__v_PR_BOOLEAN;
	t->v.choice.BOOLEAN = 1;
	SELECT(TX_t, asn_DEF_TX, t, TX__v_PR_BOOLEAN);
	ASN_STRUCT_RESET(asn_DEF_TX, t);
	/* 2^53: 1 x 2^53 and the not normalised 0x20000000000000 x 2^0 */
	raw(&t->id.r, "\x80\x35\x01", 3);
	t->v.present = TX__v_PR_NULL;
	SELECT(TX_t, asn_DEF_TX, t, TX__v_PR_NULL);
	ASN_STRUCT_RESET(asn_DEF_TX, t);
	raw(&t->id.r, "\x80\x00\x20\x00\x00\x00\x00\x00\x00", 9);
	t->v.present = TX__v_PR_NULL;
	SELECT(TX_t, asn_DEF_TX, t, TX__v_PR_NULL);
	ASN_STRUCT_RESET(asn_DEF_TX, t);
	/* 2^53 + 2 is no object, nor is the base 10 value 9007199254740992 */
	raw(&t->id.r, "\x80\x00\x20\x00\x00\x00\x00\x00\x02", 9);
	t->v.present = TX__v_PR_NULL;
	SELECT(TX_t, asn_DEF_TX, t, -1);
	ASN_STRUCT_RESET(asn_DEF_TX, t);
	dec(&t->id.r, "9007199254740992");
	t->v.present = TX__v_PR_NULL;
	SELECT(TX_t, asn_DEF_TX, t, -1);
	ASN_STRUCT_FREE(asn_DEF_TX, t);
}

int
main(void) {
	test_set();
	test_nested();
	test_set_of();
	test_exact();
	return 0;
}
