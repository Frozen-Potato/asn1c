/*
 * With -fwide-types the identifiers of the objects are told apart by their
 * digits, whatever the number of digits of the exponent (X.680 12.9, X.681
 * 9.7): 1E1000000000000000000 and 1E1000000000000000001, 1.0...01E500 and
 * 1.0...02E500 (60 digits). See 404-real-id-huge-text-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>

static const enum asn_transfer_syntax syn[] = {
	ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_CANONICAL_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};
#define	NSYN	(sizeof(syn) / sizeof(syn[0]))

/* the id is set from `idtext` (base 10 digits), `want` is the object selected, or -1 */
#define	SELECT(t, want)							\
	do {								\
		unsigned s;						\
		for(s = 0; s < NSYN; s++) {				\
			asn_encode_to_new_buffer_result_t nb;		\
			T_t *p = 0;					\
			asn_dec_rval_t rv;				\
			char eb[200];					\
			size_t el = sizeof(eb);				\
			nb = asn_encode_to_new_buffer(0, syn[s], &asn_DEF_T, t);\
			assert(nb.buffer && nb.result.encoded > 0);	\
			rv = asn_decode(0, syn[s], &asn_DEF_T, (void **)&p,\
			                nb.buffer,			\
			                (size_t)nb.result.encoded);	\
			if(want < 0) {					\
				assert(rv.code != RC_OK			\
				    || asn_check_constraints(&asn_DEF_T, p, eb, &el) != 0);\
			} else {					\
				assert(rv.code == RC_OK && p);		\
				assert(asn_check_constraints(&asn_DEF_T, p, eb, &el) == 0);\
				assert((int)p->v.present == want);	\
			}						\
			free(nb.buffer);				\
			ASN_STRUCT_FREE(asn_DEF_T, p);			\
		}							\
	} while(0)

static void
dec(REAL_t *r, const char *text) {
	assert(asn_REAL_set_decimal(r, text, strlen(text)) == 0);
}

/* an object of the set: the id text, and what the value holds */
static T_t *
mk(const char *idtext, int present) {
	T_t *t = (T_t *)calloc(1, sizeof(*t));
	assert(t);
	dec(&t->id, idtext);
	t->v.present = (T__v_PR)present;
	switch(present) {
	case T__v_PR_BOOLEAN: t->v.choice.BOOLEAN = 1; break;
	case T__v_PR_NULL: break;
	case T__v_PR_INTEGER: assert(asn_long2INTEGER(&t->v.choice.INTEGER, 7) == 0); break;
	case T__v_PR_OCTET_STRING:
		assert(OCTET_STRING_fromBuf(&t->v.choice.OCTET_STRING, "x", 1) == 0);
		break;
	case T__v_PR_UTF8String:
		assert(OCTET_STRING_fromBuf(&t->v.choice.UTF8String, "x", 1) == 0);
		break;
	case T__v_PR_REAL: dec(&t->v.choice.REAL, "1.5"); break;
	default: assert(0);
	}
	return t;
}

#define	CHECK(idtext, present, want)					\
	do {								\
		T_t *t = mk(idtext, present);	\
		SELECT(t, want);					\
		ASN_STRUCT_FREE(asn_DEF_T, t);				\
	} while(0)

int
main(void) {
	CHECK("1E1000000000000000000", T__v_PR_NULL, T__v_PR_NULL);
	CHECK("1E1000000000000000001", T__v_PR_BOOLEAN, T__v_PR_BOOLEAN);
	CHECK("10E999999999999999999", T__v_PR_NULL, T__v_PR_NULL);
	CHECK("0.1E1000000000000000002", T__v_PR_BOOLEAN, T__v_PR_BOOLEAN);
	CHECK("1E-1000000000000000000", T__v_PR_INTEGER, T__v_PR_INTEGER);
	CHECK("1.00000000000000000000000000000000000000000000000000000000001E500", T__v_PR_OCTET_STRING, T__v_PR_OCTET_STRING);
	CHECK("10.00000000000000000000000000000000000000000000000000000000010E499", T__v_PR_OCTET_STRING, T__v_PR_OCTET_STRING);
	CHECK("1.00000000000000000000000000000000000000000000000000000000002E500", T__v_PR_UTF8String, T__v_PR_UTF8String);
	CHECK("1E100000000000000000000000000000000000000", T__v_PR_REAL, T__v_PR_REAL);
	/* a number in no object: one more, one less, or the id of another object */
	CHECK("1E1000000000000000002", T__v_PR_NULL, -1);
	CHECK("1E-1000000000000000001", T__v_PR_INTEGER, -1);
	CHECK("1.00000000000000000000000000000000000000000000000000000000003E500", T__v_PR_UTF8String, -1);
	CHECK("1E100000000000000000000000000000000000001", T__v_PR_REAL, -1);
	return 0;
}
