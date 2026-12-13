/*
 * WITH COMPONENTS and WITH COMPONENT (X.680 51.8) do not change any encoding
 * (X.691 10.3.18, X.696 8.2): BER, DER, UPER, APER, OER, XER and JER give the
 * same octets for a type and its subtype, a decoder accepts a value that the
 * constraint does not allow, and asn_check_constraints() refuses it. See
 * 430-inner-codecs-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>
#include <TC.h>
#include <CC.h>
#include <SC.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

typedef struct { uint8_t buf[512]; size_t n; } ob_t;

static int
enc(ob_t *o, const asn_TYPE_descriptor_t *td, const void *p, int how) {
	asn_enc_rval_t er;
	memset(o, 0, sizeof(*o));
	switch(how) {
	case 0: er = der_encode_to_buffer(td, p, o->buf, sizeof(o->buf)); break;
	case 1: er = uper_encode_to_buffer(td, 0, p, o->buf, sizeof(o->buf)); break;
	case 2: er = aper_encode_to_buffer(td, 0, p, o->buf, sizeof(o->buf)); break;
	case 3: er = oer_encode_to_buffer(td, 0, p, o->buf, sizeof(o->buf)); break;
	case 4: er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, p, o->buf, sizeof(o->buf)); break;
	default: er = asn_encode_to_buffer(0, ATS_JER, td, p, o->buf, sizeof(o->buf)); break;
	}
	assert(er.encoded > 0);
	o->n = (size_t)er.encoded;
	return 0;
}

/* the same value as the type and as its subtype encodes to the same octets */
#define	SAME(TD1, TD2, P)	do {					\
	int how;							\
	for(how = 0; how < 6; how++) {					\
		ob_t o1, o2;						\
		if(how == 4) continue;	/* XER has the type name */	\
		enc(&o1, &(TD1), (P), how);				\
		enc(&o2, &(TD2), (P), how);				\
		assert(o1.n == o2.n && memcmp(o1.buf, o2.buf, o1.n) == 0);\
	}								\
} while(0)

int
main(void) {
	T_t t;
	asn_int_t b = 3;
	IA5String_t c;
	CC_t cc;
	SC_t sc;
	asn_int_t one = 1, three = 3, nine = 9;
	asn_dec_rval_t rv;
	ob_t o;
	TC_t *dec = 0;

	memset(&t, 0, sizeof(t));
	memset(&c, 0, sizeof(c));
	c.buf = (uint8_t *)"xy"; c.size = 2;
	t.a = 15;
	t.b = &b;
	t.c = &c;
	assert(chk(&asn_DEF_TC, &t) == 0);
	SAME(asn_DEF_T, asn_DEF_TC, &t);

	/* A value of T that TC does not allow still encodes the same way */
	t.a = 50;
	assert(chk(&asn_DEF_T, &t) == 0);
	assert(chk(&asn_DEF_TC, &t) != 0);
	SAME(asn_DEF_T, asn_DEF_TC, &t);
	enc(&o, &asn_DEF_T, &t, 1);
	rv = uper_decode_complete(0, &asn_DEF_TC, (void **)&dec, o.buf, o.n);
	assert(rv.code == RC_OK);
	assert(dec && dec->a == 50);		/* the decoder does not check */
	assert(chk(&asn_DEF_TC, dec) != 0);	/* the check does */
	ASN_STRUCT_FREE(asn_DEF_TC, dec);
	dec = 0;
	enc(&o, &asn_DEF_T, &t, 5);
	rv = asn_decode(0, ATS_JER, &asn_DEF_TC, (void **)&dec, o.buf, o.n);
	assert(rv.code == RC_OK);
	assert(chk(&asn_DEF_TC, dec) != 0);
	ASN_STRUCT_FREE(asn_DEF_TC, dec);
	dec = 0;

	memset(&cc, 0, sizeof(cc));
	cc.present = CH_PR_i;
	cc.choice.i = 2;
	assert(chk(&asn_DEF_CC, &cc) == 0);
	SAME(asn_DEF_CH, asn_DEF_CC, &cc);
	cc.choice.i = 5;
	assert(chk(&asn_DEF_CC, &cc) != 0);
	SAME(asn_DEF_CH, asn_DEF_CC, &cc);

	memset(&sc, 0, sizeof(sc));
	assert(asn_sequence_add(&sc.list, &one) == 0);
	assert(asn_sequence_add(&sc.list, &three) == 0);
	assert(chk(&asn_DEF_SC, &sc) == 0);
	SAME(asn_DEF_SO, asn_DEF_SC, &sc);
	assert(asn_sequence_add(&sc.list, &nine) == 0);
	assert(chk(&asn_DEF_SC, &sc) != 0);
	SAME(asn_DEF_SO, asn_DEF_SC, &sc);
	free(sc.list.array);

	printf("check-430 done\n");
	return 0;
}
