#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <T1611.h>
#include <Tagged.h>
#include <Restricted.h>
#include <S.h>
#include <O.h>
#include <Clash.h>

/*
 * EXTERNAL (KNOWN-ISSUES row 558). The bytes were worked out from
 * X.690 8.18.1, X.691 29.1 and 29.9, X.696 26, and agree with asn1tools for
 * the octet-aligned and arbitrary choices.
 */

enum codec { DER, UPER, APER, OER, XER, JER, NCODECS };
static const enum asn_transfer_syntax syntax[NCODECS] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};
static const char *const name[NCODECS] = {
	"DER", "UPER", "APER", "OER", "XER", "JER"
};

static ssize_t
encode(enum codec c, asn_TYPE_descriptor_t *td, const void *st, uint8_t **out) {
	asn_encode_to_new_buffer_result_t r
		= asn_encode_to_new_buffer(NULL, syntax[c], td, st);
	*out = r.buffer;
	if(r.result.encoded < 0) {
		free(r.buffer);
		*out = NULL;
	}
	return r.result.encoded;
}

static void *
decode(enum codec c, asn_TYPE_descriptor_t *td, const void *buf, size_t size) {
	void *st = NULL;
	asn_dec_rval_t rv = asn_decode(NULL, syntax[c], td, &st, buf, size);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return NULL;
	}
	return st;
}

/* Every codec but those in (fails): encode, decode, compare, encode again */
static void
round_trip(asn_TYPE_descriptor_t *td, const void *st, unsigned fails) {
	enum codec c;
	char err[256];
	size_t errlen = sizeof(err);

	assert(asn_check_constraints(td, st, err, &errlen) == 0);
	for(c = DER; c < NCODECS; c++) {
		uint8_t *buf, *again;
		void *got;
		ssize_t n = encode(c, td, st, &buf), m;

		if(fails & (1u << c)) {
			assert(n < 0);
			continue;
		}
		if(n < 0) {
			fprintf(stderr, "%s: %s encode failed\n", td->name, name[c]);
			assert(n >= 0);
		}
		got = decode(c, td, buf, (size_t)n);
		if(!got) {
			fprintf(stderr, "%s: %s decode failed\n", td->name, name[c]);
			assert(got);
		}
		assert(td->op->compare_struct(td, st, got) == 0);
		m = encode(c, td, got, &again);
		assert(m == n && !memcmp(buf, again, (size_t)n));
		ASN_STRUCT_FREE(*td, got);
		free(buf);
		free(again);
	}
}

static void
set_oid(EXTERNAL_t *e, int on) {
	static const asn_oid_arc_t arcs[] = { 1, 2, 3 };
	if(!on) return;
	e->direct_reference = calloc(1, sizeof(*e->direct_reference));
	assert(e->direct_reference);
	assert(OBJECT_IDENTIFIER_set_arcs(e->direct_reference, arcs, 3) == 0);
}

static void
set_indirect(EXTERNAL_t *e, int on) {
	if(!on) return;
	e->indirect_reference = calloc(1, sizeof(*e->indirect_reference));
	assert(e->indirect_reference);
	assert(asn_long2INTEGER(e->indirect_reference, 5) == 0);
}

static void
set_descriptor(EXTERNAL_t *e, int on) {
	if(!on) return;
	e->data_value_descriptor = OCTET_STRING_new_fromBuf(
		&asn_DEF_ObjectDescriptor, "d", 1);
	assert(e->data_value_descriptor);
}

/* refs: 1 direct, 2 indirect, 3 both */
static EXTERNAL_t *
make(int refs, int desc, EXTERNAL__encoding_PR alt, enum codec single) {
	EXTERNAL_t *e = calloc(1, sizeof(*e));
	assert(e);
	set_oid(e, refs & 1);
	set_indirect(e, refs & 2);
	set_descriptor(e, desc);
	e->encoding.present = alt;
	switch(alt) {
	case EXTERNAL__encoding_PR_octet_aligned:
		assert(OCTET_STRING_fromBuf(&e->encoding.choice.octet_aligned,
					    "ab", 2) == 0);
		break;
	case EXTERNAL__encoding_PR_arbitrary:
		e->encoding.choice.arbitrary.buf = malloc(1);
		assert(e->encoding.choice.arbitrary.buf);
		e->encoding.choice.arbitrary.buf[0] = 0xa0;
		e->encoding.choice.arbitrary.size = 1;
		e->encoding.choice.arbitrary.bits_unused = 5;
		break;
	case EXTERNAL__encoding_PR_single_ASN1_type: {
		/* The value INTEGER 5 in the encoding of the codec */
		const char *v = single == DER ? "\x02\x01\x05" : "\x01\x05";
		assert(OCTET_STRING_fromBuf(
			       (OCTET_STRING_t *)&e->encoding.choice.single_ASN1_type,
			       v, single == DER ? 3 : 2) == 0);
		break;
	}
	case EXTERNAL__encoding_PR_NOTHING:
		assert(0);
	}
	return e;
}

struct vector {
	enum codec c;
	int refs, desc;
	EXTERNAL__encoding_PR alt;
	const char *bytes;
	size_t size;
};
#define V(c, refs, desc, alt, s) { c, refs, desc, alt, s, sizeof(s) - 1 }
#define SINGLE EXTERNAL__encoding_PR_single_ASN1_type
#define OCTETS EXTERNAL__encoding_PR_octet_aligned
#define BITS EXTERNAL__encoding_PR_arbitrary

static const struct vector vectors[] = {
	V(DER, 1, 0, SINGLE, "\x28\x09\x06\x02\x2a\x03\xa0\x03\x02\x01\x05"),
	V(UPER, 1, 0, SINGLE, "\x80\x45\x40\x60\x10\x08\x28"),
	V(APER, 1, 0, SINGLE, "\x80\x02\x2a\x03\x00\x02\x01\x05"),
	V(OER, 1, 0, SINGLE, "\x80\x02\x2a\x03\x80\x02\x01\x05"),
	V(DER, 2, 0, OCTETS, "\x28\x07\x02\x01\x05\x81\x02\x61\x62"),
	V(UPER, 2, 0, OCTETS, "\x40\x20\xa8\x13\x0b\x10"),
	V(APER, 2, 0, OCTETS, "\x40\x01\x05\x40\x02\x61\x62"),
	V(OER, 2, 0, OCTETS, "\x40\x01\x05\x81\x02\x61\x62"),
	V(DER, 3, 1, BITS, "\x28\x0e\x06\x02\x2a\x03\x02\x01\x05\x07\x01\x64\x82\x02\x05\xa0"),
	V(UPER, 3, 1, BITS, "\xe0\x45\x40\x60\x20\xa0\x2c\x90\x1d"),
	V(APER, 3, 1, BITS, "\xe0\x02\x2a\x03\x01\x05\x01\x64\x80\x03\xa0"),
	V(OER, 3, 1, BITS, "\xe0\x02\x2a\x03\x01\x05\x01\x64\x82\x02\x05\xa0"),
};

static void
check_vectors(void) {
	size_t i;

	for(i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++) {
		const struct vector *v = &vectors[i];
		EXTERNAL_t *e = make(v->refs, v->desc, v->alt, v->c);
		uint8_t *buf;
		ssize_t n = encode(v->c, &asn_DEF_T1611, e, &buf);
		void *got;

		if(n != (ssize_t)v->size || memcmp(buf, v->bytes, v->size)) {
			ssize_t k;
			fprintf(stderr, "vector %d (%s):", (int)i, name[v->c]);
			for(k = 0; k < n; k++) fprintf(stderr, " %02x", buf[k]);
			fprintf(stderr, "\n");
			assert(!"bytes");
		}
		got = decode(v->c, &asn_DEF_T1611, v->bytes, v->size);
		if(!got) {
			fprintf(stderr, "vector %d (%s) not decoded\n", (int)i,
				name[v->c]);
			assert(!"decoded");
		}
		assert(asn_DEF_T1611.op->compare_struct(&asn_DEF_T1611, e, got)
		       == 0);
		ASN_STRUCT_FREE(asn_DEF_T1611, got);
		ASN_STRUCT_FREE(asn_DEF_T1611, e);
		free(buf);
	}
}

static void
check_all_shapes(void) {
	int refs, desc, alt;

	for(refs = 1; refs <= 3; refs++) {
		for(desc = 0; desc <= 1; desc++) {
			for(alt = OCTETS; alt <= BITS; alt++) {
				EXTERNAL_t *e = make(refs, desc,
					(EXTERNAL__encoding_PR)alt, DER);
				round_trip(&asn_DEF_T1611, e, 0);
				round_trip(&asn_DEF_Tagged, e, 0);
				ASN_STRUCT_FREE(asn_DEF_T1611, e);
			}
		}
		/* single-ASN1-type: XER and JER cannot write it */
		{
			EXTERNAL_t *e = make(refs, 0, SINGLE, DER);
			uint8_t *buf;
			/* The octets are opaque: the binary codecs keep them */
			round_trip(&asn_DEF_T1611, e, (1u << XER) | (1u << JER));
			ASN_STRUCT_FREE(asn_DEF_T1611, e);
			e = make(refs, 0, SINGLE, UPER);
			assert(encode(XER, &asn_DEF_T1611, e, &buf) < 0);
			assert(encode(JER, &asn_DEF_T1611, e, &buf) < 0);
			ASN_STRUCT_FREE(asn_DEF_T1611, e);
		}
	}
	{
		static const char xml[] = "<T1611><direct-reference>1.2.3"
			"</direct-reference><encoding><single-ASN1-type>020105"
			"</single-ASN1-type></encoding></T1611>";
		static const char json[] = "{\"direct-reference\":\"1.2.3\","
			"\"encoding\":{\"single-ASN1-type\":\"020105\"}}";
		assert(!decode(XER, &asn_DEF_T1611, xml, sizeof(xml) - 1));
		assert(!decode(JER, &asn_DEF_T1611, json, sizeof(json) - 1));
	}
}

/* Neither direct-reference nor indirect-reference: not a value */
static void
check_no_reference(void) {
	static const struct {
		enum codec c;
		const char *bytes;
		size_t size;
	} in[] = {
		{ DER, "\x28\x04\x81\x02\x61\x62", 6 },
		{ UPER, "\x08\x13\x0b\x10", 4 },
		{ APER, "\x00\x40\x02\x61\x62", 5 },
		{ OER, "\x00\x81\x02\x61\x62", 5 },
		{ XER, "<T1611><encoding><octet-aligned>6162</octet-aligned>"
		       "</encoding></T1611>", 70 },
		{ JER, "{\"encoding\":{\"octet-aligned\":\"6162\"}}", 37 },
	};
	EXTERNAL_t *e = make(1, 0, OCTETS, DER);
	char err[256];
	size_t errlen = sizeof(err);
	enum codec c;
	size_t i;

	ASN_STRUCT_FREE(asn_DEF_OBJECT_IDENTIFIER, e->direct_reference);
	e->direct_reference = NULL;
	assert(asn_check_constraints(&asn_DEF_T1611, e, err, &errlen) == -1);
	assert(strstr(err, "neither direct-reference nor indirect-reference"));
	for(c = DER; c < NCODECS; c++) {
		uint8_t *buf;
		assert(encode(c, &asn_DEF_T1611, e, &buf) < 0);
	}
	ASN_STRUCT_FREE(asn_DEF_T1611, e);
	for(i = 0; i < sizeof(in) / sizeof(in[0]); i++) {
		size_t size = in[i].c == XER || in[i].c == JER
			? strlen(in[i].bytes) : in[i].size;
		if(decode(in[i].c, &asn_DEF_T1611, in[i].bytes, size)) {
			fprintf(stderr, "%s accepted without a reference\n",
				name[in[i].c]);
			assert(!"accepted");
		}
	}
}

static void
copy_external(EXTERNAL_t *dst, int refs) {
	EXTERNAL_t *src = make(refs, 0, OCTETS, DER);
	*dst = *src;
	free(src);
}

/* A value from XER: the INTEGER types differ with -fwide-types */
static void *
from_xer(asn_TYPE_descriptor_t *td, const char *xml) {
	void *st = decode(XER, td, xml, strlen(xml));
	assert(st);
	return st;
}

#define EXT_XML "<direct-reference>1.2.3</direct-reference>" \
	"<encoding><octet-aligned>6162</octet-aligned></encoding>"

static void
check_positions(void) {
	S_t *s = calloc(1, sizeof(*s));
	EXTERNAL_t *e;
	void *st;

	assert(s);
	copy_external(&s->a, 1);
	s->b = make(2, 1, BITS, DER);
	assert(ASN_SEQUENCE_ADD(&s->list, make(3, 0, OCTETS, DER)) == 0);
	assert(ASN_SEQUENCE_ADD(&s->list, make(1, 0, BITS, DER)) == 0);
	s->choice.present = S__choice_PR_x;
	copy_external(&s->choice.choice.x, 2);
	s->ext = make(1, 1, OCTETS, DER);
	round_trip(&asn_DEF_S, s, 0);
	ASN_STRUCT_FREE(asn_DEF_S, s);

	st = from_xer(&asn_DEF_O, "<O><id>1</id><v><EXTERNAL>" EXT_XML
		      "</EXTERNAL></v></O>");
	assert(((O_t *)st)->v.present == O__v_PR_EXTERNAL);
	round_trip(&asn_DEF_O, st, 0);
	ASN_STRUCT_FREE(asn_DEF_O, st);

	st = from_xer(&asn_DEF_Clash,
		      "<Clash><encoding>1</encoding><external>2</external>"
		      "<other><true/></other>"
		      "<direct-reference><true/></direct-reference>"
		      "<e>" EXT_XML "</e><choice><single-ASN1-type>4"
		      "</single-ASN1-type></choice></Clash>");
	round_trip(&asn_DEF_Clash, st, 0);
	ASN_STRUCT_FREE(asn_DEF_Clash, st);

	/* WITH COMPONENTS is of the associated type (X.680 51.8) */
	e = make(1, 1, OCTETS, DER);
	assert(asn_check_constraints(&asn_DEF_Restricted, e, 0, 0) == -1);
	ASN_STRUCT_FREE(asn_DEF_Restricted, e);
	e = make(1, 0, OCTETS, DER);
	round_trip(&asn_DEF_Restricted, e, 0);
	ASN_STRUCT_FREE(asn_DEF_Restricted, e);
}

static void
check_random(void) {
	int i;

	for(i = 0; i < 300; i++) {
		void *st = NULL;
		assert(asn_random_fill(&asn_DEF_S, &st, 200) == 0);
		round_trip(&asn_DEF_S, st, 0);
		ASN_STRUCT_FREE(asn_DEF_S, st);
		st = NULL;
		assert(asn_random_fill(&asn_DEF_T1611, &st, 64) == 0);
		assert(((EXTERNAL_t *)st)->encoding.present
		       != EXTERNAL__encoding_PR_single_ASN1_type);
		round_trip(&asn_DEF_T1611, st, 0);
		ASN_STRUCT_FREE(asn_DEF_T1611, st);
	}
}

/* 16K octets and more are fragmented in PER, also in APER */
static void
check_long_single(void) {
	static const size_t sizes[] = { 127, 128, 16383, 16384, 16385, 70000 };
	size_t i;

	for(i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
		EXTERNAL_t *e = make(1, 0, SINGLE, UPER);
		uint8_t *bytes = malloc(sizes[i]);
		enum codec c;

		assert(bytes);
		memset(bytes, 0x5a, sizes[i]);
		assert(OCTET_STRING_fromBuf(
			       (OCTET_STRING_t *)&e->encoding.choice.single_ASN1_type,
			       (char *)bytes, (int)sizes[i]) == 0);
		free(bytes);
		for(c = UPER; c <= OER; c++) {
			uint8_t *buf;
			ssize_t n = encode(c, &asn_DEF_T1611, e, &buf);
			void *got;
			assert(n > (ssize_t)sizes[i]);
			got = decode(c, &asn_DEF_T1611, buf, (size_t)n);
			assert(got);
			assert(asn_DEF_T1611.op->compare_struct(
				       &asn_DEF_T1611, e, got) == 0);
			ASN_STRUCT_FREE(asn_DEF_T1611, got);
			free(buf);
		}
		ASN_STRUCT_FREE(asn_DEF_T1611, e);
	}
}

int
main(void) {
	check_vectors();
	check_all_shapes();
	check_no_reference();
	check_positions();
	check_random();
	check_long_single();
	return 0;
}
