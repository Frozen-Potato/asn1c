/*
 * A BIT STRING value in an information object set keys the set: the object
 * values { a }, { a, b }, { }, '101'B, '0100'H and { d } of a field
 * &fl BIT STRING { a(0), b(1), c(2), d(9) }, and a value of a named BIT
 * STRING type given by reference, in a named bit list or as a bstring (X.680
 * 22.9 to 22.17). A key decoded in any codec selects the open type of its
 * object, however many trailing 0 bits the sender wrote: they are not part of
 * the value of a type with a NamedBitList (X.680 22.7, the NOTE of 22.18;
 * X.690 11.2.2, X.691 16.2, which encode the value without them). A key that
 * no object of a non-extensible set has is refused. See
 * 237-ios-bit-string-value-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <M.h>
#include <N.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};
#define	NSYNTAXES	(sizeof(syntaxes) / sizeof(syntaxes[0]))

/* Set the key bits: nbits bits from the octets in bits (bits_unused fits) */
static void
set_key(BIT_STRING_t *k, const char *bits, size_t size, int nbits) {
	k->buf = (uint8_t *)calloc(1, size + 1);
	assert(k->buf);
	memcpy(k->buf, bits, size);
	k->size = size;
	k->bits_unused = (int)(size * 8) - nbits;
}

static int
enc(const asn_TYPE_descriptor_t *td, const void *st,
    enum asn_transfer_syntax ats, uint8_t *buf, size_t sz, size_t *out) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, st, buf, sz);
	if(er.encoded < 0 || (size_t)er.encoded > sz) return -1;
	*out = (size_t)er.encoded;
	return 0;
}

/* Encode the structure in every syntax, decode it, compare, encode again. */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;
	for(i = 0; i < NSYNTAXES; i++) {
		uint8_t a[512], b[512];
		size_t na, nb;
		void *back = 0;
		asn_dec_rval_t dr;

		if(enc(td, st, syntaxes[i], a, sizeof(a), &na)) {
			fprintf(stderr, "syntax %d: encoding failed\n",
				(int)syntaxes[i]);
			exit(EXIT_FAILURE);
		}
		dr = asn_decode(0, syntaxes[i], td, &back, a, na);
		if(dr.code != RC_OK) {
			fprintf(stderr, "syntax %d: decoding failed (%d)\n",
				(int)syntaxes[i], (int)dr.code);
			exit(EXIT_FAILURE);
		}
		assert(td->op->compare_struct(td, st, back) == 0);
		if(enc(td, back, syntaxes[i], b, sizeof(b), &nb)
		   || nb != na || memcmp(a, b, na)) {
			fprintf(stderr, "syntax %d: re-encoding differs\n",
				(int)syntaxes[i]);
			exit(EXIT_FAILURE);
		}
		ASN_STRUCT_FREE(*td, back);
	}
}

/* Decode the BER of m and return what the key selected. */
static M_t *
via_ber(const M_t *m, enum asn_transfer_syntax ats) {
	uint8_t a[512];
	size_t na;
	M_t *back = 0;
	asn_dec_rval_t dr;

	assert(enc(&asn_DEF_M, m, ats, a, sizeof(a), &na) == 0);
	dr = asn_decode(0, ats, &asn_DEF_M, (void **)&back, a, na);
	assert(dr.code == RC_OK);
	return back;
}

static void
check_m(const char *bits, size_t size, int nbits, body_PR want) {
	size_t i;
	M_t m;

	memset(&m, 0, sizeof(m));
	set_key(&m.fl, bits, size, nbits);
	m.body.present = want;
	switch(want) {
	case body_PR_BOOLEAN: m.body.choice.BOOLEAN = 1; break;
	case body_PR_INTEGER_0_255_: m.body.choice.INTEGER_0_255_ = 200; break;
	case body_PR_OCTET_STRING_SIZE_1_4_:
		assert(OCTET_STRING_fromBuf(&m.body.choice.OCTET_STRING_SIZE_1_4_,
					    "hi", 2) == 0);
		break;
	case body_PR_UTF8String_SIZE_1_8_:
		assert(OCTET_STRING_fromBuf(&m.body.choice.UTF8String_SIZE_1_8_,
					    "abc", 3) == 0);
		break;
	case body_PR_NULL: break;
	case body_PR_SEQUENCE_x_INTEGER_0_7_:
		m.body.choice.SEQUENCE_x_INTEGER_0_7_.x = 5;
		break;
	default: assert(0);
	}
	roundtrip(&asn_DEF_M, &m);
	for(i = 0; i < NSYNTAXES; i++) {
		M_t *back = via_ber(&m, syntaxes[i]);
		assert(back->body.present == want);
		ASN_STRUCT_FREE(asn_DEF_M, back);
	}
	ASN_STRUCT_RESET(asn_DEF_M, &m);
}

/*
 * The key sent with trailing 0 bits added (or the bits as the object writes
 * them) still selects the object.
 */
static void
check_trailing(void) {
	/* { a } as the octet 80 with 7 unused bits, and with extra 0 bits */
	check_m("\x80", 1, 1, body_PR_BOOLEAN);
	check_m("\x80", 1, 8, body_PR_BOOLEAN);
	check_m("\x80\x00", 2, 16, body_PR_BOOLEAN);
	check_m("\x80\x00\x00", 3, 17, body_PR_BOOLEAN);
	/* { a, b } */
	check_m("\xc0", 1, 2, body_PR_INTEGER_0_255_);
	check_m("\xc0", 1, 5, body_PR_INTEGER_0_255_);
	check_m("\xc0\x00", 2, 12, body_PR_INTEGER_0_255_);
	/* { }, whatever its length */
	check_m("", 0, 0, body_PR_OCTET_STRING_SIZE_1_4_);
	check_m("\x00", 1, 3, body_PR_OCTET_STRING_SIZE_1_4_);
	check_m("\x00\x00", 2, 16, body_PR_OCTET_STRING_SIZE_1_4_);
	/* '101'B and the same with 0 bits after it */
	check_m("\xa0", 1, 3, body_PR_UTF8String_SIZE_1_8_);
	check_m("\xa0", 1, 8, body_PR_UTF8String_SIZE_1_8_);
	/* '0100'H: the one bit 7 */
	check_m("\x01", 1, 8, body_PR_NULL);
	check_m("\x01\x00", 2, 16, body_PR_NULL);
	/* { d }: the bit 9 */
	check_m("\x00\x40", 2, 10, body_PR_SEQUENCE_x_INTEGER_0_7_);
	check_m("\x00\x40", 2, 16, body_PR_SEQUENCE_x_INTEGER_0_7_);
}

/* The golden DER of { a } with BOOLEAN TRUE: [0] 07 80, [1] 01 01 ff */
static void
check_der(void) {
	static const uint8_t gold[] = {
		0x30, 0x09, 0x80, 0x02, 0x07, 0x80, 0xa1, 0x03, 0x01, 0x01, 0xff
	};
	M_t m;
	M_t *back = 0;
	uint8_t a[512];
	size_t na;
	asn_dec_rval_t dr;

	memset(&m, 0, sizeof(m));
	set_key(&m.fl, "\x80", 1, 1);
	m.body.present = body_PR_BOOLEAN;
	m.body.choice.BOOLEAN = 1;
	assert(enc(&asn_DEF_M, &m, ATS_DER, a, sizeof(a), &na) == 0);
	assert(na == sizeof(gold) && memcmp(a, gold, na) == 0);
	dr = asn_decode(0, ATS_DER, &asn_DEF_M, (void **)&back, gold,
			sizeof(gold));
	assert(dr.code == RC_OK);
	assert(back->body.present == body_PR_BOOLEAN);
	assert(back->body.choice.BOOLEAN != 0);
	ASN_STRUCT_FREE(asn_DEF_M, back);
	ASN_STRUCT_RESET(asn_DEF_M, &m);
}

static void
check_n(const char *bits, size_t size, int nbits, nbody_PR want, int good) {
	N_t n;
	N_t *back = 0;
	uint8_t a[512];
	size_t na;
	asn_dec_rval_t dr;
	char err[128];
	size_t errlen = sizeof(err);

	memset(&n, 0, sizeof(n));
	set_key(&n.nfl, bits, size, nbits);
	n.nbody.present = want;
	if(want == nbody_PR_INTEGER_0_15_) n.nbody.choice.INTEGER_0_15_ = 9;
	else n.nbody.choice.BOOLEAN = 1;
	if(good) {
		size_t i;
		assert(asn_check_constraints(&asn_DEF_N, &n, err, &errlen) == 0);
		roundtrip(&asn_DEF_N, &n);
		for(i = 0; i < NSYNTAXES; i++) {
			assert(enc(&asn_DEF_N, &n, syntaxes[i], a, sizeof(a),
				   &na) == 0);
			back = 0;
			dr = asn_decode(0, syntaxes[i], &asn_DEF_N,
					(void **)&back, a, na);
			assert(dr.code == RC_OK);
			assert(back->nbody.present == want);
			ASN_STRUCT_FREE(asn_DEF_N, back);
		}
	} else {
		/* The key of no object: not accepted by the constraint check */
		assert(asn_check_constraints(&asn_DEF_N, &n, err, &errlen) != 0);
	}
	ASN_STRUCT_RESET(asn_DEF_N, &n);
}

int
main(void) {
	check_trailing();
	check_der();
	/* The named type, by reference { a, b } and by { c } */
	check_n("\xc0", 1, 2, nbody_PR_INTEGER_0_15_, 1);
	check_n("\xc0\x00", 2, 16, nbody_PR_INTEGER_0_15_, 1);
	check_n("\x20", 1, 3, nbody_PR_BOOLEAN, 1);
	check_n("\x20", 1, 8, nbody_PR_BOOLEAN, 1);
	check_n("\x80", 1, 1, nbody_PR_BOOLEAN, 0);	/* { a }: no object */
	check_n("", 0, 0, nbody_PR_BOOLEAN, 0);		/* { }: no object */
	check_n("\x40", 1, 2, nbody_PR_BOOLEAN, 0);	/* { b }: no object */
	return 0;
}
