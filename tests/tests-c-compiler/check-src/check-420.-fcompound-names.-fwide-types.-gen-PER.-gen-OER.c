/*
 * With -fwide-types a composite identifier with a REAL member written in base
 * 2 with an exponent beyond 40000 ({ mantissa 1, base 2, exponent 50000 },
 * 2^-100000, 2^1000000) selects its own object by its wire form (X.680 21.3
 * NOTE, X.681 9.7), and the member (0..1E500000) is judged by the exact value
 * M x 2^E. See 420-real-composite-id-base2-huge-exponent-OK.asn1.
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

/* base 2 content octets, sign 0, exponent in three octets: m x 2^e */
static void
bin2(REAL_t *r, int e, unsigned m) {
	uint8_t o[5];
	o[0] = 0x82;
	o[1] = (uint8_t)((e >> 16) & 0xff);
	o[2] = (uint8_t)((e >> 8) & 0xff);
	o[3] = (uint8_t)(e & 0xff);
	o[4] = (uint8_t)m;
	r->buf = (uint8_t *)MALLOC(6);
	assert(r->buf);
	memcpy(r->buf, o, 5);
	r->buf[5] = 0;
	r->size = 5;
}

static T_t *
mk(long a, int e, unsigned m, const char *dtext, int present) {
	T_t *t = (T_t *)calloc(1, sizeof(*t));
	assert(t && asn_long2INTEGER(&t->id.a, a) == 0);
	if(dtext) dec(&t->id.r, dtext);
	else bin2(&t->id.r, e, m);
	setv(t, present);
	return t;
}

#define	CHECKB(a, e, m, present, want)					\
	do {								\
		T_t *t = mk(a, e, m, 0, present);			\
		SELECT(t, want);					\
		ASN_STRUCT_FREE(asn_DEF_T, t);				\
	} while(0)
#define	CHECKD(a, text, present, want)					\
	do {								\
		T_t *t = mk(a, 0, 0, text, present);			\
		SELECT(t, want);					\
		ASN_STRUCT_FREE(asn_DEF_T, t);				\
	} while(0)

int
main(void) {
	/* 2^50000, 2^49999, 3 x 2^-100000, 2^1000000 (two's complement exponent) */
	CHECKB(1, 50000, 1, T__v_PR_NULL, T__v_PR_NULL);
	CHECKB(1, 49999, 1, T__v_PR_BOOLEAN, T__v_PR_BOOLEAN);
	CHECKB(1, -100000, 3, T__v_PR_INTEGER, T__v_PR_INTEGER);
	CHECKB(1, 1000000, 1, T__v_PR_OCTET_STRING, T__v_PR_OCTET_STRING);
	CHECKD(2, "1.5", T__v_PR_UTF8String, T__v_PR_UTF8String);
	/* 2^50001, 2^-100000 and 2^1000001 are in no object */
	CHECKB(1, 50001, 1, T__v_PR_NULL, -1);
	CHECKB(1, -100000, 1, T__v_PR_NULL, -1);
	CHECKB(1, 1000001, 1, T__v_PR_NULL, -1);
	/* 2^1000000 with another identifier a: no object */
	CHECKB(2, 1000000, 1, T__v_PR_NULL, -1);
	return 0;
}
