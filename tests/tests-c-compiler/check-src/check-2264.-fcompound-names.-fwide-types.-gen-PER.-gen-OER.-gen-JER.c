#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Narrow.h>
#include <Both.h>

static int
valid(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(td, st, err, &len) == 0;
}

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
	ATS_BASIC_OER, ATS_BASIC_XER, ATS_JER
};

static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;

	assert(valid(td, st));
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

/* A value whose identifier no row has: the encoding, which the encoder
 * makes of the alternative given, is not decoded */
static void
no_row(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;

	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		uint8_t buf[512];
		void *back = 0;
		asn_enc_rval_t er;
		asn_dec_rval_t rv;

		er = asn_encode_to_buffer(0, syntax[i], td, st, buf,
		                          sizeof(buf));
		if(er.encoded < 0) continue;
		assert(er.encoded < (ssize_t)sizeof(buf));
		rv = asn_decode(0, syntax[i], td, &back, buf, er.encoded);
		if(rv.code == RC_OK) {
			printf("%s syntax %d: decoded\n", td->name,
			       (int)syntax[i]);
			assert(!"no row");
		}
		ASN_STRUCT_FREE(*td, back);
		back = 0;
	}
}

/* Octets worked by hand */
static void
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax s,
       const void *data, size_t size, int good) {
	void *back = 0;
	asn_dec_rval_t rv = asn_decode(0, s, td, &back, data, size);
	if((rv.code == RC_OK) != good) {
		printf("%s syntax %d: code %d\n", td->name, (int)s, (int)rv.code);
		assert(!"decode");
	}
	ASN_STRUCT_FREE(*td, back);
}
#define TEXT(s) s, sizeof(s) - 1

int
main(void) {
	/* a REAL of the object set is of base 10 (X.680 21): ISO 6093 NR3 */
#define SET(to, v) assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)&(to), "\x03" #v "E+0", -1) == 0)
#define LONG(to, v) assert(asn_long2INTEGER(&(to), v) == 0)
	Narrow_t n;
	Both_t b;

	memset(&n, 0, sizeof(n));
	n.a = 1;
	n.x.present = Narrow__x_PR_BOOLEAN;
	n.x.choice.BOOLEAN = 1;
	round_trip(&asn_DEF_Narrow, &n);
	n.a = 5;	/* no row has it */
	no_row(&asn_DEF_Narrow, &n);
	n.a = (float)0.1;	/* 0.1 of the set is no float */
	n.x.present = Narrow__x_PR_NULL;
	no_row(&asn_DEF_Narrow, &n);

	memset(&b, 0, sizeof(b));
	assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)&b.p, "\x03" "1.E-1", -1) == 0);
	b.y.present = Both__y_PR_NULL;
	b.a = 2;
	b.x.present = Both__x_PR_INTEGER;
	LONG(b.x.choice.INTEGER, 7);
	round_trip(&asn_DEF_Both, &b);
	ASN_STRUCT_RESET(asn_DEF_Both, &b);

	/* DER: { a 1, x BOOLEAN TRUE } and a 5, which no row has */
	decode(&asn_DEF_Narrow, ATS_DER,
	       TEXT("\x30\x0a\x80\x03\x80\x00\x01\xa1\x03\x01\x01\xff"), 1);
	decode(&asn_DEF_Narrow, ATS_DER,
	       TEXT("\x30\x0a\x80\x03\x80\x00\x05\xa1\x03\x01\x01\xff"), 0);
	decode(&asn_DEF_Narrow, ATS_BASIC_XER,
	       TEXT("<Narrow><a>2</a><x><INTEGER>7</INTEGER></x></Narrow>"), 1);
	decode(&asn_DEF_Narrow, ATS_BASIC_XER,
	       TEXT("<Narrow><a>5</a><x><INTEGER>7</INTEGER></x></Narrow>"), 0);
	printf("2264: OK\n");
	return 0;
}
