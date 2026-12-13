/*
 * With -fwide-types a composite identifier (SEQUENCE, CHOICE, SEQUENCE OF)
 * with a REAL member written in base 2 selects its own object: the base 10
 * value 1.5 and the base 2 value 3 x 2^-1 are two values (X.680 21.3, 21.5
 * NOTE 1, X.681 9.7), and so are plus and minus zero. Every binary codec
 * selects by the wire form. See 394-real-composite-id-base2-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <TQ.h>
#include <TC.h>
#include <TL.h>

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

static TQ_t *
tq(long a, int kind, double d, const char *text) {
	TQ_t *t = (TQ_t *)calloc(1, sizeof(*t));
	assert(t && asn_long2INTEGER(&t->id.a, a) == 0);
	if(kind == 2) bin(&t->id.r, d);
	else if(kind == 10) dec(&t->id.r, text);
	return t;
}

static void
tq_v(TQ_t *t, int present) {
	t->v.present = (TQ__v_PR)present;
	switch(present) {
	case TQ__v_PR_BOOLEAN: t->v.choice.BOOLEAN = 1; break;
	case TQ__v_PR_NULL: break;
	case TQ__v_PR_INTEGER: assert(asn_long2INTEGER(&t->v.choice.INTEGER, 7) == 0); break;
	case TQ__v_PR_OCTET_STRING:
		assert(OCTET_STRING_fromBuf(&t->v.choice.OCTET_STRING, "x", 1) == 0);
		break;
	case TQ__v_PR_UTF8String:
		assert(OCTET_STRING_fromBuf(&t->v.choice.UTF8String, "x", 1) == 0);
		break;
	case TQ__v_PR_REAL: bin(&t->v.choice.REAL, 1.0); break;
	default: assert(0);
	}
}

static void
test_sequence(void) {
	TQ_t *t;

	/* 1.5 as a base 10 value selects the first object, as base 2 the second */
	t = tq(1, 10, 0, "1.5"); tq_v(t, TQ__v_PR_BOOLEAN);
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	t = tq(1, 10, 0, "15.E-1"); tq_v(t, TQ__v_PR_BOOLEAN);	/* the NR3 digits of 1.5 */
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	t = tq(1, 2, 1.5, 0); tq_v(t, TQ__v_PR_NULL);
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_NULL);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	/* 6 x 2^-2 and 3 x 16^-1 x 2 (base 16 is a base 2 value) are 3 x 2^-1 */
	t = tq(1, 0, 0, 0); raw(&t->id.r, "\x80\xfe\x06", 3); tq_v(t, TQ__v_PR_NULL);
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_NULL);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	t = tq(1, 0, 0, 0); raw(&t->id.r, "\xa0\xff\x18", 3); tq_v(t, TQ__v_PR_NULL);
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_NULL);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	/* the same numbers with another integer: no object */
	t = tq(4, 2, 1.5, 0); tq_v(t, TQ__v_PR_NULL);
	SELECT(TQ_t, asn_DEF_TQ, t, -1);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	/* 1.25 is in no object, in either base */
	t = tq(1, 2, 1.25, 0); tq_v(t, TQ__v_PR_NULL);
	SELECT(TQ_t, asn_DEF_TQ, t, -1);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	t = tq(1, 10, 0, "1.25"); tq_v(t, TQ__v_PR_BOOLEAN);
	SELECT(TQ_t, asn_DEF_TQ, t, -1);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);

	/* plus zero (the base has no meaning) and minus zero are two values */
	t = tq(2, 10, 0, "0"); tq_v(t, TQ__v_PR_INTEGER);
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_INTEGER);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	t = tq(2, 2, -0.0, 0); tq_v(t, TQ__v_PR_OCTET_STRING);
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_OCTET_STRING);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);

	/* 2 as a base 2 value and as the base 10 value 2 */
	t = tq(3, 2, 2.0, 0); tq_v(t, TQ__v_PR_UTF8String);
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_UTF8String);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
	t = tq(3, 10, 0, "2"); tq_v(t, TQ__v_PR_REAL);
	SELECT(TQ_t, asn_DEF_TQ, t, TQ__v_PR_REAL);
	ASN_STRUCT_FREE(asn_DEF_TQ, t);
}

static void
test_choice(void) {
	TC_t *t = (TC_t *)calloc(1, sizeof(*t));
	assert(t);
	t->id.present = IdC_PR_r;
	dec(&t->id.choice.r, "0.5");
	t->v.present = TC__v_PR_BOOLEAN;
	t->v.choice.BOOLEAN = 1;
	SELECT(TC_t, asn_DEF_TC, t, TC__v_PR_BOOLEAN);
	ASN_STRUCT_RESET(asn_DEF_TC, t);
	t->id.present = IdC_PR_r;
	bin(&t->id.choice.r, 0.5);
	t->v.present = TC__v_PR_NULL;
	SELECT(TC_t, asn_DEF_TC, t, TC__v_PR_NULL);
	ASN_STRUCT_RESET(asn_DEF_TC, t);
	t->id.present = IdC_PR_n;
	assert(asn_long2INTEGER(&t->id.choice.n, 5) == 0);
	t->v.present = TC__v_PR_INTEGER;
	assert(asn_long2INTEGER(&t->v.choice.INTEGER, 1) == 0);
	SELECT(TC_t, asn_DEF_TC, t, TC__v_PR_INTEGER);
	ASN_STRUCT_FREE(asn_DEF_TC, t);
}

static void
test_sequence_of(void) {
	static const double e[2] = { 3.0, 0.5 };
	TL_t *t = (TL_t *)calloc(1, sizeof(*t));
	REAL_t *r;
	int k;
	assert(t);
	/* { 3, 0.5 } in base 10 selects the first object */
	for(k = 0; k < 2; k++) {
		r = (REAL_t *)calloc(1, sizeof(*r));
		assert(r && ASN_SEQUENCE_ADD(&t->id.list, r) == 0);
		dec(r, k ? "0.5" : "3");
	}
	t->v.present = TL__v_PR_BOOLEAN;
	t->v.choice.BOOLEAN = 1;
	SELECT(TL_t, asn_DEF_TL, t, TL__v_PR_BOOLEAN);
	ASN_STRUCT_RESET(asn_DEF_TL, t);
	/* both elements in base 2 select the second */
	for(k = 0; k < 2; k++) {
		r = (REAL_t *)calloc(1, sizeof(*r));
		assert(r && ASN_SEQUENCE_ADD(&t->id.list, r) == 0);
		bin(r, e[k]);
	}
	t->v.present = TL__v_PR_NULL;
	SELECT(TL_t, asn_DEF_TL, t, TL__v_PR_NULL);
	ASN_STRUCT_RESET(asn_DEF_TL, t);
	/* a base 10 first element and a base 2 second one select the third */
	for(k = 0; k < 2; k++) {
		r = (REAL_t *)calloc(1, sizeof(*r));
		assert(r && ASN_SEQUENCE_ADD(&t->id.list, r) == 0);
		if(k) bin(r, 0.5); else dec(r, "3");
	}
	t->v.present = TL__v_PR_INTEGER;
	assert(asn_long2INTEGER(&t->v.choice.INTEGER, 1) == 0);
	SELECT(TL_t, asn_DEF_TL, t, TL__v_PR_INTEGER);
	ASN_STRUCT_RESET(asn_DEF_TL, t);
	/* base 2 first, base 10 second: in no object */
	for(k = 0; k < 2; k++) {
		r = (REAL_t *)calloc(1, sizeof(*r));
		assert(r && ASN_SEQUENCE_ADD(&t->id.list, r) == 0);
		if(k) dec(r, "0.5"); else bin(r, 3.0);
	}
	t->v.present = TL__v_PR_NULL;
	SELECT(TL_t, asn_DEF_TL, t, -1);
	ASN_STRUCT_FREE(asn_DEF_TL, t);
}

/* canonical XER of an identifier is not changed: it holds no base */
static void
test_xer_unchanged(void) {
	TQ_t *a = tq(1, 2, 1.5, 0), *b = tq(1, 10, 0, "1.5");
	asn_encode_to_new_buffer_result_t x, y;
	x = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, &asn_DEF_IdQ, &a->id);
	y = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, &asn_DEF_IdQ, &b->id);
	assert(x.buffer && y.buffer && x.result.encoded == y.result.encoded);
	assert(memcmp(x.buffer, y.buffer, (size_t)x.result.encoded) == 0);
	assert(!strstr((const char *)x.buffer, "~b2"));
	free(x.buffer);
	free(y.buffer);
	ASN_STRUCT_FREE(asn_DEF_TQ, a);
	ASN_STRUCT_FREE(asn_DEF_TQ, b);
}

int
main(void) {
	test_sequence();
	test_choice();
	test_sequence_of();
	test_xer_unchanged();
	return 0;
}
