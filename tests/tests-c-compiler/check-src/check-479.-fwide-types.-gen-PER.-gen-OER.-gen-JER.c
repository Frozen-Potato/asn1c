/*
 * Wide INTEGER DEFAULT values (beyond 64 bits, negative < INT64_MIN,
 * 64-bit values > 32-bit long, inside SEQUENCE, SET, and CHOICE).
 * See 479-wide-default-integer-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <WideSeq.h>
#include <WideSet.h>
#include <WideChoice.h>

static int
set_bytes(INTEGER_t *dst, const uint8_t *src, size_t n) {
	dst->buf = MALLOC(n);
	if(!dst->buf) return -1;
	memcpy(dst->buf, src, n);
	dst->size = n;
	return 0;
}

static void
check_roundtrip(const asn_TYPE_descriptor_t *td, const void *src,
		enum asn_transfer_syntax syn) {
	uint8_t buf[1024];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	void *dec = NULL;

	er = asn_encode_to_buffer(0, syn, td, src, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, syn, td, &dec, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(dec != NULL);
	assert(td->op->compare_struct(td, src, dec) == 0);
	ASN_STRUCT_FREE(*td, dec);
}

static void
check_all_codecs(const asn_TYPE_descriptor_t *td, const void *src) {
	check_roundtrip(td, src, ATS_DER);
	check_roundtrip(td, src, ATS_CANONICAL_OER);
	check_roundtrip(td, src, ATS_UNALIGNED_CANONICAL_PER);
	check_roundtrip(td, src, ATS_ALIGNED_CANONICAL_PER);
	check_roundtrip(td, src, ATS_CANONICAL_XER);
	check_roundtrip(td, src, ATS_JER);
}

int
main(void) {
	/* 123456789012345678901234567890 in minimal two's-complement big-endian */
	static const uint8_t exp_posBig[] = {
		0x01, 0x8e, 0xe9, 0x0f, 0xf6, 0xc3, 0x73, 0xe0,
		0xee, 0x4e, 0x3f, 0x0a, 0xd2
	};
	/* -18446744073709551617 = -(2^64 + 1) */
	static const uint8_t exp_negBig[] = {
		0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
	};
	/* 5000000000 = 0x012a05f200 */
	static const uint8_t exp_mid64[] = {
		0x01, 0x2a, 0x05, 0xf2, 0x00
	};
	static const uint8_t exp_zero[] = { 0x00 };
	static const uint8_t exp_min64[] = {
		0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
	};
	static const uint8_t exp_maxU64[] = {
		0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff
	};

	WideSeq_t empty_seq;
	WideSeq_t dfl_seq;
	WideSeq_t *dec_seq = NULL;
	uint8_t der_empty[64];
	uint8_t der_dfl[256];
	asn_enc_rval_t er1, er2;
	asn_dec_rval_t dr;

	memset(&empty_seq, 0, sizeof(empty_seq));
	memset(&dfl_seq, 0, sizeof(dfl_seq));

	/* Allocate DEFAULT values explicitly into dfl_seq */
	dfl_seq.posBig = CALLOC(1, sizeof(*dfl_seq.posBig));
	dfl_seq.negBig = CALLOC(1, sizeof(*dfl_seq.negBig));
	dfl_seq.mid64  = CALLOC(1, sizeof(*dfl_seq.mid64));
	dfl_seq.zero   = CALLOC(1, sizeof(*dfl_seq.zero));
	dfl_seq.min64  = CALLOC(1, sizeof(*dfl_seq.min64));
	dfl_seq.maxU64 = CALLOC(1, sizeof(*dfl_seq.maxU64));
	assert(set_bytes(dfl_seq.posBig, exp_posBig, sizeof(exp_posBig)) == 0);
	assert(set_bytes(dfl_seq.negBig, exp_negBig, sizeof(exp_negBig)) == 0);
	assert(set_bytes(dfl_seq.mid64,  exp_mid64,  sizeof(exp_mid64))  == 0);
	assert(set_bytes(dfl_seq.zero,   exp_zero,   sizeof(exp_zero))   == 0);
	assert(set_bytes(dfl_seq.min64,  exp_min64,  sizeof(exp_min64))  == 0);
	assert(set_bytes(dfl_seq.maxU64, exp_maxU64, sizeof(exp_maxU64)) == 0);

	/* DER must omit every member equal to its DEFAULT */
	er1 = der_encode_to_buffer(&asn_DEF_WideSeq, &empty_seq,
				   der_empty, sizeof(der_empty));
	er2 = der_encode_to_buffer(&asn_DEF_WideSeq, &dfl_seq,
				   der_dfl, sizeof(der_dfl));
	assert(er1.encoded == 2);
	assert(er2.encoded == er1.encoded);
	assert(memcmp(der_empty, der_dfl, (size_t)er1.encoded) == 0);

	/* Decoding absent DEFAULTs must install the exact values */
	dr = ber_decode(0, &asn_DEF_WideSeq, (void **)&dec_seq,
			der_empty, (size_t)er1.encoded);
	assert(dr.code == RC_OK);
	assert(dec_seq != NULL);
	assert(dec_seq->posBig && dec_seq->negBig && dec_seq->mid64);
	assert(dec_seq->zero && dec_seq->min64 && dec_seq->maxU64);
	assert(INTEGER_compare(&asn_DEF_INTEGER, dec_seq->posBig, dfl_seq.posBig) == 0);
	assert(INTEGER_compare(&asn_DEF_INTEGER, dec_seq->negBig, dfl_seq.negBig) == 0);
	assert(INTEGER_compare(&asn_DEF_INTEGER, dec_seq->mid64,  dfl_seq.mid64)  == 0);
	assert(INTEGER_compare(&asn_DEF_INTEGER, dec_seq->zero,   dfl_seq.zero)   == 0);
	assert(INTEGER_compare(&asn_DEF_INTEGER, dec_seq->min64,  dfl_seq.min64)  == 0);
	assert(INTEGER_compare(&asn_DEF_INTEGER, dec_seq->maxU64, dfl_seq.maxU64) == 0);
	ASN_STRUCT_FREE(asn_DEF_WideSeq, dec_seq);

	/* All codecs round-trip with DEFAULT values present */
	check_all_codecs(&asn_DEF_WideSeq, &dfl_seq);

	/* Non-default values must NOT be omitted and must round-trip */
	assert(asn_int642INTEGER(dfl_seq.posBig, 42) == 0);
	assert(asn_int642INTEGER(dfl_seq.negBig, -42) == 0);
	check_all_codecs(&asn_DEF_WideSeq, &dfl_seq);
	ASN_STRUCT_RESET(asn_DEF_WideSeq, &dfl_seq);

	/* SET with wide INTEGER DEFAULTs */
	{
		WideSet_t s;
		WideSet_t *ds = NULL;
		uint8_t sbuf[64];
		asn_enc_rval_t ser;
		memset(&s, 0, sizeof(s));
		ser = der_encode_to_buffer(&asn_DEF_WideSet, &s, sbuf, sizeof(sbuf));
		assert(ser.encoded == 2);
		dr = ber_decode(0, &asn_DEF_WideSet, (void **)&ds,
				sbuf, (size_t)ser.encoded);
		assert(dr.code == RC_OK && ds != NULL);
		assert(ds->a && ds->b);
		assert(ds->a->size == sizeof(exp_posBig)
		       && memcmp(ds->a->buf, exp_posBig, sizeof(exp_posBig)) == 0);
		assert(ds->b->size == sizeof(exp_negBig)
		       && memcmp(ds->b->buf, exp_negBig, sizeof(exp_negBig)) == 0);
		check_all_codecs(&asn_DEF_WideSet, ds);
		ASN_STRUCT_FREE(asn_DEF_WideSet, ds);
	}

	/* CHOICE containing a SEQUENCE with wide INTEGER DEFAULTs */
	{
		WideChoice_t ch;
		memset(&ch, 0, sizeof(ch));
		ch.present = WideChoice_PR_seq;
		ch.choice.seq.posBig = CALLOC(1, sizeof(*ch.choice.seq.posBig));
		assert(set_bytes(ch.choice.seq.posBig, exp_posBig, sizeof(exp_posBig)) == 0);
		check_all_codecs(&asn_DEF_WideChoice, &ch);
		ASN_STRUCT_RESET(asn_DEF_WideChoice, &ch);
	}

	return 0;
}
