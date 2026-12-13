/*
 * The mantissa of a REAL value { mantissa M, base B, exponent E } is any
 * integer (X.680 21.5): a mantissa of more than 18 digits (it was refused) is
 * read in a DEFAULT and in the identifier of an object. A base 10 value is
 * its digits and a base 2 value is its odd mantissa and exponent (X.680 21.3
 * NOTE, 21.8). See 391-real-braces-long-mantissa-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Rec.h>
#include <Seq.h>

static int
accepted(const Seq_t *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(&asn_DEF_Seq, st, errbuf, &errlen) == 0;
}

static void
setid_nr3(Seq_t *st, const char *nr3) {
	size_t n = strlen(nr3) + 1;
	memset(&st->id, 0, sizeof(st->id));
	st->id.buf = calloc(n + 1, 1);
	assert(st->id.buf);
	st->id.buf[0] = 0x03;
	memcpy(st->id.buf + 1, nr3, n - 1);
	st->id.size = n;
}

static void
setid_octets(Seq_t *st, const uint8_t *o, size_t n) {
	memset(&st->id, 0, sizeof(st->id));
	st->id.buf = calloc(n + 1, 1);
	assert(st->id.buf);
	memcpy(st->id.buf, o, n);
	st->id.size = n;
}

int
main(void) {
	static const uint8_t two70p1[] = { 0x80, 0x00, 0x40, 0, 0, 0, 0, 0, 0, 0, 1 };
	static const uint8_t two70[] = { 0x80, 0x00, 0x40, 0, 0, 0, 0, 0, 0, 0, 0 };
	Rec_t *rec = 0;
	const char *empty = "<Rec></Rec>";
	asn_dec_rval_t rv;
	uint8_t der[64];
	asn_enc_rval_t er;
	Seq_t s;

	/* the DEFAULTs */
	rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_Rec, (void **)&rec, empty,
	                strlen(empty));
	assert(rv.code == RC_OK && rec && rec->a && rec->b && rec->c && rec->e && rec->f);
	assert(asn_REAL_equals_decimal(rec->a, "123456789012345678901234567890E-5"));
	assert(!asn_REAL_equals_decimal(rec->a, "123456789012345678901234567891E-5"));
	assert(asn_REAL_equals_decimal(rec->b, "-1000000000000000000001E2"));
	/* beyond a double: its digits, not PLUS-INFINITY */
	assert(asn_REAL_equals_decimal(rec->e, "1E400"));
	assert(asn_REAL_equals_decimal(rec->f, "12345678901234567890123E1000"));
	/* 2^70 x 2^-70 is the base 2 number 1 */
	assert(asn_REAL_is_base2(rec->c));
	/* all three are their DEFAULTs: nothing is encoded */
	er = der_encode_to_buffer(&asn_DEF_Rec, rec, der, sizeof(der));
	assert(er.encoded == 2 && der[0] == 0x30 && der[1] == 0);
	assert(asn_REAL_set_decimal(rec->a, "123456789012345678901234567891E-5",
	                            33) == 0);
	er = der_encode_to_buffer(&asn_DEF_Rec, rec, der, sizeof(der));
	assert(er.encoded > 2);
	ASN_STRUCT_FREE(asn_DEF_Rec, rec);

	/* the objects of the table */
	memset(&s, 0, sizeof(s));
	s.v.present = v_PR_BOOLEAN;
	s.v.choice.BOOLEAN = 1;
	setid_nr3(&s, "12345678901234567890123456789.E1");
	assert(accepted(&s));
	free(s.id.buf);
	setid_nr3(&s, "123456789012345678901234567891.E+0");
	assert(!accepted(&s));
	s.v.present = v_PR_NULL;
	assert(accepted(&s));
	free(s.id.buf);
	setid_nr3(&s, "123456789012345678901234567892.E+0");
	assert(!accepted(&s));
	free(s.id.buf);
	/* the base 2 object: 2^70 + 1 and 2^70 are two numbers */
	s.v.present = v_PR_INTEGER;
	memset(&s.v.choice, 0, sizeof(s.v.choice));
	assert(asn_int642INTEGER(&s.v.choice.INTEGER, 1) == 0);
	setid_octets(&s, two70p1, sizeof(two70p1));
	assert(accepted(&s));
	free(s.id.buf);
	setid_octets(&s, two70, sizeof(two70));
	assert(!accepted(&s));
	free(s.id.buf);
	free(s.v.choice.INTEGER.buf);
	return 0;
}
