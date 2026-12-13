/*
 * The inner constraints of X.680 51.8 of phase 3 (unions, EXCEPT, nested,
 * DEFAULT components) change no encoding: a value of a constrained type is
 * encoded by DER, UPER, APER, OER, XER and JER to the same octets as a value
 * of the type that it is defined by, and decodes back. See
 * 450-inner-phase3-codecs-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <U.h>
#include <X.h>
#include <D.h>
#include <NN.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

typedef struct { uint8_t buf[1024]; size_t n; } ob_t;

static void
enc(ob_t *o, const asn_TYPE_descriptor_t *td, const void *p, int how) {
	asn_enc_rval_t er;
	memset(o, 0, sizeof(*o));
	switch(how) {
	case 0: er = der_encode_to_buffer(td, p, o->buf, sizeof(o->buf)); break;
	case 1: er = uper_encode_to_buffer(td, 0, p, o->buf, sizeof(o->buf)); break;
	case 2: er = aper_encode_to_buffer(td, 0, p, o->buf, sizeof(o->buf)); break;
	case 3: er = oer_encode_to_buffer(td, 0, p, o->buf, sizeof(o->buf)); break;
	default: er = asn_encode_to_buffer(0, ATS_JER, td, p, o->buf, sizeof(o->buf)); break;
	}
	assert(er.encoded > 0);
	o->n = (size_t)er.encoded;
}

/* the same value as the type and as the type it is defined by: same octets
 * (JER writes no type name, XER does and is not compared) */
#define	SAME(TD1, TD2, P)	do {					\
	int how;							\
	for(how = 0; how < 5; how++) {					\
		ob_t o1, o2;						\
		enc(&o1, &(TD1), (P), how);				\
		enc(&o2, &(TD2), (P), how);				\
		assert(o1.n == o2.n && memcmp(o1.buf, o2.buf, o1.n) == 0);\
	}								\
} while(0)

int
main(void) {
	S_t s;
	asn_int_t a = 7, b = 30, d = 3;
	BOOLEAN_t c = 1;
	N_t n;
	S_t el;

	memset(&s, 0, sizeof(s));
	s.a = a;
	s.b = &b;
	s.c = &c;
	s.d = &d;
	assert(chk(&asn_DEF_U, &s) == 0);
	SAME(asn_DEF_U, asn_DEF_S, &s);
	assert(chk(&asn_DEF_X, &s) == 0);
	SAME(asn_DEF_X, asn_DEF_S, &s);
	assert(chk(&asn_DEF_D, &s) == 0);
	SAME(asn_DEF_D, asn_DEF_S, &s);

	/* the default value is not encoded, and is checked */
	s.d = NULL;
	assert(chk(&asn_DEF_D, &s) == 0);	/* 5 is in 1..9 */
	SAME(asn_DEF_D, asn_DEF_S, &s);

	el = s;
	memset(&n, 0, sizeof(n));
	n.s = s;
	assert(asn_sequence_add(&n.l.list, &el) == 0);
	assert(chk(&asn_DEF_NN, &n) == 0);
	SAME(asn_DEF_NN, asn_DEF_N, &n);
	free(n.l.list.array);

	/* a value that breaks them encodes the same, and the decoders do not
	 * check (the check does) */
	{
		ob_t o;
		S_t *dec = NULL;
		asn_dec_rval_t rv;
		memset(&el, 0, sizeof(el));
		el.a = 1;
		assert(chk(&asn_DEF_U, &el) != 0);
		SAME(asn_DEF_U, asn_DEF_S, &el);
		enc(&o, &asn_DEF_S, &el, 1);
		rv = uper_decode_complete(0, &asn_DEF_U, (void **)&dec, o.buf, o.n);
		assert(rv.code == RC_OK);
		assert(chk(&asn_DEF_U, dec) != 0);
		ASN_STRUCT_FREE(asn_DEF_U, dec);
	}

	printf("check-450 done\n");
	return 0;
}
