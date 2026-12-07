/*
 * An open type that is the element of a SET OF or SEQUENCE OF, selected by a
 * component of the SEQUENCE that holds the list (see
 * 263-setof-open-type-OK.asn1): the X.501 Attribute pattern
 *   Attribute ::= SEQUENCE { type ATTRIBUTE.&id({AttrSet}),
 *     values SET SIZE (1..MAX) OF ATTRIBUTE.&Type({AttrSet}{@type}) }
 * X.682 10.10 a): "@type" names a component of the outermost enclosing set,
 * sequence or choice type; a SET OF is none, so it is the sibling "type".
 * X.682 10.9, 10.19: every element is a value of the type the component
 * selects. Round trips of 1..3 elements of each object type in every codec,
 * goldens (BER/DER elements are the plain TLVs, PER and OER wrap each element
 * in an open type length), an element of the wrong type, an unknown id, a
 * list without its id, the constraint check, JSON members in any order.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Attribute.h>
#include <AttributeSeq.h>
#include <AttributeOptId.h>
#include <AttributeDup.h>
#include <AttributeExt.h>
#include <AttributeMark.h>
#include <AttributeList.h>
#include <Outer.h>

/* An element: kind 1 BOOLEAN, 2 INTEGER (0..255), 3 UTF8String (SIZE(0..8)) */
struct elem {
	int kind;
	asn_int_t ival;
	const char *sval;
};

#define EL_B(v) {1, (v), 0}
#define EL_I(v) {2, (v), 0}
#define EL_S(v) {3, 0, (v)}

/*
 * What a type does with its value: build it from an id and elements, and read
 * the id and the elements back (the number of elements; *id is -1 when the id
 * is absent, *has_list 0 when the OPTIONAL list is absent).
 */
typedef void *(mk_f)(asn_int_t id, const struct elem *e, size_t n);
typedef size_t(get_f)(const void *st, asn_int_t *id, struct elem *e, size_t max);

#define FILL_ELEM(EL, PFX, e, m)                                           \
	do {                                                                   \
		switch((e)->kind) {                                                \
		case 1:                                                            \
			(m)->present = PFX##_PR_BOOLEAN;                               \
			(m)->choice.BOOLEAN = (e)->ival != 0;                          \
			break;                                                         \
		case 2:                                                            \
			(m)->present = PFX##_PR_INTEGER_0_255_;                        \
			(m)->choice.INTEGER_0_255_ = (e)->ival;                        \
			break;                                                         \
		}                                                                  \
	} while(0)
#define FILL_ELEM3(EL, PFX, e, m)                                          \
	do {                                                                   \
		FILL_ELEM(EL, PFX, e, m);                                          \
		if((e)->kind == 3) {                                               \
			(m)->present = PFX##_PR_UTF8String_SIZE_0_8_;                  \
			assert(OCTET_STRING_fromString(                                \
			           &(m)->choice.UTF8String_SIZE_0_8_, (e)->sval)       \
			       == 0);                                                  \
		}                                                                  \
	} while(0)
#define READ_ELEM(PFX, m, e)                                               \
	do {                                                                   \
		memset((e), 0, sizeof(*(e)));                                      \
		if((m)->present == PFX##_PR_BOOLEAN) {                             \
			(e)->kind = 1;                                                 \
			(e)->ival = (m)->choice.BOOLEAN != 0;                          \
		} else if((m)->present == PFX##_PR_INTEGER_0_255_) {               \
			(e)->kind = 2;                                                 \
			(e)->ival = (m)->choice.INTEGER_0_255_;                        \
		}                                                                  \
	} while(0)
#define READ_ELEM3(PFX, m, e, sb)                                          \
	do {                                                                   \
		READ_ELEM(PFX, m, e);                                              \
		if((m)->present == PFX##_PR_UTF8String_SIZE_0_8_) {                \
			size_t n_ = (m)->choice.UTF8String_SIZE_0_8_.size;             \
			assert(n_ < sizeof(sb));                                       \
			memcpy(sb, (m)->choice.UTF8String_SIZE_0_8_.buf, n_);          \
			sb[n_] = 0;                                                    \
			(e)->kind = 3;                                                 \
			(e)->sval = sb;                                                \
		}                                                                  \
	} while(0)

/* A type with a plain list (list is the expression of the A_SET_OF) */
#define TYPE_PLAIN(NAME, T, EL, PFX, FILL, READ, SETID, GETID, LIST)       \
	static void *NAME##_mk(asn_int_t id, const struct elem *e, size_t n) { \
		T *s = (T *)calloc(1, sizeof(*s));                                 \
		size_t i;                                                          \
		SETID(s, id);                                                      \
		for(i = 0; i < n; i++) {                                           \
			EL *m = (EL *)calloc(1, sizeof(*m));                           \
			FILL(EL, PFX, &e[i], m);                                       \
			assert(ASN_SEQUENCE_ADD(&LIST(s), m) == 0);                    \
		}                                                                  \
		return s;                                                          \
	}                                                                      \
	static size_t NAME##_get(const void *st, asn_int_t *id, struct elem *e,\
	                         size_t max) {                                 \
		const T *s = (const T *)st;                                        \
		static char sbuf[8][16];                                           \
		int i;                                                             \
		*id = GETID(s);                                                    \
		assert((size_t)LIST(s).count <= max && max <= 8);                  \
		for(i = 0; i < LIST(s).count; i++) {                               \
			const EL *m = LIST(s).array[i];                                \
			READ(PFX, m, &e[i], sbuf[i]);                                  \
		}                                                                  \
		return (size_t)LIST(s).count;                                      \
	}

#define NOBUF_READ(PFX, m, e, sb) READ_ELEM(PFX, m, e)
#define SETID_PLAIN(s, id) ((s)->type = (id))
#define GETID_PLAIN(s) ((s)->type)
#define LIST_VALUES(s) ((s)->values.list)
#define LIST_INNER(s) ((s)->inner.values.list)
#define SETID_INNER(s, id) ((s)->inner.type = (id))
#define GETID_INNER(s) ((s)->inner.type)

TYPE_PLAIN(attr, Attribute_t, Attribute__values__Member,
           Attribute__values__Member, FILL_ELEM3, READ_ELEM3, SETID_PLAIN,
           GETID_PLAIN, LIST_VALUES)
TYPE_PLAIN(dup, AttributeDup_t, AttributeDup__values__Member,
           AttributeDup__values__Member, FILL_ELEM, NOBUF_READ, SETID_PLAIN,
           GETID_PLAIN, LIST_VALUES)
TYPE_PLAIN(ext, AttributeExt_t, AttributeExt__values__Member,
           AttributeExt__values__Member, FILL_ELEM, NOBUF_READ, SETID_PLAIN,
           GETID_PLAIN, LIST_VALUES)
TYPE_PLAIN(mark, AttributeMark_t, AttributeMark__values__Member,
           AttributeMark__values__Member, FILL_ELEM3, READ_ELEM3, SETID_PLAIN,
           GETID_PLAIN, LIST_VALUES)
TYPE_PLAIN(outer, Outer_t, Outer__inner__values__Member,
           Outer__inner__values__Member, FILL_ELEM3, READ_ELEM3, SETID_INNER,
           GETID_INNER, LIST_INNER)

/* AttributeSeq: a and z around an OPTIONAL list, absent when empty */
static void *
seq_mk(asn_int_t id, const struct elem *e, size_t n) {
	AttributeSeq_t *s = (AttributeSeq_t *)calloc(1, sizeof(*s));
	size_t i;
	s->a = 1;
	s->z = 0;
	s->type = id;
	if(n) s->values = (struct AttributeSeq__values *)calloc(1, sizeof(*s->values));
	for(i = 0; i < n; i++) {
		AttributeSeq__values__Member *m =
		    (AttributeSeq__values__Member *)calloc(1, sizeof(*m));
		FILL_ELEM3(AttributeSeq__values__Member, AttributeSeq__values__Member,
		           &e[i], m);
		assert(ASN_SEQUENCE_ADD(&s->values->list, m) == 0);
	}
	return s;
}
static size_t
seq_get(const void *st, asn_int_t *id, struct elem *e, size_t max) {
	const AttributeSeq_t *s = (const AttributeSeq_t *)st;
	static char sbuf[8][16];
	int i;
	assert(s->a != 0 && s->z == 0);
	*id = s->type;
	if(!s->values) return 0;
	assert((size_t)s->values->list.count <= max && max <= 8);
	for(i = 0; i < s->values->list.count; i++)
		READ_ELEM3(AttributeSeq__values__Member, s->values->list.array[i], &e[i],
		           sbuf[i]);
	return (size_t)s->values->list.count;
}

/* AttributeOptId: id -1 is absent */
static void *
optid_mk(asn_int_t id, const struct elem *e, size_t n) {
	AttributeOptId_t *s = (AttributeOptId_t *)calloc(1, sizeof(*s));
	size_t i;
	if(id >= 0) {
		s->type = (asn_int_t *)calloc(1, sizeof(*s->type));
		*s->type = id;
	}
	for(i = 0; i < n; i++) {
		AttributeOptId__values__Member *m =
		    (AttributeOptId__values__Member *)calloc(1, sizeof(*m));
		FILL_ELEM3(AttributeOptId__values__Member,
		           AttributeOptId__values__Member, &e[i], m);
		assert(ASN_SEQUENCE_ADD(&s->values.list, m) == 0);
	}
	return s;
}
static size_t
optid_get(const void *st, asn_int_t *id, struct elem *e, size_t max) {
	const AttributeOptId_t *s = (const AttributeOptId_t *)st;
	static char sbuf[8][16];
	int i;
	*id = s->type ? *s->type : -1;
	assert((size_t)s->values.list.count <= max && max <= 8);
	for(i = 0; i < s->values.list.count; i++)
		READ_ELEM3(AttributeOptId__values__Member, s->values.list.array[i],
		           &e[i], sbuf[i]);
	return (size_t)s->values.list.count;
}

struct ops {
	const char *name;
	asn_TYPE_descriptor_t *td;
	mk_f *mk;
	get_f *get;
	int has_str;	/* the UTF8String object is in the set */
	int extensible;	/* the set is extensible */
	int dup;	/* ids 1 and 2 are both an INTEGER, 3 a BOOLEAN */
};

static const struct ops all_ops[] = {
	{"Attribute", &asn_DEF_Attribute, attr_mk, attr_get, 1, 0, 0},
	{"AttributeSeq", &asn_DEF_AttributeSeq, seq_mk, seq_get, 1, 0, 0},
	{"AttributeOptId", &asn_DEF_AttributeOptId, optid_mk, optid_get, 1, 0, 0},
	{"AttributeDup", &asn_DEF_AttributeDup, dup_mk, dup_get, 0, 0, 1},
	{"AttributeExt", &asn_DEF_AttributeExt, ext_mk, ext_get, 0, 1, 0},
	{"AttributeMark", &asn_DEF_AttributeMark, mark_mk, mark_get, 1, 0, 0},
	{"Outer", &asn_DEF_Outer, outer_mk, outer_get, 1, 0, 0},
};
#define NOPS (sizeof(all_ops) / sizeof(all_ops[0]))

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BASIC_XER, ATS_JER_MINIFIED
};
#define NALL (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

static void
decode_ok(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax, void **st,
          const void *buf, size_t len) {
	asn_dec_rval_t rv;
	*st = 0;
	rv = asn_decode(0, syntax, td, st, buf, len);
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: decoder failed (syntax %d)\n", td->name,
		        (int)syntax);
		assert(0);
	}
}

static int
decode_fails(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
             const void *buf, size_t len) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, buf, len);
	ASN_STRUCT_FREE(*td, st);
	return rv.code != RC_OK;
}

static void
dump(const char *what, const void *buf, size_t len) {
	size_t i;
	fprintf(stderr, "%s:", what);
	for(i = 0; i < len; i++) fprintf(stderr, " %02x", ((const uint8_t *)buf)[i]);
	fprintf(stderr, "\n");
}

/* Encode, compare with the golden bytes (when given), decode, encode again.
 * Returns the decoded structure. */
static void *
round_trip(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
           const void *st, const uint8_t *golden, size_t golden_len) {
	asn_encode_to_new_buffer_result_t er;
	asn_encode_to_new_buffer_result_t er2;
	void *back = 0;

	er = asn_encode_to_new_buffer(0, syntax, td, st);
	if(!er.buffer || er.result.encoded <= 0) {
		fprintf(stderr, "%s: encoder failed (syntax %d)\n", td->name,
		        (int)syntax);
		assert(0);
	}
	if(golden
	   && ((size_t)er.result.encoded != golden_len
	       || memcmp(er.buffer, golden, golden_len))) {
		fprintf(stderr, "%s syntax %d: ", td->name, (int)syntax);
		dump("got", er.buffer, (size_t)er.result.encoded);
		dump("want", golden, golden_len);
		assert(0);
	}
	decode_ok(td, syntax, &back, er.buffer, (size_t)er.result.encoded);
	er2 = asn_encode_to_new_buffer(0, syntax, td, back);
	assert(er2.buffer && er2.result.encoded == er.result.encoded);
	assert(memcmp(er.buffer, er2.buffer, (size_t)er.result.encoded) == 0);
	free(er.buffer);
	free(er2.buffer);
	return back;
}

static int
check_ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen) == 0;
}

static void
same_elems(const struct elem *a, size_t na, const struct elem *b, size_t nb) {
	size_t i;
	assert(na == nb);
	for(i = 0; i < na; i++) {
		assert(a[i].kind == b[i].kind);
		if(a[i].kind == 3)
			assert(strcmp(a[i].sval, b[i].sval) == 0);
		else
			assert(a[i].ival == b[i].ival);
	}
}

/*
 * 1..3 elements of each object type (in the order of their encodings, so
 * that the sorting of a DER SET OF does not reorder them), in every codec.
 */
static void
check_round_trips(void) {
	static const struct elem bools[3] = {EL_B(0), EL_B(1), EL_B(1)};
	static const struct elem ints[3] = {EL_I(5), EL_I(7), EL_I(200)};
	static const struct elem strs[3] = {EL_S(""), EL_S("a"), EL_S("hi")};
	size_t o, n, s;
	int k;

	for(o = 0; o < NOPS; o++) {
		const struct ops *op = &all_ops[o];
		for(k = 1; k <= 3; k++) {
			const struct elem *src;
			asn_int_t id;
			if(k == 3 && !op->has_str) continue;
			src = (k == 1) ? bools : (k == 2) ? ints : strs;
			id = k;
			/* AttributeDup: ids 1 and 2 are INTEGERs, 3 a BOOLEAN */
			if(op->dup) {
				src = (k == 3) ? bools : ints;
				id = k;
			}
			for(n = 1; n <= 3; n++) {
				void *a = op->mk(id, src, n);
				struct elem got[8];
				asn_int_t gid;
				assert(check_ok(op->td, a));
				for(s = 0; s < NALL; s++) {
					void *b = round_trip(op->td, all_syntaxes[s], a, 0, 0);
					size_t gn = op->get(b, &gid, got, 8);
					assert(gid == id);
					same_elems(src, n, got, gn);
					assert(check_ok(op->td, b));
					ASN_STRUCT_FREE(*op->td, b);
				}
				ASN_STRUCT_FREE(*op->td, a);
			}
		}
	}
}

/*
 * The bytes of values, decoded by hand. Attribute { type 1, values { TRUE } }:
 *  BER: the element is the plain TLV of the BOOLEAN (as an ANY would hold):
 *   30 08 | 80 01 01 (type [0] 1) | a1 03 (values [1], SET OF) | 01 01 ff
 *  UPER: type: unconstrained INTEGER, length 1, value 1 (01 01); the SIZE
 *   (1..MAX) list is semi-constrained: the length determinant is the count
 *   (01); the element is an open type: length 1 (01) and the BOOLEAN bit
 *   padded to an octet (80).
 *  OER: type: 01 01; the quantity of the SET OF: length of the number 01,
 *   number 01; the open type: length 01, BOOLEAN TRUE ff.
 */
static void
check_golden(const struct ops *op, asn_int_t id, const struct elem *e, size_t n,
             enum asn_transfer_syntax syn, const uint8_t *bytes, size_t len) {
	void *a = op->mk(id, e, n);
	void *b = round_trip(op->td, syn, a, bytes, len);
	size_t i;
	struct elem got[8];
	asn_int_t gid;
	same_elems(e, n, got, op->get(b, &gid, got, 8));
	assert(gid == id);
	ASN_STRUCT_FREE(*op->td, b);
	ASN_STRUCT_FREE(*op->td, a);
	/* the bytes decode to the value, every proper prefix does not */
	decode_ok(op->td, syn, &b, bytes, len);
	same_elems(e, n, got, op->get(b, &gid, got, 8));
	ASN_STRUCT_FREE(*op->td, b);
	for(i = 0; i < len; i++) assert(decode_fails(op->td, syn, bytes, i));
}

static void
check_goldens(void) {
	const struct ops *op = &all_ops[0];
	static const struct elem t1[] = {EL_B(1)};
	static const struct elem b3[] = {EL_B(0), EL_B(1), EL_B(1)};
	static const struct elem i2[] = {EL_I(5), EL_I(7)};
	static const struct elem s1[] = {EL_S("hi")};
	static const uint8_t t1_der[] = {0x30, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03,
	                                 0x01, 0x01, 0xff};
	static const uint8_t t1_uper[] = {0x01, 0x01, 0x01, 0x01, 0x80};
	static const uint8_t t1_oer[] = {0x01, 0x01, 0x01, 0x01, 0x01, 0xff};
	static const uint8_t b3_der[] = {0x30, 0x0e, 0x80, 0x01, 0x01, 0xa1, 0x09,
	                                 0x01, 0x01, 0x00, 0x01, 0x01, 0xff,
	                                 0x01, 0x01, 0xff};
	static const uint8_t i2_der[] = {0x30, 0x0b, 0x80, 0x01, 0x02, 0xa1, 0x06,
	                                 0x02, 0x01, 0x05, 0x02, 0x01, 0x07};
	/* UTF8String is not a known-multiplier string (X.691 30.2 b): a SIZE
	 * constraint is not PER-visible and the length determinant counts the
	 * octets: 02 68 69, one open type of 3 octets */
	static const uint8_t s1_uper[] = {0x01, 0x03, 0x01, 0x03, 0x02, 0x68, 0x69};
	static const uint8_t s1_der[] = {0x30, 0x09, 0x80, 0x01, 0x03, 0xa1, 0x04,
	                                 0x0c, 0x02, 0x68, 0x69};
	static const char *t1_json = "{\"type\":1,\"values\":[true]}";
	static const char *t1_xer =
	    "<Attribute><type>1</type><values><OPEN_TYPE><BOOLEAN><true/></BOOLEAN>"
	    "</OPEN_TYPE></values></Attribute>";
	asn_encode_to_new_buffer_result_t er;
	void *a;

	check_golden(op, 1, t1, 1, ATS_DER, t1_der, sizeof(t1_der));
	check_golden(op, 1, t1, 1, ATS_UNALIGNED_BASIC_PER, t1_uper, sizeof(t1_uper));
	check_golden(op, 1, t1, 1, ATS_BASIC_OER, t1_oer, sizeof(t1_oer));
	check_golden(op, 1, b3, 3, ATS_DER, b3_der, sizeof(b3_der));
	check_golden(op, 2, i2, 2, ATS_DER, i2_der, sizeof(i2_der));
	check_golden(op, 3, s1, 1, ATS_DER, s1_der, sizeof(s1_der));
	check_golden(op, 3, s1, 1, ATS_UNALIGNED_BASIC_PER, s1_uper, sizeof(s1_uper));

	/* JER and XER: the value of the open type is the unwrapped JSON, and the
	 * XML value of its type in a delimiter OPEN_TYPE (X.681 14.11) */
	a = op->mk(1, t1, 1);
	er = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, op->td, a);
	assert(er.buffer && (size_t)er.result.encoded == strlen(t1_json)
	       && memcmp(er.buffer, t1_json, strlen(t1_json)) == 0);
	free(er.buffer);
	er = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, op->td, a);
	assert(er.buffer && (size_t)er.result.encoded == strlen(t1_xer)
	       && memcmp(er.buffer, t1_xer, strlen(t1_xer)) == 0);
	free(er.buffer);
	ASN_STRUCT_FREE(*op->td, a);
}

static void
refuse_json(asn_TYPE_descriptor_t *td, const char *json) {
	assert(decode_fails(td, ATS_JER, json, strlen(json)));
}

/*
 * A BOOLEAN selected, a value of another type in the list; an id that no
 * object has; the list without its id. Each by hand in every syntax where
 * the bytes are not valid for the selected type.
 */
static void
check_refused(void) {
	/* id 1 (BOOLEAN) with an INTEGER element: BER, XER, JER refuse it */
	static const uint8_t ber_wrong[] = {0x30, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03,
	                                    0x02, 0x01, 0x05};
	static const uint8_t ber_ok[] = {0x30, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03,
	                                 0x01, 0x01, 0xff};
	/* an empty open type value for id 1: no BOOLEAN in it */
	static const uint8_t uper_empty[] = {0x01, 0x01, 0x01, 0x00};
	static const uint8_t oer_empty[] = {0x01, 0x01, 0x01, 0x01, 0x00};
	static const char *xer_wrong =
	    "<Attribute><type>1</type><values><OPEN_TYPE><INTEGER>5</INTEGER>"
	    "</OPEN_TYPE></values></Attribute>";
	static const char *xer_ok =
	    "<Attribute><type>1</type><values><OPEN_TYPE><BOOLEAN><false/>"
	    "</BOOLEAN></OPEN_TYPE></values></Attribute>";
	static const char *xer_nowrap =
	    "<Attribute><type>1</type><values><BOOLEAN><true/></BOOLEAN></values>"
	    "</Attribute>";
	const char *json;
	void *a;
	size_t i;

	assert(decode_fails(&asn_DEF_Attribute, ATS_BER, ber_wrong,
	                    sizeof(ber_wrong)));
	assert(decode_fails(&asn_DEF_Attribute, ATS_DER, ber_wrong,
	                    sizeof(ber_wrong)));
	decode_ok(&asn_DEF_Attribute, ATS_BER, &a, ber_ok, sizeof(ber_ok));
	ASN_STRUCT_FREE(asn_DEF_Attribute, a);
	assert(decode_fails(&asn_DEF_Attribute, ATS_UNALIGNED_BASIC_PER, uper_empty,
	                    sizeof(uper_empty)));
	assert(decode_fails(&asn_DEF_Attribute, ATS_BASIC_OER, oer_empty,
	                    sizeof(oer_empty)));
	assert(decode_fails(&asn_DEF_Attribute, ATS_BASIC_XER, xer_wrong,
	                    strlen(xer_wrong)));
	decode_ok(&asn_DEF_Attribute, ATS_BASIC_XER, &a, xer_ok, strlen(xer_ok));
	ASN_STRUCT_FREE(asn_DEF_Attribute, a);
	assert(decode_fails(&asn_DEF_Attribute, ATS_BASIC_XER, xer_nowrap,
	                    strlen(xer_nowrap)));
	refuse_json(&asn_DEF_Attribute, "{\"type\":1,\"values\":[5]}");
	refuse_json(&asn_DEF_Attribute, "{\"type\":2,\"values\":[true]}");
	/* the alternative's own constraint: a decoder reads the value, the
	 * constraint check refuses it */
	json = "{\"type\":2,\"values\":[256]}";
	decode_ok(&asn_DEF_Attribute, ATS_JER, &a, json, strlen(json));
	assert(!check_ok(&asn_DEF_Attribute, a));
	ASN_STRUCT_FREE(asn_DEF_Attribute, a);
	json = "{\"type\":3,\"values\":[\"too long!!\"]}";
	decode_ok(&asn_DEF_Attribute, ATS_JER, &a, json, strlen(json));
	assert(!check_ok(&asn_DEF_Attribute, a));
	ASN_STRUCT_FREE(asn_DEF_Attribute, a);
	/* the ids of the set only */
	refuse_json(&asn_DEF_Attribute, "{\"type\":9,\"values\":[true]}");
	refuse_json(&asn_DEF_Attribute, "{\"values\":[true]}");
	refuse_json(&asn_DEF_Attribute, "{\"type\":1}");

	/* an id no object has, written by the encoders (they do not check it):
	 * no decoder takes it, nor does the constraint check */
	{
		static const struct elem e[] = {EL_B(1)};
		for(i = 0; i < NOPS; i++) {
			const struct ops *op = &all_ops[i];
			size_t s;
			void *u;
			if(op->extensible) continue;
			u = op->mk(9, e, 1);
			assert(!check_ok(op->td, u));
			for(s = 0; s < NALL; s++) {
				asn_encode_to_new_buffer_result_t er =
				    asn_encode_to_new_buffer(0, all_syntaxes[s], op->td, u);
				/* JER checks the id, when it writes the open type */
				if(!er.buffer || er.result.encoded <= 0) {
					assert(all_syntaxes[s] == ATS_JER_MINIFIED);
					free(er.buffer);
					continue;
				}
				assert(decode_fails(op->td, all_syntaxes[s], er.buffer,
				                    (size_t)er.result.encoded));
				free(er.buffer);
			}
			ASN_STRUCT_FREE(*op->td, u);
		}
	}
}

/* The constraint check: the element is the alternative the id selects. */
static void
check_constraints(void) {
	static const struct elem b1[] = {EL_B(1)};
	static const struct elem i1[] = {EL_I(7)};
	static const struct elem mix[] = {EL_I(7), EL_B(1)};
	void *a;
	size_t i;

	for(i = 0; i < NOPS; i++) {
		const struct ops *op = &all_ops[i];
		asn_int_t ok_id, int_id;
		if(op->dup) {
			ok_id = 3;	/* the BOOLEAN object */
			int_id = 1;
		} else {
			ok_id = 1;
			int_id = 2;
		}
		a = op->mk(ok_id, b1, 1);
		assert(check_ok(op->td, a));
		ASN_STRUCT_FREE(*op->td, a);
		/* an INTEGER where the id selects the BOOLEAN */
		a = op->mk(ok_id, i1, 1);
		assert(!check_ok(op->td, a));
		ASN_STRUCT_FREE(*op->td, a);
		/* the id selects the INTEGER */
		a = op->mk(int_id, i1, 1);
		assert(check_ok(op->td, a));
		ASN_STRUCT_FREE(*op->td, a);
		a = op->mk(int_id, b1, 1);
		assert(!check_ok(op->td, a));
		ASN_STRUCT_FREE(*op->td, a);
		/* one wrong element of two */
		a = op->mk(int_id, mix, 2);
		assert(!check_ok(op->td, a));
		ASN_STRUCT_FREE(*op->td, a);
		if(!op->dup) {
			/* the other id changes the verdict (the value stays) */
			Attribute_t *at;
			if(op->td == &asn_DEF_Attribute) {
				a = op->mk(1, i1, 1);
				at = (Attribute_t *)a;
				assert(!check_ok(op->td, a));
				at->type = 2;
				assert(check_ok(op->td, a));
				ASN_STRUCT_FREE(*op->td, a);
			}
		}
	}

	/* An extensible set: an id that no object has selects nothing, the
	 * element cannot be compared (X.681 14.10) */
	a = ext_mk(9, b1, 1);
	assert(check_ok(&asn_DEF_AttributeExt, a));
	ASN_STRUCT_FREE(asn_DEF_AttributeExt, a);

	/* An absent id with elements present: refused (X.682 10.18); with no
	 * element it holds (X.682 10.17) */
	a = optid_mk(-1, b1, 1);
	assert(!check_ok(&asn_DEF_AttributeOptId, a));
	ASN_STRUCT_FREE(asn_DEF_AttributeOptId, a);
	a = optid_mk(-1, b1, 0);
	assert(check_ok(&asn_DEF_AttributeOptId, a));
	ASN_STRUCT_FREE(asn_DEF_AttributeOptId, a);
	a = optid_mk(1, b1, 1);
	assert(check_ok(&asn_DEF_AttributeOptId, a));
	ASN_STRUCT_FREE(asn_DEF_AttributeOptId, a);
}

/* JSON members in another order: the elements wait for the id. */
static void
check_json_order(void) {
	static const struct elem e[] = {EL_I(7), EL_I(8)};
	const char *json = "{\"values\":[7,8],\"type\":2}";
	struct elem got[8];
	asn_int_t id;
	void *a;
	size_t n;

	decode_ok(&asn_DEF_Attribute, ATS_JER, &a, json, strlen(json));
	n = attr_get(a, &id, got, 8);
	assert(id == 2);
	same_elems(e, 2, got, n);
	assert(check_ok(&asn_DEF_Attribute, a));
	ASN_STRUCT_FREE(asn_DEF_Attribute, a);

	json = "{\"z\":false,\"values\":[7,8],\"a\":true,\"type\":2}";
	decode_ok(&asn_DEF_AttributeSeq, ATS_JER, &a, json, strlen(json));
	n = seq_get(a, &id, got, 8);
	assert(id == 2);
	same_elems(e, 2, got, n);
	ASN_STRUCT_FREE(asn_DEF_AttributeSeq, a);

	/* the OPTIONAL list absent */
	json = "{\"a\":true,\"type\":2,\"z\":false}";
	decode_ok(&asn_DEF_AttributeSeq, ATS_JER, &a, json, strlen(json));
	assert(((AttributeSeq_t *)a)->values == 0);
	ASN_STRUCT_FREE(asn_DEF_AttributeSeq, a);
}

/* A SEQUENCE OF SEQUENCE: each has its own id. */
static void
check_list_of_sequences(void) {
	AttributeList_t *l = (AttributeList_t *)calloc(1, sizeof(*l));
	size_t s;
	int i;
	static const asn_int_t ids[3] = {1, 2, 3};

	for(i = 0; i < 3; i++) {
		AttributeList__Member *m =
		    (AttributeList__Member *)calloc(1, sizeof(*m));
		AttributeList__Member__values__Member *v =
		    (AttributeList__Member__values__Member *)calloc(1, sizeof(*v));
		m->type = ids[i];
		if(i == 0) {
			v->present = AttributeList__Member__values__Member_PR_BOOLEAN;
			v->choice.BOOLEAN = 1;
		} else if(i == 1) {
			v->present = AttributeList__Member__values__Member_PR_INTEGER_0_255_;
			v->choice.INTEGER_0_255_ = 9;
		} else {
			v->present =
			    AttributeList__Member__values__Member_PR_UTF8String_SIZE_0_8_;
			assert(OCTET_STRING_fromString(&v->choice.UTF8String_SIZE_0_8_,
			                               "x")
			       == 0);
		}
		assert(ASN_SEQUENCE_ADD(&m->values.list, v) == 0);
		assert(ASN_SEQUENCE_ADD(&l->list, m) == 0);
	}
	assert(check_ok(&asn_DEF_AttributeList, l));
	for(s = 0; s < NALL; s++) {
		AttributeList_t *b = (AttributeList_t *)round_trip(
		    &asn_DEF_AttributeList, all_syntaxes[s], l, 0, 0);
		assert(b->list.count == 3);
		assert(b->list.array[1]->type == 2);
		assert(b->list.array[1]->values.list.array[0]->present
		       == AttributeList__Member__values__Member_PR_INTEGER_0_255_);
		assert(b->list.array[1]->values.list.array[0]->choice.INTEGER_0_255_
		       == 9);
		assert(check_ok(&asn_DEF_AttributeList, b));
		ASN_STRUCT_FREE(asn_DEF_AttributeList, b);
	}
	/* the second entry's element is not what its own id selects */
	l->list.array[1]->type = 1;
	assert(!check_ok(&asn_DEF_AttributeList, l));
	ASN_STRUCT_FREE(asn_DEF_AttributeList, l);
}

/* AttributeMark: the root list before the marker, an addition after it. */
static void
check_mark(void) {
	static const struct elem e[] = {EL_I(7)};
	AttributeMark_t *m = (AttributeMark_t *)mark_mk(2, e, 1);
	size_t s;

	m->extra = (BOOLEAN_t *)calloc(1, sizeof(*m->extra));
	*m->extra = 1;
	for(s = 0; s < NALL; s++) {
		AttributeMark_t *b = (AttributeMark_t *)round_trip(
		    &asn_DEF_AttributeMark, all_syntaxes[s], m, 0, 0);
		assert(b->extra && *b->extra);
		assert(b->type == 2 && b->values.list.count == 1);
		assert(b->values.list.array[0]->choice.INTEGER_0_255_ == 7);
		ASN_STRUCT_FREE(asn_DEF_AttributeMark, b);
	}
	ASN_STRUCT_FREE(asn_DEF_AttributeMark, m);
}

int
main(void) {
	check_round_trips();
	check_goldens();
	check_refused();
	check_constraints();
	check_json_order();
	check_list_of_sequences();
	check_mark();
	return 0;
}
