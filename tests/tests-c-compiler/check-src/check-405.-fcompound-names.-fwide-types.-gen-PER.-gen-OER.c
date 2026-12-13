/*
 * With -fwide-types a composite identifier whose REAL member is written in
 * braces with a mantissa of 70 digits and an exponent of 42 digits selects
 * its own object (X.680 21.5, 21.7, X.681 9.7). See
 * 405-real-braces-long-text-OK.asn1.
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

static void
setv(T_t *t, int present) {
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
	default: assert(0);
	}
}

static T_t *
mk(long a, const char *rtext, int present) {
	T_t *t = (T_t *)calloc(1, sizeof(*t));
	assert(t && asn_long2INTEGER(&t->id.a, a) == 0);
	dec(&t->id.r, rtext);
	setv(t, present);
	return t;
}

#define	CHECK(a, rtext, present, want)					\
	do {								\
		T_t *t = mk(a, rtext, present);				\
		SELECT(t, want);					\
		ASN_STRUCT_FREE(asn_DEF_T, t);				\
	} while(0)

int
main(void) {
	CHECK(1, "1234567890123456789012345678901234567890123456789012345678901234567890", T__v_PR_NULL, T__v_PR_NULL);
	CHECK(1, "1234567890123456789012345678901234567890123456789012345678901234567891", T__v_PR_BOOLEAN, T__v_PR_BOOLEAN);
	CHECK(1, "1234567890123456789012345678901234567890123456789012345678901234567890E0", T__v_PR_NULL, T__v_PR_NULL);
	CHECK(1, "1E100000000000000000000000000000000000000000", T__v_PR_INTEGER, T__v_PR_INTEGER);
	CHECK(1, "1E100000000000000000000000000000000000000001", T__v_PR_OCTET_STRING, T__v_PR_OCTET_STRING);
	CHECK(1, "-1234567890123456789012345678901234567890123456789012345678901234567890E-100000000000000000000", T__v_PR_UTF8String, T__v_PR_UTF8String);
	/* in no object */
	CHECK(1, "1234567890123456789012345678901234567890123456789012345678901234567892", T__v_PR_NULL, -1);
	CHECK(2, "1234567890123456789012345678901234567890123456789012345678901234567890", T__v_PR_NULL, -1);
	CHECK(1, "1E100000000000000000000000000000000000000002", T__v_PR_INTEGER, -1);
	return 0;
}
