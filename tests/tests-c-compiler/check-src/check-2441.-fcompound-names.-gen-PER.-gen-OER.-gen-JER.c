/*
 * The body of a parameterized object or object set uses what its
 * own module does not export (X.680 13).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <A.h>

/* Encode, decode, and see that the DER encoding is kept */
static void
round_trip(const A_t *a) {
	static const enum asn_transfer_syntax syntax[] = {
		ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_BASIC_OER, ATS_JER,
		ATS_BASIC_XER };
	unsigned char der[128], buf[1024], again[128];
	asn_enc_rval_t er, ed;
	size_t i;

	ed = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_A, a, der, sizeof(der));
	assert(ed.encoded > 0);

	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		asn_dec_rval_t rv;
		A_t *back = 0;

		er = asn_encode_to_buffer(0, syntax[i], &asn_DEF_A, a, buf,
			sizeof(buf));
		assert(er.encoded > 0);
		rv = asn_decode(0, syntax[i], &asn_DEF_A, (void **)&back, buf,
			er.encoded);
		assert(rv.code == RC_OK);
		er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_A, back, again,
			sizeof(again));
		assert(er.encoded == ed.encoded);
		assert(!memcmp(again, der, ed.encoded));
		ASN_STRUCT_FREE(asn_DEF_A, back);
	}
}

static int
valid(const A_t *a) {
	return asn_check_constraints(&asn_DEF_A, a, 0, 0) == 0;
}

/* A with a flag, the object "obj" or one of "Set", which Ps also has */
static void
flag(asn_int_t id_value, int expected) {
	A_t a;
	memset(&a, 0, sizeof(a));
	a.id = id_value;
	a.v.present = A__v_PR_Flag;
	a.v.choice.Flag = 1;
	assert(valid(&a) == expected);
	if(expected) round_trip(&a);
}

int
main(void) {
	A_t a;

	flag(3, 1);	/* obj */
	flag(4, 1);	/* Set */
	flag(6, 1);
	flag(12, 1);	/* Braced: pn{12} */
	flag(8, 0);	/* in no set */

	memset(&a, 0, sizeof(a));
	a.id = 9;	/* Braced{9}: its &o is pn{9} */
	a.v.present = A__v_PR_INTEGER;
	a.v.choice.INTEGER = -2;
	assert(valid(&a));
	round_trip(&a);

	a.id = 10;	/* Word{BOOLEAN, 10}: "TYPE ID" */
	a.v.present = A__v_PR_BOOLEAN;
	a.v.choice.BOOLEAN = 1;
	assert(valid(&a));
	round_trip(&a);
	a.id = 9;
	assert(!valid(&a));

	memset(&a, 0, sizeof(a));
	a.id = 5;	/* po{5} */
	a.v.present =
		A__v_PR_SEQUENCE_a_Flag_b_INTEGER_DEFAULT_7_c_INTEGER_Small_d_INTEGER_7_10_e_CL_id_Set_;
#define	SEQ	a.v.choice.SEQUENCE_a_Flag_b_INTEGER_DEFAULT_7_c_INTEGER_Small_d_INTEGER_7_10_e_CL_id_Set_
	SEQ.a = 1;
	SEQ.c = 2;	/* Small */
	SEQ.d = 7;	/* low..10 */
	SEQ.e = 4;	/* Set */
	assert(valid(&a));
	round_trip(&a);
	SEQ.c = 3;
	assert(!valid(&a));
	SEQ.c = 1;
	SEQ.d = 6;
	assert(!valid(&a));
	SEQ.d = 10;
	SEQ.e = 4;
	assert(valid(&a));
	SEQ.e = 5;
	assert(!valid(&a));

	return 0;
}
