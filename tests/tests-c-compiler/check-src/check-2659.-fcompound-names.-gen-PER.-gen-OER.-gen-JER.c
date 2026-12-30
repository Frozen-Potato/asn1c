/*
 * The types of 2659-named-bits-size-OK.asn1: a SIZE of a BIT STRING with a
 * NamedBitList (X.680 22.7).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <T10.h>
#include <T11.h>

static int failed;

/* `bits` bits, of which only number `one` is 1 (none if it is -1) */
static void
expect(int line, const asn_TYPE_descriptor_t *td, int bits, int one,
	int want) {
	uint8_t buf[8];
	BIT_STRING_t st;

	memset(buf, 0, sizeof(buf));
	memset(&st, 0, sizeof(st));
	if(one >= 0) buf[one / 8] |= 0x80 >> (one % 8);
	st.buf = buf;
	st.size = (bits + 7) / 8;
	st.bits_unused = 8 * st.size - bits;
	if((asn_check_constraints(td, &st, 0, 0) == 0) != want) {
		fprintf(stderr, "line %d: %s: %s\n", line, td->name,
			want ? "refused" : "accepted");
		failed = 1;
	}
}
#define	OK(type, bits, one)	expect(__LINE__, &asn_DEF_##type, bits, one, 1)
#define	BAD(type, bits, one)	expect(__LINE__, &asn_DEF_##type, bits, one, 0)

int
main(void) {
	const asn_TYPE_descriptor_t *types[] = {
		&asn_DEF_T1, &asn_DEF_T2, &asn_DEF_T3, &asn_DEF_T4,
		&asn_DEF_T5, &asn_DEF_T6, &asn_DEF_T7, &asn_DEF_T8,
		&asn_DEF_T9, &asn_DEF_T10, &asn_DEF_T11 };
	static uint8_t bits[3] = { 0x80, 0, 0 };
	T7_t t7;
	T8_t t8;
	unsigned i, k;

	OK(T1, 0, -1);
	OK(T1, 3, 1);
	OK(T1, 20, -1);
	OK(T1, 20, 8);
	BAD(T1, 20, 9);
	OK(T2, 1, 0);
	OK(T2, 12, 5);
	BAD(T2, 12, 6);
	OK(T3, 3, 2);	/* 5 bits */
	OK(T3, 30, 5);
	BAD(T3, 30, 6);
	OK(T4, 16, 6);
	BAD(T4, 16, 7);
	OK(T5, 0, -1);
	OK(T5, 40, 39);
	OK(T6, 0, -1);
	OK(T6, 9, -1);
	BAD(T6, 9, 0);
	OK(T9, 5, 2);
	BAD(T9, 5, 3);
	OK(T10, 3, 1);
	BAD(T10, 20, 9);
	BAD(T11, 3, 1);
	BAD(T11, 20, 8);
	OK(T11, 6, 1);

	memset(&t7, 0, sizeof(t7));
	t7.m.buf = bits;
	t7.m.size = 3;
	assert(asn_check_constraints(&asn_DEF_T7, &t7, 0, 0) == 0);
	bits[0] = 0x08;		/* bit 4: five bits */
	assert(asn_check_constraints(&asn_DEF_T7, &t7, 0, 0) != 0);
	memset(&t8, 0, sizeof(t8));
	t8.m.buf = bits;
	t8.m.size = 3;
	bits[0] = 0x20;
	assert(asn_check_constraints(&asn_DEF_T8, &t8, 0, 0) == 0);
	bits[0] = 0x10;
	assert(asn_check_constraints(&asn_DEF_T8, &t8, 0, 0) != 0);

	/* what each encoding writes is read back as a value of the type */
	for(k = 0; k < 6; k++) {
		static const enum asn_transfer_syntax syntax[] = { ATS_DER,
			ATS_UNALIGNED_CANONICAL_PER, ATS_CANONICAL_OER,
			ATS_CANONICAL_XER, ATS_BASIC_XER, ATS_JER };
		uint8_t one[2] = { 0, 0 };
		BIT_STRING_t v;

		/* twelve bits for a SIZE(6): more than permitted */
		one[0] = 0x04;
		memset(&v, 0, sizeof(v));
		v.buf = one;
		v.size = 2;
		v.bits_unused = 4;
		for(i = 0; i < 2; i++) {
			char out[200];
			asn_enc_rval_t er;
			asn_dec_rval_t rv;
			void *st = 0;

			er = asn_encode_to_buffer(0, syntax[k], &asn_DEF_T2,
				&v, out, sizeof(out));
			assert(er.encoded >= 0);
			rv = asn_decode(0, syntax[k], &asn_DEF_T2, &st, out,
				er.encoded);
			assert(rv.code == RC_OK);
			assert(asn_check_constraints(&asn_DEF_T2, st, 0, 0)
				== 0);
			ASN_STRUCT_FREE(asn_DEF_T2, st);
			/* one bit: fewer */
			one[0] = 0x80;
			v.size = 1;
			v.bits_unused = 7;
		}
	}

	for(k = 0; k < sizeof(types) / sizeof(types[0]); k++) {
		for(i = 0; i < 100; i++) {
			void *st = 0;

			if(asn_random_fill(types[k], &st, 100)
			   || asn_check_constraints(types[k], st, 0, 0)) {
				fprintf(stderr, "%s: not filled\n",
					types[k]->name);
				failed = 1;
				ASN_STRUCT_FREE(*types[k], st);
				break;
			}
			ASN_STRUCT_FREE(*types[k], st);
		}
	}

	assert(!failed);
	return 0;
}
