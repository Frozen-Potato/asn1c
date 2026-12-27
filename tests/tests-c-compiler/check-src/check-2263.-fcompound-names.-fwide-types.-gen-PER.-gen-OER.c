#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <TR1.h>
#include <TI1.h>
#include <TR2.h>
#include <TI2.h>
#include <TS.h>

static int
valid(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(td, st, err, &len) == 0;
}

static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st) {
	static const enum asn_transfer_syntax syntax[] = {
		ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
		ATS_BASIC_OER, ATS_BASIC_XER
	};
	size_t i;

	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		uint8_t buf[512];
		void *back = 0;
		asn_enc_rval_t er;
		asn_dec_rval_t rv;

		er = asn_encode_to_buffer(0, syntax[i], td, st, buf,
		                          sizeof(buf));
		assert(er.encoded > 0 && er.encoded < (ssize_t)sizeof(buf));
		rv = asn_decode(0, syntax[i], td, &back, buf, er.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		assert(valid(td, back));
		ASN_STRUCT_FREE(*td, back);
	}
}

static void
set_int(INTEGER_t *to, long v) {
	assert(asn_long2INTEGER(to, v) == 0);
}

static void
set_real(REAL_t *to, double v) {
	/* the value written in the object set is of base 10 (X.680 21):
	 * ISO 6093 NR3 */
	char text[32];
	int n = snprintf(text, sizeof(text), "\x03%.1fE+0", v);
	assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)to, text, n) == 0);
}

int
main(void) {
	TR1_t s1;
	TI1_t s2;
	TR2_t s3;
	TR2_t s4;
	TI2_t s5;
	TI2_t s6;
	TS_t ts;
	static const uint8_t zero[] = { 0x00 };
	static const uint8_t oid[] = { 0x2A, 0x03 };
	static const uint8_t roid[] = { 0x01, 0x02, 0x03 };
	static const uint8_t bmp[] = { 0x00, 0x61 };

	memset(&s1, 0, sizeof(s1));
	set_real(&s1.r, 2);
	set_int(&s1.n, 2);
	s1.v.present = TR1__v_PR_BOOLEAN;
	assert(valid(&asn_DEF_TR1, &s1));
	round_trip(&asn_DEF_TR1, &s1);
	/* a value which no row has, in either column */
	set_real(&s1.r, 2 + 20);
	assert(!valid(&asn_DEF_TR1, &s1));
	set_real(&s1.r, 2);
	set_int(&s1.n, 2 + 20);
	assert(!valid(&asn_DEF_TR1, &s1));
	ASN_STRUCT_RESET(asn_DEF_TR1, &s1);

	memset(&s2, 0, sizeof(s2));
	set_real(&s2.r, 3);
	set_int(&s2.n, 3);
	s2.v.present = TI1__v_PR_BOOLEAN;
	assert(valid(&asn_DEF_TI1, &s2));
	round_trip(&asn_DEF_TI1, &s2);
	/* a value which no row has, in either column */
	set_real(&s2.r, 3 + 20);
	assert(!valid(&asn_DEF_TI1, &s2));
	set_real(&s2.r, 3);
	set_int(&s2.n, 3 + 20);
	assert(!valid(&asn_DEF_TI1, &s2));
	ASN_STRUCT_RESET(asn_DEF_TI1, &s2);

	memset(&s3, 0, sizeof(s3));
	set_real(&s3.r, 4);
	set_int(&s3.n, 5);
	s3.v.present = TR2__v_PR_BOOLEAN;
	assert(valid(&asn_DEF_TR2, &s3));
	round_trip(&asn_DEF_TR2, &s3);
	/* a value which no row has, in either column */
	set_real(&s3.r, 4 + 20);
	assert(!valid(&asn_DEF_TR2, &s3));
	set_real(&s3.r, 4);
	set_int(&s3.n, 5 + 20);
	assert(!valid(&asn_DEF_TR2, &s3));
	ASN_STRUCT_RESET(asn_DEF_TR2, &s3);

	memset(&s4, 0, sizeof(s4));
	set_real(&s4.r, 5);
	set_int(&s4.n, 4);
	s4.v.present = TR2__v_PR_NULL;
	assert(valid(&asn_DEF_TR2, &s4));
	round_trip(&asn_DEF_TR2, &s4);
	/* a value which no row has, in either column */
	set_real(&s4.r, 5 + 20);
	assert(!valid(&asn_DEF_TR2, &s4));
	set_real(&s4.r, 5);
	set_int(&s4.n, 4 + 20);
	assert(!valid(&asn_DEF_TR2, &s4));
	ASN_STRUCT_RESET(asn_DEF_TR2, &s4);

	memset(&s5, 0, sizeof(s5));
	set_real(&s5.r, 7);
	set_int(&s5.n, 6);
	s5.v.present = TI2__v_PR_BOOLEAN;
	assert(valid(&asn_DEF_TI2, &s5));
	round_trip(&asn_DEF_TI2, &s5);
	/* a value which no row has, in either column */
	set_real(&s5.r, 7 + 20);
	assert(!valid(&asn_DEF_TI2, &s5));
	set_real(&s5.r, 7);
	set_int(&s5.n, 6 + 20);
	assert(!valid(&asn_DEF_TI2, &s5));
	ASN_STRUCT_RESET(asn_DEF_TI2, &s5);

	memset(&s6, 0, sizeof(s6));
	set_real(&s6.r, 6);
	set_int(&s6.n, 7);
	s6.v.present = TI2__v_PR_NULL;
	assert(valid(&asn_DEF_TI2, &s6));
	round_trip(&asn_DEF_TI2, &s6);
	/* a value which no row has, in either column */
	set_real(&s6.r, 6 + 20);
	assert(!valid(&asn_DEF_TI2, &s6));
	set_real(&s6.r, 6);
	set_int(&s6.n, 7 + 20);
	assert(!valid(&asn_DEF_TI2, &s6));
	ASN_STRUCT_RESET(asn_DEF_TI2, &s6);

	memset(&ts, 0, sizeof(ts));
	set_int(&ts.n, 1);
	assert(OCTET_STRING_fromBuf(&ts.o, (const char *)zero, 1) == 0);
	ts.b.buf = calloc(1, 1);
	assert(ts.b.buf);
	ts.b.size = 1;
	assert(OCTET_STRING_fromBuf(&ts.i, "a", 1) == 0);
	assert(OCTET_STRING_fromBuf(&ts.u, "a", 1) == 0);
	assert(OCTET_STRING_fromBuf(&ts.m, (const char *)bmp, 2) == 0);
	assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)&ts.d, (const char *)oid, 2) == 0);
	assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)&ts.e, (const char *)roid, 3) == 0);
	assert(valid(&asn_DEF_TS, &ts));
	round_trip(&asn_DEF_TS, &ts);
	/* each column has its own value: another one is refused */
	assert(OCTET_STRING_fromBuf(&ts.m, "ab", 2) == 0);
	assert(!valid(&asn_DEF_TS, &ts));
	assert(OCTET_STRING_fromBuf(&ts.m, (const char *)bmp, 2) == 0);
	assert(OCTET_STRING_fromBuf(&ts.i, "b", 1) == 0);
	assert(!valid(&asn_DEF_TS, &ts));
	ASN_STRUCT_RESET(asn_DEF_TS, &ts);

	printf("2263: OK\n");
	return 0;
}
