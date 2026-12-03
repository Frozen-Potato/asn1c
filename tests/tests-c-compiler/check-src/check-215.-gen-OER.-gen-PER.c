/*
 * A SET member governed by an information object class open type
 * (value C.&Value ({S}{@id}) inside SET { ... }) has the open type
 * machinery of a SEQUENCE: the <T>_<m>_PR union and the type selector, and
 * the decoders of every codec read it by the type its id selects (see
 * 215-set-open-type-OK.asn1).
 *
 * The members of a SET come in any order in BER and XER, and the canonical
 * order of the tags (PER, OER, DER) may put the open type before its id
 * (Field-Rev), so the open type is decoded after the other members.
 *
 * The expected octets were computed by hand from X.690, X.691 and X.696.
 * The module is AUTOMATIC TAGS: id [0], crit [1] IMPLICIT, value [2]
 * EXPLICIT (an open type is wrapped, X.680 25.3).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Field-Set.h>
#include <Field-Rev.h>
#include <Field-Mix.h>
#include <Fields.h>

struct vec {
	const uint8_t *buf;
	size_t size;
};
#define VEC(a)	{ a, sizeof(a) }

/*
 * Field-Set { id 2, crit ignore, value INTEGER 7 }
 * DER: SET 31 0B { [0] 80 01 02, [1] 81 01 01, [2] A2 03 { 02 01 07 } }
 *      (ENUMERATED ignore is 1; the tags are in ascending order).
 * UPER: id (0..65535) is 16 bits 0002, crit (3 values) 2 bits 01, then the
 *      open type, its length unaligned 01 and the INTEGER (0..255) in 8
 *      bits 07: 0000000000000010 01 00000001 00000111 = 00 02 40 41 C0.
 * APER: id is 2 octets 00 02; crit 2 bits 01 and the padding to the octet
 *      40 (the length of an open type is aligned); length 01; 07.
 * OER: id 2 octets 00 02, crit 1 octet 01, the open type 01 07.
 */
static const uint8_t set2_der[] = {
	0x31, 0x0b, 0x80, 0x01, 0x02, 0x81, 0x01, 0x01, 0xa2, 0x03, 0x02, 0x01,
	0x07
};
static const uint8_t set2_uper[] = { 0x00, 0x02, 0x40, 0x41, 0xc0 };
static const uint8_t set2_aper[] = { 0x00, 0x02, 0x40, 0x01, 0x07 };
static const uint8_t set2_oer[] = { 0x00, 0x02, 0x01, 0x01, 0x07 };
/* The same value in another order of the members (BER): the open type
 * before its id. */
static const uint8_t set2_ber_swapped[] = {
	0x31, 0x0b, 0xa2, 0x03, 0x02, 0x01, 0x07, 0x81, 0x01, 0x01, 0x80, 0x01,
	0x02
};
/* ... and with a constructed, indefinite length SET and open type wrapper */
static const uint8_t set2_ber_indef[] = {
	0x31, 0x80, 0xa2, 0x80, 0x02, 0x01, 0x07, 0x00, 0x00, 0x81, 0x01, 0x01,
	0x80, 0x01, 0x02, 0x00, 0x00
};
static const char set2_xer[] =
	"<Field-Set><id>2</id><crit><ignore/></crit>"
	"<value><INTEGER>7</INTEGER></value></Field-Set>";
static const char set2_xer_swapped[] =
	"<Field-Set><value><INTEGER>7</INTEGER></value>"
	"<crit><ignore/></crit><id>2</id></Field-Set>";

/*
 * Field-Set { id 3, crit notify, value "hi" }
 * DER: 31 0C 80 01 03 81 01 02 A2 04 { 0C 02 68 69 }
 * UPER: 0003, crit 10, the open type length 03 and the UTF8String (a length
 *      02 and "hi"): 0000000000000011 10 00000011 00000010 01101000
 *      01101001 = 00 03 80 C0 9A 1A 40.
 * APER: 00 03, 10 and the padding 80, length 03, UTF8String 02 68 69.
 * OER: 00 03, crit 02, open type 03 { 02 68 69 }.
 */
static const uint8_t set3_der[] = {
	0x31, 0x0c, 0x80, 0x01, 0x03, 0x81, 0x01, 0x02, 0xa2, 0x04, 0x0c, 0x02,
	0x68, 0x69
};
static const uint8_t set3_uper[] = {
	0x00, 0x03, 0x80, 0xc0, 0x9a, 0x1a, 0x40
};
static const uint8_t set3_aper[] = {
	0x00, 0x03, 0x80, 0x03, 0x02, 0x68, 0x69
};
static const uint8_t set3_oer[] = {
	0x00, 0x03, 0x02, 0x03, 0x02, 0x68, 0x69
};

/*
 * Field-Set { id 1, crit reject, value TRUE }
 * DER: 31 0B 80 01 01 81 01 00 A2 03 { 01 01 FF }
 * APER: 00 01, 00 (crit 00 and padding), 01 80 (BOOLEAN is the bit 1,
 * padded)
 */
static const uint8_t set1_der[] = {
	0x31, 0x0b, 0x80, 0x01, 0x01, 0x81, 0x01, 0x00, 0xa2, 0x03, 0x01, 0x01,
	0xff
};
static const uint8_t set1_aper[] = { 0x00, 0x01, 0x00, 0x01, 0x80 };

/*
 * Field-Rev { rid 2, rcrit ignore, rvalue INTEGER 7 }: the open type [0]
 * is the first in the canonical order of the tags, before its id [2].
 * DER: 31 0B A0 03 { 02 01 07 } 81 01 01 82 01 02
 * UPER: the open type 01 07, crit 01, id 0002: 00000001 00000111 01
 *      0000000000000010 = 01 07 40 00 80
 * APER: 01 07, crit 01 padded 40, id 00 02
 * OER: 01 07, 01, 00 02
 */
static const uint8_t rev2_der[] = {
	0x31, 0x0b, 0xa0, 0x03, 0x02, 0x01, 0x07, 0x81, 0x01, 0x01, 0x82, 0x01,
	0x02
};
static const uint8_t rev2_uper[] = { 0x01, 0x07, 0x40, 0x00, 0x80 };
static const uint8_t rev2_aper[] = { 0x01, 0x07, 0x40, 0x00, 0x02 };
static const uint8_t rev2_oer[] = { 0x01, 0x07, 0x01, 0x00, 0x02 };

/*
 * Field-Mix { n 5, mid 1, flag TRUE, mvalue TRUE }, note absent
 * DER: 31 0E 80 01 05 81 01 01 82 01 FF A3 03 { 01 01 FF }
 * UPER: the presence bit of note 0, n 0101, mid 16 bits, flag 1, the open
 *      type 01 80: 0 0101 0000000000000001 1 00000001 10000000 =
 *      28 00 0C 06 00
 * APER: 0 0101 and the padding 28, mid 00 01, flag 1 and the padding 80,
 *      01 80
 * OER: the preamble 00, n 05, mid 00 01, flag FF, the open type 01 FF
 */
static const uint8_t mix1_der[] = {
	0x31, 0x0e, 0x80, 0x01, 0x05, 0x81, 0x01, 0x01, 0x82, 0x01, 0xff, 0xa3,
	0x03, 0x01, 0x01, 0xff
};
static const uint8_t mix1_uper[] = { 0x28, 0x00, 0x0c, 0x06, 0x00 };
static const uint8_t mix1_aper[] = { 0x28, 0x00, 0x01, 0x80, 0x01, 0x80 };
static const uint8_t mix1_oer[] = {
	0x00, 0x05, 0x00, 0x01, 0xff, 0x01, 0xff
};
/*
 * Field-Mix { n 5, mid 2, flag FALSE, mvalue INTEGER 9, note "hi" }
 * DER: 31 12 80 01 05 81 01 02 82 01 00 A3 03 { 02 01 09 } 84 02 68 69
 * APER: 1 0101 padded A8, 00 02, flag 0 padded 00, open type 01 09,
 *      note 02 68 69
 * OER: preamble 80, 05, 00 02, 00, 01 09, 02 68 69
 */
static const uint8_t mix2_der[] = {
	0x31, 0x12, 0x80, 0x01, 0x05, 0x81, 0x01, 0x02, 0x82, 0x01, 0x00, 0xa3,
	0x03, 0x02, 0x01, 0x09, 0x84, 0x02, 0x68, 0x69
};
static const uint8_t mix2_aper[] = {
	0xa8, 0x00, 0x02, 0x00, 0x01, 0x09, 0x02, 0x68, 0x69
};
static const uint8_t mix2_oer[] = {
	0x80, 0x05, 0x00, 0x02, 0x00, 0x01, 0x09, 0x02, 0x68, 0x69
};

static void
expect(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *st, const struct vec *v, const char *what) {
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(0, syntax, td, st);
	if(!er.buffer || er.result.encoded != (ssize_t)v->size
	   || memcmp(er.buffer, v->buf, v->size)) {
		size_t i;
		fprintf(stderr, "%s %s: got %zd octets:", td->name, what,
			er.result.encoded);
		for(i = 0; er.buffer && er.result.encoded > 0
		    && i < (size_t)er.result.encoded; i++)
			fprintf(stderr, " %02x", ((uint8_t *)er.buffer)[i]);
		fprintf(stderr, "\n");
		assert(0);
	}
	free(er.buffer);
}

static void
expect_xer(asn_TYPE_descriptor_t *td, const void *st, const char *xer) {
	struct vec v;
	v.buf = (const uint8_t *)xer;
	v.size = strlen(xer);
	expect(td, ATS_CANONICAL_XER, st, &v, "CXER");
}

static void *
decode(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *buf, size_t size, const char *what) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, buf, size);
	/* the XER encoder ends the document with a newline */
	if(rv.code == RC_OK && syntax == ATS_BASIC_XER && rv.consumed < size
	   && ((const char *)buf)[size - 1] == '\n'
	   && rv.consumed == size - 1)
		rv.consumed = size;
	if(rv.code != RC_OK || rv.consumed != size) {
		fprintf(stderr, "%s %s: decode rc=%d consumed=%zu of %zu\n",
			td->name, what, rv.code, rv.consumed, size);
		assert(0);
	}
	return st;
}

static int
valid(asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen);
}

/* All the codecs: the value is encoded as expected and decodes back. */
static void
roundtrip_set(const Field_Set_t *in, const struct vec *der,
              const struct vec *uper, const struct vec *aper,
              const struct vec *oer, const char *xer) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Field_Set;
	Field_Set_t *out;

	assert(valid(td, in) == 0);
	expect(td, ATS_DER, in, der, "DER");
	expect(td, ATS_UNALIGNED_BASIC_PER, in, uper, "UPER");
	expect(td, ATS_ALIGNED_BASIC_PER, in, aper, "APER");
	expect(td, ATS_BASIC_OER, in, oer, "OER");
	expect_xer(td, in, xer);

	out = decode(td, ATS_BER, der->buf, der->size, "BER");
	assert(asn_DEF_Field_Set.op->compare_struct(td, in, out) == 0);
	assert(valid(td, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_UNALIGNED_BASIC_PER, uper->buf, uper->size, "UPER");
	assert(td->op->compare_struct(td, in, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_ALIGNED_BASIC_PER, aper->buf, aper->size, "APER");
	assert(td->op->compare_struct(td, in, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_BASIC_OER, oer->buf, oer->size, "OER");
	assert(td->op->compare_struct(td, in, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_BASIC_XER, xer, strlen(xer), "XER");
	assert(td->op->compare_struct(td, in, out) == 0);
	ASN_STRUCT_FREE(*td, out);
}

static void
check_set(void) {
	Field_Set_t s;
	struct vec der2 = VEC(set2_der), uper2 = VEC(set2_uper);
	struct vec aper2 = VEC(set2_aper), oer2 = VEC(set2_oer);
	struct vec der3 = VEC(set3_der), uper3 = VEC(set3_uper);
	struct vec aper3 = VEC(set3_aper), oer3 = VEC(set3_oer);
	struct vec der1 = VEC(set1_der), aper1 = VEC(set1_aper);
	const char xer3[] =
		"<Field-Set><id>3</id><crit><notify/></crit>"
		"<value><UTF8String>hi</UTF8String></value></Field-Set>";
	const char xer1[] =
		"<Field-Set><id>1</id><crit><reject/></crit>"
		"<value><BOOLEAN><true/></BOOLEAN></value></Field-Set>";
	Field_Set_t *out;

	memset(&s, 0, sizeof(s));
	s.id = 2;
	s.crit = Crit_ignore;
	s.value.present = value_PR_INTEGER_0_255_;
	s.value.choice.INTEGER_0_255_ = 7;
	ASN_SET_MKPRESENT(&s._presence_map, Field_Set_PR_id);
	ASN_SET_MKPRESENT(&s._presence_map, Field_Set_PR_crit);
	ASN_SET_MKPRESENT(&s._presence_map, Field_Set_PR_value);
	roundtrip_set(&s, &der2, &uper2, &aper2, &oer2, set2_xer);

	/* a different open type of the same set */
	memset(&s, 0, sizeof(s));
	s.id = 3;
	s.crit = Crit_notify;
	s.value.present = value_PR_UTF8String_SIZE_0_8_;
	assert(OCTET_STRING_fromString(&s.value.choice.UTF8String_SIZE_0_8_,
	                               "hi") == 0);
	ASN_SET_MKPRESENT(&s._presence_map, Field_Set_PR_id);
	ASN_SET_MKPRESENT(&s._presence_map, Field_Set_PR_crit);
	ASN_SET_MKPRESENT(&s._presence_map, Field_Set_PR_value);
	roundtrip_set(&s, &der3, &uper3, &aper3, &oer3, xer3);
	ASN_STRUCT_RESET(asn_DEF_Field_Set, &s);

	/* BOOLEAN: DER and APER (the bit-sized open type) */
	memset(&s, 0, sizeof(s));
	s.id = 1;
	s.crit = Crit_reject;
	s.value.present = value_PR_BOOLEAN;
	s.value.choice.BOOLEAN = 1;
	assert(valid(&asn_DEF_Field_Set, &s) == 0);
	expect(&asn_DEF_Field_Set, ATS_DER, &s, &der1, "DER");
	expect(&asn_DEF_Field_Set, ATS_ALIGNED_BASIC_PER, &s, &aper1, "APER");
	expect_xer(&asn_DEF_Field_Set, &s, xer1);
	out = decode(&asn_DEF_Field_Set, ATS_ALIGNED_BASIC_PER, aper1.buf,
	             aper1.size, "APER");
	assert(out->id == 1 && out->value.present == value_PR_BOOLEAN
	       && out->value.choice.BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_Field_Set, out);
}

/* BER and XER accept the members in any order. */
static void
check_order(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Field_Set;
	Field_Set_t *s;
	const char *xer_bad_order =
		"<Field-Set><crit><ignore/></crit><value><INTEGER>7</INTEGER>"
		"</value><id>2</id></Field-Set>";

	/* BER: the open type before its id, before and after the crit */
	s = decode(td, ATS_BER, set2_ber_swapped, sizeof(set2_ber_swapped),
	           "BER swapped");
	assert(s->id == 2 && s->crit == Crit_ignore
	       && s->value.present == value_PR_INTEGER_0_255_
	       && s->value.choice.INTEGER_0_255_ == 7);
	assert(valid(td, s) == 0);
	ASN_STRUCT_FREE(*td, s);

	s = decode(td, ATS_BER, set2_ber_indef, sizeof(set2_ber_indef),
	           "BER indefinite");
	assert(s->id == 2 && s->value.present == value_PR_INTEGER_0_255_
	       && s->value.choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(*td, s);

	/* XER: the same */
	s = decode(td, ATS_BASIC_XER, set2_xer_swapped,
	           strlen(set2_xer_swapped), "XER swapped");
	assert(s->id == 2 && s->crit == Crit_ignore
	       && s->value.present == value_PR_INTEGER_0_255_
	       && s->value.choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(*td, s);
	s = decode(td, ATS_BASIC_XER, xer_bad_order, strlen(xer_bad_order),
	           "XER swapped");
	assert(s->id == 2 && s->value.choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(*td, s);

	/* the open type appears twice, or an id not in the set */
	{
		static const uint8_t dup[] = {
			0x31, 0x10, 0xa2, 0x03, 0x02, 0x01, 0x07, 0xa2, 0x03,
			0x02, 0x01, 0x08, 0x81, 0x01, 0x01, 0x80, 0x01, 0x02
		};
		static const uint8_t unknown_id[] = {
			0x31, 0x0b, 0xa2, 0x03, 0x02, 0x01, 0x07, 0x81, 0x01,
			0x01, 0x80, 0x01, 0x09
		};
		static const uint8_t no_id[] = {
			0x31, 0x08, 0xa2, 0x03, 0x02, 0x01, 0x07, 0x81, 0x01,
			0x01
		};
		/* the id selects BOOLEAN, the value is an INTEGER */
		static const uint8_t wrong_type[] = {
			0x31, 0x0b, 0xa2, 0x03, 0x02, 0x01, 0x07, 0x81, 0x01,
			0x00, 0x80, 0x01, 0x01
		};
		const uint8_t *bad[] = { dup, unknown_id, no_id, wrong_type };
		size_t bad_size[] = { sizeof(dup), sizeof(unknown_id),
			sizeof(no_id), sizeof(wrong_type) };
		size_t i;
		for(i = 0; i < 4; i++) {
			void *st = 0;
			asn_dec_rval_t rv = asn_decode(0, ATS_BER, td, &st,
				bad[i], bad_size[i]);
			assert(rv.code == RC_FAIL);
			ASN_STRUCT_FREE(*td, st);
		}
	}
}

/* Data arriving in pieces: nothing is consumed until the SET is whole */
static void
check_chunks(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Field_Set;
	void *st = 0;
	size_t n;
	asn_dec_rval_t rv;

	for(n = 0; n < sizeof(set2_ber_swapped); n++) {
		rv = ber_decode(0, td, &st, set2_ber_swapped, n);
		assert(rv.code == RC_WMORE);
		assert(rv.consumed == 0);
	}
	rv = ber_decode(0, td, &st, set2_ber_swapped,
	                sizeof(set2_ber_swapped));
	assert(rv.code == RC_OK && rv.consumed == sizeof(set2_ber_swapped));
	assert(((Field_Set_t *)st)->id == 2
	       && ((Field_Set_t *)st)->value.choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(*td, st);

	st = 0;
	for(n = 0; n < sizeof(set2_oer); n++) {
		rv = oer_decode(0, td, &st, set2_oer, n);
		assert(rv.code == RC_WMORE);
		assert(rv.consumed == 0);
	}
	rv = oer_decode(0, td, &st, set2_oer, sizeof(set2_oer));
	assert(rv.code == RC_OK && rv.consumed == sizeof(set2_oer));
	assert(((Field_Set_t *)st)->id == 2
	       && ((Field_Set_t *)st)->value.choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(*td, st);

	st = 0;
	for(n = 0; n < strlen(set2_xer_swapped); n++) {
		rv = xer_decode(0, td, &st, set2_xer_swapped, n);
		assert(rv.code == RC_WMORE);
		assert(rv.consumed == 0);
	}
	rv = xer_decode(0, td, &st, set2_xer_swapped,
	                strlen(set2_xer_swapped));
	assert(rv.code == RC_OK && rv.consumed == strlen(set2_xer_swapped));
	assert(((Field_Set_t *)st)->value.choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(*td, st);
}

/* The constraint check: SET_constraint() applies the component relation. */
static void
check_constraints(void) {
	Field_Set_t s;

	memset(&s, 0, sizeof(s));
	s.id = 2;
	s.crit = Crit_ignore;
	s.value.present = value_PR_INTEGER_0_255_;
	s.value.choice.INTEGER_0_255_ = 7;
	assert(valid(&asn_DEF_Field_Set, &s) == 0);

	s.crit = Crit_reject;		/* not the crit of the id 2 */
	assert(valid(&asn_DEF_Field_Set, &s) != 0);
	s.crit = Crit_notify;
	assert(valid(&asn_DEF_Field_Set, &s) != 0);
	s.crit = Crit_ignore;
	assert(valid(&asn_DEF_Field_Set, &s) == 0);

	s.id = 9;			/* no object has it */
	assert(valid(&asn_DEF_Field_Set, &s) != 0);
	s.id = 1;			/* the crit of the id 1 is reject */
	assert(valid(&asn_DEF_Field_Set, &s) != 0);
	s.crit = Crit_reject;
	s.value.present = value_PR_BOOLEAN;
	s.value.choice.BOOLEAN = 1;
	assert(valid(&asn_DEF_Field_Set, &s) == 0);
}

static void
check_rev(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Field_Rev;
	Field_Rev_t r, *out;
	struct vec der = VEC(rev2_der), uper = VEC(rev2_uper);
	struct vec aper = VEC(rev2_aper), oer = VEC(rev2_oer);

	memset(&r, 0, sizeof(r));
	r.rid = 2;
	r.rcrit = Crit_ignore;
	r.rvalue.present = rvalue_PR_INTEGER_0_255_;
	r.rvalue.choice.INTEGER_0_255_ = 7;
	assert(valid(td, &r) == 0);
	expect(td, ATS_DER, &r, &der, "DER");
	expect(td, ATS_UNALIGNED_BASIC_PER, &r, &uper, "UPER");
	expect(td, ATS_ALIGNED_BASIC_PER, &r, &aper, "APER");
	expect(td, ATS_BASIC_OER, &r, &oer, "OER");

	out = decode(td, ATS_BER, der.buf, der.size, "BER");
	assert(td->op->compare_struct(td, &r, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_UNALIGNED_BASIC_PER, uper.buf, uper.size, "UPER");
	assert(td->op->compare_struct(td, &r, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_ALIGNED_BASIC_PER, aper.buf, aper.size, "APER");
	assert(td->op->compare_struct(td, &r, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_BASIC_OER, oer.buf, oer.size, "OER");
	assert(td->op->compare_struct(td, &r, out) == 0);
	ASN_STRUCT_FREE(*td, out);
}

static void
check_mix(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Field_Mix;
	Field_Mix_t m, *out;
	struct vec der1 = VEC(mix1_der), uper1 = VEC(mix1_uper);
	struct vec aper1 = VEC(mix1_aper), oer1 = VEC(mix1_oer);
	struct vec der2 = VEC(mix2_der), aper2 = VEC(mix2_aper);
	struct vec oer2 = VEC(mix2_oer);

	memset(&m, 0, sizeof(m));
	m.n = 5;
	m.mid = 1;
	m.flag = 1;
	m.mvalue.present = mvalue_PR_BOOLEAN;
	m.mvalue.choice.BOOLEAN = 1;
	assert(valid(td, &m) == 0);
	expect(td, ATS_DER, &m, &der1, "DER");
	expect(td, ATS_UNALIGNED_BASIC_PER, &m, &uper1, "UPER");
	expect(td, ATS_ALIGNED_BASIC_PER, &m, &aper1, "APER");
	expect(td, ATS_BASIC_OER, &m, &oer1, "OER");
	out = decode(td, ATS_UNALIGNED_BASIC_PER, uper1.buf, uper1.size, "UPER");
	assert(td->op->compare_struct(td, &m, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_BASIC_OER, oer1.buf, oer1.size, "OER");
	assert(td->op->compare_struct(td, &m, out) == 0);
	ASN_STRUCT_FREE(*td, out);

	/* with the OPTIONAL note, and another open type */
	memset(&m, 0, sizeof(m));
	m.n = 5;
	m.mid = 2;
	m.flag = 0;
	m.mvalue.present = mvalue_PR_INTEGER_0_255_;
	m.mvalue.choice.INTEGER_0_255_ = 9;
	m.note = (UTF8String_t *)calloc(1, sizeof(*m.note));
	assert(m.note);
	assert(OCTET_STRING_fromString(m.note, "hi") == 0);
	assert(valid(td, &m) == 0);
	expect(td, ATS_DER, &m, &der2, "DER");
	expect(td, ATS_ALIGNED_BASIC_PER, &m, &aper2, "APER");
	expect(td, ATS_BASIC_OER, &m, &oer2, "OER");
	out = decode(td, ATS_BER, der2.buf, der2.size, "BER");
	assert(td->op->compare_struct(td, &m, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_ALIGNED_BASIC_PER, aper2.buf, aper2.size, "APER");
	assert(td->op->compare_struct(td, &m, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_BASIC_OER, oer2.buf, oer2.size, "OER");
	assert(td->op->compare_struct(td, &m, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	ASN_STRUCT_RESET(*td, &m);
}

/* SETs in a SEQUENCE OF: the decoders return to the container */
static void
check_container(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Fields;
	Fields_t f;
	Field_Set_t *a, *b, *out;
	asn_encode_to_new_buffer_result_t er;
	Fields_t *fo;

	memset(&f, 0, sizeof(f));
	a = (Field_Set_t *)calloc(1, sizeof(*a));
	b = (Field_Set_t *)calloc(1, sizeof(*b));
	assert(a && b);
	a->id = 2;
	a->crit = Crit_ignore;
	a->value.present = value_PR_INTEGER_0_255_;
	a->value.choice.INTEGER_0_255_ = 7;
	b->id = 1;
	b->crit = Crit_reject;
	b->value.present = value_PR_BOOLEAN;
	b->value.choice.BOOLEAN = 0;
	assert(ASN_SEQUENCE_ADD(&f.list, a) == 0);
	assert(ASN_SEQUENCE_ADD(&f.list, b) == 0);
	assert(valid(td, &f) == 0);

	{
		enum asn_transfer_syntax syn[] = {
			ATS_DER, ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER,
			ATS_ALIGNED_BASIC_PER, ATS_BASIC_XER
		};
		size_t i;
		for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
			er = asn_encode_to_new_buffer(0, syn[i], td, &f);
			assert(er.buffer && er.result.encoded > 0);
			fo = (Fields_t *)decode(td,
				syn[i] == ATS_DER ? ATS_BER : syn[i], er.buffer,
				(size_t)er.result.encoded, "container");
			assert(fo->list.count == 2);
			out = fo->list.array[0];
			assert(out->id == 2 && out->value.choice.INTEGER_0_255_ == 7);
			out = fo->list.array[1];
			assert(out->id == 1 && out->value.present == value_PR_BOOLEAN
			       && out->value.choice.BOOLEAN == 0);
			ASN_STRUCT_FREE(*td, fo);
			free(er.buffer);
		}
	}
	ASN_STRUCT_RESET(*td, &f);
}

int
main(void) {
	check_set();
	check_order();
	check_chunks();
	check_constraints();
	check_rev();
	check_mix();
	check_container();
	return 0;
}
