/*
 * An OPTIONAL open type member of a SEQUENCE or a SET is a pointer in the
 * C structure (struct sval { ... } *sval), as its member table entry
 * (ATF_POINTER) says: NULL when absent, allocated by the decoders, freed
 * with the structure (see 219-optional-open-type-OK.asn1).
 *
 * The module is AUTOMATIC TAGS: id [0], crit [1] IMPLICIT, the open type [2]
 * EXPLICIT (an open type is wrapped, X.680 25.3). The expected octets were
 * computed by hand from X.690, X.691 and X.696.
 *
 * Absent, id 2 crit ignore (1):
 *   DER 30 06 80 01 02 81 01 01 (SET: 31 06 ...)
 *   UPER: the presence bit 0, id (0..65535) 16 bits 0002, crit 2 bits 01:
 *     0 0000000000000010 01 = 00 01 20
 *   APER: 0 and the padding 00, id 00 02, crit 01 padded 40
 *   OER: the preamble 00, id 00 02, crit 01
 * Present, id 2, INTEGER (0..255) 7:
 *   DER 30 0B 80 01 02 81 01 01 A2 03 { 02 01 07 }
 *   UPER: 1 0000000000000010 01, the open type length 01 and 07
 *     = 80 01 20 20 E0
 *   APER: 1 padded 80, 00 02, crit 01 padded 40, length 01, 07
 *   OER: preamble 80, 00 02, 01, 01 07
 * Present, id 1, crit reject (0), BOOLEAN TRUE:
 *   DER 30 0B 80 01 01 81 01 00 A2 03 { 01 01 FF }
 *   UPER: 1 0000000000000001 00, length 01, the octet 80
 *     = 80 00 80 30 00
 *   APER: 80, 00 01, crit 00 padded 00, length 01, 80
 *   OER: preamble 80, 00 01, 00, 01 FF
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Opt-Seq.h>
#include <Opt-Set.h>
#include <Mand-Seq.h>

struct vec {
	const uint8_t *buf;
	size_t size;
};
#define VEC(a)	{ a, sizeof(a) }

/* the SEQUENCE */
static const uint8_t s_abs_der[] = { 0x30, 0x06, 0x80, 0x01, 0x02, 0x81, 0x01, 0x01 };
static const uint8_t s_abs_uper[] = { 0x00, 0x01, 0x20 };
static const uint8_t s_abs_aper[] = { 0x00, 0x00, 0x02, 0x40 };
static const uint8_t s_abs_oer[] = { 0x00, 0x00, 0x02, 0x01 };
static const uint8_t s_int_der[] = {
	0x30, 0x0b, 0x80, 0x01, 0x02, 0x81, 0x01, 0x01, 0xa2, 0x03, 0x02, 0x01, 0x07
};
static const uint8_t s_int_uper[] = { 0x80, 0x01, 0x20, 0x20, 0xe0 };
static const uint8_t s_int_aper[] = { 0x80, 0x00, 0x02, 0x40, 0x01, 0x07 };
static const uint8_t s_int_oer[] = { 0x80, 0x00, 0x02, 0x01, 0x01, 0x07 };
static const uint8_t s_bool_der[] = {
	0x30, 0x0b, 0x80, 0x01, 0x01, 0x81, 0x01, 0x00, 0xa2, 0x03, 0x01, 0x01, 0xff
};
static const uint8_t s_bool_uper[] = { 0x80, 0x00, 0x80, 0x30, 0x00 };
static const uint8_t s_bool_aper[] = { 0x80, 0x00, 0x01, 0x00, 0x01, 0x80 };
static const uint8_t s_bool_oer[] = { 0x80, 0x00, 0x01, 0x00, 0x01, 0xff };

/* the SET: the same in the canonical order, the tag SET */
static const uint8_t t_abs_der[] = { 0x31, 0x06, 0x80, 0x01, 0x02, 0x81, 0x01, 0x01 };
static const uint8_t t_int_der[] = {
	0x31, 0x0b, 0x80, 0x01, 0x02, 0x81, 0x01, 0x01, 0xa2, 0x03, 0x02, 0x01, 0x07
};
static const uint8_t t_bool_der[] = {
	0x31, 0x0b, 0x80, 0x01, 0x01, 0x81, 0x01, 0x00, 0xa2, 0x03, 0x01, 0x01, 0xff
};

static const char s_abs_xer[] =
	"<Opt-Seq><id>2</id><crit><ignore/></crit></Opt-Seq>";
static const char s_int_xer[] =
	"<Opt-Seq><id>2</id><crit><ignore/></crit>"
	"<sval><INTEGER>7</INTEGER></sval></Opt-Seq>";
static const char s_bool_xer[] =
	"<Opt-Seq><id>1</id><crit><reject/></crit>"
	"<sval><BOOLEAN><true/></BOOLEAN></sval></Opt-Seq>";
static const char t_abs_xer[] =
	"<Opt-Set><tid>2</tid><tcrit><ignore/></tcrit></Opt-Set>";
static const char t_int_xer[] =
	"<Opt-Set><tid>2</tid><tcrit><ignore/></tcrit>"
	"<tval><INTEGER>7</INTEGER></tval></Opt-Set>";
static const char t_bool_xer[] =
	"<Opt-Set><tid>1</tid><tcrit><reject/></tcrit>"
	"<tval><BOOLEAN><true/></BOOLEAN></tval></Opt-Set>";

static void
expect(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *st, const uint8_t *buf, size_t size, const char *what) {
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(0, syntax, td, st);
	if(!er.buffer || er.result.encoded != (ssize_t)size
	   || memcmp(er.buffer, buf, size)) {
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

/* The value encodes as expected in every codec and decodes back equal. */
static void
all_codecs(asn_TYPE_descriptor_t *td, const void *in,
           const struct vec *der, const struct vec *uper,
           const struct vec *aper, const struct vec *oer, const char *xer) {
	void *out;

	assert(valid(td, in) == 0);
	expect(td, ATS_DER, in, der->buf, der->size, "DER");
	expect(td, ATS_UNALIGNED_BASIC_PER, in, uper->buf, uper->size, "UPER");
	expect(td, ATS_ALIGNED_BASIC_PER, in, aper->buf, aper->size, "APER");
	expect(td, ATS_BASIC_OER, in, oer->buf, oer->size, "OER");
	{
		struct vec x;
		x.buf = (const uint8_t *)xer;
		x.size = strlen(xer);
		expect(td, ATS_CANONICAL_XER, in, x.buf, x.size, "CXER");
	}

	out = decode(td, ATS_BER, der->buf, der->size, "BER");
	assert(td->op->compare_struct(td, in, out) == 0);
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
check_seq(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Opt_Seq;
	Opt_Seq_t s, *o;
	struct vec der, uper, aper, oer;

	/* absent */
	memset(&s, 0, sizeof(s));
	s.id = 2;
	s.crit = Crit_ignore;
	der.buf = s_abs_der; der.size = sizeof(s_abs_der);
	uper.buf = s_abs_uper; uper.size = sizeof(s_abs_uper);
	aper.buf = s_abs_aper; aper.size = sizeof(s_abs_aper);
	oer.buf = s_abs_oer; oer.size = sizeof(s_abs_oer);
	all_codecs(td, &s, &der, &uper, &aper, &oer, s_abs_xer);
	o = (Opt_Seq_t *)decode(td, ATS_BER, der.buf, der.size, "BER");
	assert(o->sval == NULL);
	ASN_STRUCT_FREE(*td, o);

	/* present, id 2: INTEGER */
	memset(&s, 0, sizeof(s));
	s.id = 2;
	s.crit = Crit_ignore;
	s.sval = (struct sval *)calloc(1, sizeof(*s.sval));
	assert(s.sval);
	s.sval->present = sval_PR_INTEGER_0_255_;
	s.sval->choice.INTEGER_0_255_ = 7;
	der.buf = s_int_der; der.size = sizeof(s_int_der);
	uper.buf = s_int_uper; uper.size = sizeof(s_int_uper);
	aper.buf = s_int_aper; aper.size = sizeof(s_int_aper);
	oer.buf = s_int_oer; oer.size = sizeof(s_int_oer);
	all_codecs(td, &s, &der, &uper, &aper, &oer, s_int_xer);
	o = (Opt_Seq_t *)decode(td, ATS_ALIGNED_BASIC_PER, aper.buf, aper.size,
	                        "APER");
	assert(o->id == 2 && o->sval
	       && o->sval->present == sval_PR_INTEGER_0_255_
	       && o->sval->choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(*td, o);
	ASN_STRUCT_RESET(*td, &s);

	/* present, id 1: BOOLEAN */
	memset(&s, 0, sizeof(s));
	s.id = 1;
	s.crit = Crit_reject;
	s.sval = (struct sval *)calloc(1, sizeof(*s.sval));
	assert(s.sval);
	s.sval->present = sval_PR_BOOLEAN;
	s.sval->choice.BOOLEAN = 1;
	der.buf = s_bool_der; der.size = sizeof(s_bool_der);
	uper.buf = s_bool_uper; uper.size = sizeof(s_bool_uper);
	aper.buf = s_bool_aper; aper.size = sizeof(s_bool_aper);
	oer.buf = s_bool_oer; oer.size = sizeof(s_bool_oer);
	all_codecs(td, &s, &der, &uper, &aper, &oer, s_bool_xer);
	o = (Opt_Seq_t *)decode(td, ATS_BASIC_OER, oer.buf, oer.size, "OER");
	assert(o->id == 1 && o->sval && o->sval->present == sval_PR_BOOLEAN
	       && o->sval->choice.BOOLEAN);
	ASN_STRUCT_FREE(*td, o);
	ASN_STRUCT_RESET(*td, &s);
}

static void
check_set(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Opt_Set;
	Opt_Set_t s, *o;
	struct vec der, uper, aper, oer;

	/* absent: the PER and OER octets of the SEQUENCE (the tags are in
	 * the order of the members) */
	memset(&s, 0, sizeof(s));
	s.tid = 2;
	s.tcrit = Crit_ignore;
	ASN_SET_MKPRESENT(&s._presence_map, Opt_Set_PR_tid);
	ASN_SET_MKPRESENT(&s._presence_map, Opt_Set_PR_tcrit);
	der.buf = t_abs_der; der.size = sizeof(t_abs_der);
	uper.buf = s_abs_uper; uper.size = sizeof(s_abs_uper);
	aper.buf = s_abs_aper; aper.size = sizeof(s_abs_aper);
	oer.buf = s_abs_oer; oer.size = sizeof(s_abs_oer);
	all_codecs(td, &s, &der, &uper, &aper, &oer, t_abs_xer);
	o = (Opt_Set_t *)decode(td, ATS_BER, der.buf, der.size, "BER");
	assert(o->tval == NULL);
	ASN_STRUCT_FREE(*td, o);

	memset(&s, 0, sizeof(s));
	s.tid = 2;
	s.tcrit = Crit_ignore;
	s.tval = (struct tval *)calloc(1, sizeof(*s.tval));
	assert(s.tval);
	s.tval->present = tval_PR_INTEGER_0_255_;
	s.tval->choice.INTEGER_0_255_ = 7;
	ASN_SET_MKPRESENT(&s._presence_map, Opt_Set_PR_tid);
	ASN_SET_MKPRESENT(&s._presence_map, Opt_Set_PR_tcrit);
	ASN_SET_MKPRESENT(&s._presence_map, Opt_Set_PR_tval);
	der.buf = t_int_der; der.size = sizeof(t_int_der);
	uper.buf = s_int_uper; uper.size = sizeof(s_int_uper);
	aper.buf = s_int_aper; aper.size = sizeof(s_int_aper);
	oer.buf = s_int_oer; oer.size = sizeof(s_int_oer);
	all_codecs(td, &s, &der, &uper, &aper, &oer, t_int_xer);
	o = (Opt_Set_t *)decode(td, ATS_UNALIGNED_BASIC_PER, uper.buf, uper.size,
	                        "UPER");
	assert(o->tid == 2 && o->tval
	       && o->tval->present == tval_PR_INTEGER_0_255_
	       && o->tval->choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(*td, o);
	ASN_STRUCT_RESET(*td, &s);

	memset(&s, 0, sizeof(s));
	s.tid = 1;
	s.tcrit = Crit_reject;
	s.tval = (struct tval *)calloc(1, sizeof(*s.tval));
	assert(s.tval);
	s.tval->present = tval_PR_BOOLEAN;
	s.tval->choice.BOOLEAN = 1;
	ASN_SET_MKPRESENT(&s._presence_map, Opt_Set_PR_tid);
	ASN_SET_MKPRESENT(&s._presence_map, Opt_Set_PR_tcrit);
	ASN_SET_MKPRESENT(&s._presence_map, Opt_Set_PR_tval);
	der.buf = t_bool_der; der.size = sizeof(t_bool_der);
	uper.buf = s_bool_uper; uper.size = sizeof(s_bool_uper);
	aper.buf = s_bool_aper; aper.size = sizeof(s_bool_aper);
	oer.buf = s_bool_oer; oer.size = sizeof(s_bool_oer);
	all_codecs(td, &s, &der, &uper, &aper, &oer, t_bool_xer);
	ASN_STRUCT_RESET(*td, &s);
}

/* A mandatory open type stays in the structure */
static void
check_mandatory(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Mand_Seq;
	Mand_Seq_t m, *o;
	/* mid [0] 2, mval [1] EXPLICIT INTEGER 7 */
	static const uint8_t der[] = {
		0x30, 0x08, 0x80, 0x01, 0x02, 0xa1, 0x03, 0x02, 0x01, 0x07
	};

	memset(&m, 0, sizeof(m));
	m.mid = 2;
	m.mval.present = mval_PR_INTEGER_0_255_;
	m.mval.choice.INTEGER_0_255_ = 7;
	assert(valid(td, &m) == 0);
	expect(td, ATS_DER, &m, der, sizeof(der), "DER");
	o = (Mand_Seq_t *)decode(td, ATS_BER, der, sizeof(der), "BER");
	assert(td->op->compare_struct(td, &m, o) == 0);
	ASN_STRUCT_FREE(*td, o);
}

/* Truncated or wrong data: the decoders fail and leave nothing allocated */
static void
check_bad(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Opt_Seq;
	/* the id selects BOOLEAN, the value is an INTEGER */
	static const uint8_t wrong_type[] = {
		0x30, 0x0b, 0x80, 0x01, 0x01, 0x81, 0x01, 0x00, 0xa2, 0x03,
		0x02, 0x01, 0x07
	};
	/* an id of no object: the type of the open type is unknown */
	static const uint8_t unknown_id[] = {
		0x30, 0x0b, 0x80, 0x01, 0x09, 0x81, 0x01, 0x01, 0xa2, 0x03,
		0x02, 0x01, 0x07
	};
	struct {
		enum asn_transfer_syntax syn;
		const uint8_t *buf;
		size_t size;
	} t[] = {
		{ ATS_BER, wrong_type, sizeof(wrong_type) },
		{ ATS_BER, unknown_id, sizeof(unknown_id) },
		{ ATS_BER, s_int_der, sizeof(s_int_der) },
		{ ATS_BASIC_OER, s_int_oer, sizeof(s_int_oer) },
		{ ATS_UNALIGNED_BASIC_PER, s_int_uper, sizeof(s_int_uper) },
		{ ATS_ALIGNED_BASIC_PER, s_int_aper, sizeof(s_int_aper) },
	};
	size_t i, n;

	for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
		for(n = 0; n < t[i].size; n++) {
			void *st = 0;
			asn_dec_rval_t rv =
				asn_decode(0, t[i].syn, td, &st, t[i].buf, n);
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(*td, st);
		}
	}
	for(i = 0; i < 2; i++) {
		void *st = 0;
		asn_dec_rval_t rv = asn_decode(0, t[i].syn, td, &st, t[i].buf,
		                               t[i].size);
		assert(rv.code == RC_FAIL);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	check_seq();
	check_set();
	check_mandatory();
	check_bad();
	return 0;
}
