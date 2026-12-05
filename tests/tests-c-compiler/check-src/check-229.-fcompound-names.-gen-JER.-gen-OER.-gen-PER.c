/*
 * An open type inside an extension addition group [[ ]] of a SEQUENCE and of
 * a SET (see 229-group-open-type-OK.asn1), in every codec: with its
 * identifier in the same group, in the root, after the group, in another
 * group (X.682 10.10: the "@" notation names a component of the enclosing
 * set or sequence type, a [[ ]] group is not such a type), and the open type
 * in the root with its identifier in the group. Goldens for PER, aligned PER
 * and OER (decoded by hand in the report of the change), the identifier of an
 * object the set does not have, and every proper prefix of a golden.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Seq-Same.h>
#include <Seq-Dot.h>
#include <Seq-Root.h>
#include <Seq-Back.h>
#include <Seq-Later.h>
#include <Seq-Two.h>
#include <Seq-Rev.h>
#include <Set-Same.h>
#include <Set-Root.h>
#include <Set-Back.h>
#include <Set-Later.h>
#include <Set-Two.h>
#include <Set-Rev.h>

/* What a value holds, whatever its type: the identifier and the open type. */
struct got {
	int has_group;	/* the group with the open type is present */
	asn_int_t id;
	int kind;	/* the alternative: 1 BOOLEAN, 2 INTEGER, 3 UTF8String */
	asn_int_t ival;	/* BOOLEAN or INTEGER */
	char sval[16];	/* UTF8String */
	int other;	/* the BOOLEAN member next to them, or -1 */
};

#define GOT_VAL(g, v)                                                      \
	do {                                                                   \
		(g)->kind = (int)(v).present;                                      \
		if((v).present == 1) (g)->ival = ((v).choice.BOOLEAN != 0);        \
		if((v).present == 2) (g)->ival = (v).choice.INTEGER_0_255_;        \
		if((v).present == 3) {                                             \
			size_t n_ = (v).choice.UTF8String_SIZE_0_8_.size;              \
			assert(n_ < sizeof((g)->sval));                                \
			memcpy((g)->sval, (v).choice.UTF8String_SIZE_0_8_.buf, n_);    \
			(g)->sval[n_] = 0;                                             \
		}                                                                  \
	} while(0)

typedef void(extract_f)(const void *st, struct got *g);

#define EXTRACT_SAME(NAME, T, ID, VAL)                                     \
	static void NAME(const void *st, struct got *g) {                      \
		const T *s = (const T *)st;                                        \
		memset(g, 0, sizeof(*g));                                          \
		g->other = (s->a != 0);                                                 \
		if(!s->ext1) return;                                               \
		g->has_group = 1;                                                  \
		g->id = s->ext1->ID;                                               \
		GOT_VAL(g, s->ext1->VAL);                                          \
	}
EXTRACT_SAME(ex_seq_same, Seq_Same_t, gid, gvalue)
EXTRACT_SAME(ex_seq_dot, Seq_Dot_t, did, dvalue)
EXTRACT_SAME(ex_set_same, Set_Same_t, gid, gvalue)

#define EXTRACT_ROOT(NAME, T, ID, VAL)                                     \
	static void NAME(const void *st, struct got *g) {                      \
		const T *s = (const T *)st;                                        \
		memset(g, 0, sizeof(*g));                                          \
		g->id = s->ID;                                                     \
		g->other = -1;                                                     \
		if(!s->ext1) return;                                               \
		g->has_group = 1;                                                  \
		GOT_VAL(g, s->ext1->VAL);                                          \
		g->other = (s->ext1->rx != 0);                                          \
	}
EXTRACT_ROOT(ex_seq_root, Seq_Root_t, rid, rvalue)
EXTRACT_ROOT(ex_set_root, Set_Root_t, rid, rvalue)

#define EXTRACT_BACK(NAME, T)                                              \
	static void NAME(const void *st, struct got *g) {                      \
		const T *s = (const T *)st;                                        \
		memset(g, 0, sizeof(*g));                                          \
		g->other = -1;                                                     \
		GOT_VAL(g, s->bvalue);                                             \
		if(!s->ext1) return;                                               \
		g->has_group = 1;                                                  \
		g->id = s->ext1->bid;                                              \
		g->other = (s->ext1->bx != 0);                                          \
	}
EXTRACT_BACK(ex_seq_back, Seq_Back_t)
EXTRACT_BACK(ex_set_back, Set_Back_t)

#define EXTRACT_LATER(NAME, T)                                             \
	static void NAME(const void *st, struct got *g) {                      \
		const T *s = (const T *)st;                                        \
		memset(g, 0, sizeof(*g));                                          \
		g->other = -1;                                                     \
		if(s->lid) g->id = *s->lid;                                        \
		if(!s->ext1) return;                                               \
		g->has_group = 1;                                                  \
		GOT_VAL(g, s->ext1->lvalue);                                       \
		g->other = (s->ext1->lx != 0);                                          \
	}
EXTRACT_LATER(ex_seq_later, Seq_Later_t)
EXTRACT_LATER(ex_set_later, Set_Later_t)

#define EXTRACT_TWO(NAME, T)                                               \
	static void NAME(const void *st, struct got *g) {                      \
		const T *s = (const T *)st;                                        \
		memset(g, 0, sizeof(*g));                                          \
		g->other = (s->a != 0);                                                 \
		if(!s->ext1 || !s->ext2) return;                                   \
		g->has_group = 1;                                                  \
		g->id = s->ext1->tid;                                              \
		GOT_VAL(g, s->ext2->tvalue);                                       \
	}
EXTRACT_TWO(ex_seq_two, Seq_Two_t)
EXTRACT_TWO(ex_set_two, Set_Two_t)

#define EXTRACT_REV(NAME, T)                                               \
	static void NAME(const void *st, struct got *g) {                      \
		const T *s = (const T *)st;                                        \
		memset(g, 0, sizeof(*g));                                          \
		g->other = (s->a != 0);                                                 \
		if(!s->ext1 || !s->ext2) return;                                   \
		g->has_group = 1;                                                  \
		g->id = s->ext2->vid;                                              \
		GOT_VAL(g, s->ext1->vvalue);                                       \
	}
EXTRACT_REV(ex_seq_rev, Seq_Rev_t)
EXTRACT_REV(ex_set_rev, Set_Rev_t)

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
	if(golden) {
		if((size_t)er.result.encoded != golden_len
		   || memcmp(er.buffer, golden, golden_len)) {
			size_t i;
			fprintf(stderr, "%s syntax %d:", td->name, (int)syntax);
			for(i = 0; i < (size_t)er.result.encoded; i++)
				fprintf(stderr, " %02x", ((uint8_t *)er.buffer)[i]);
			fprintf(stderr, "\n");
			assert(0);
		}
	}
	decode_ok(td, syntax, &back, er.buffer, (size_t)er.result.encoded);
	er2 = asn_encode_to_new_buffer(0, syntax, td, back);
	assert(er2.buffer && er2.result.encoded == er.result.encoded);
	assert(memcmp(er.buffer, er2.buffer, (size_t)er.result.encoded) == 0);
	free(er.buffer);
	free(er2.buffer);
	return back;
}

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BASIC_XER, ATS_JER_MINIFIED
};
/*
 * The BER/DER and XER decoders of a SEQUENCE read the members in order, so
 * they need the identifier before its open type; so do they in a group of a
 * SET, which they decode component by component (KNOWN-ISSUES).
 */
static const enum asn_transfer_syntax id_after_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_JER_MINIFIED
};
#define NALL (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))
#define NAFTER (sizeof(id_after_syntaxes) / sizeof(id_after_syntaxes[0]))

struct want {
	int has_group;
	asn_int_t id;
	int kind;
	asn_int_t ival;
	const char *sval;
	int other;
};

static void
same(const struct got *g, const struct want *w) {
	assert(g->has_group == w->has_group);
	if(!w->has_group) return;	/* only the group matters then */
	assert(g->id == w->id);
	assert(g->kind == w->kind);
	if(w->kind == 3)
		assert(strcmp(g->sval, w->sval) == 0);
	else
		assert(g->ival == w->ival);
	assert(g->other == w->other);
}

/*
 * Decode the JSON, then write it and read it back in every syntax of the
 * list, and check the value each time.
 */
static void
check_value(asn_TYPE_descriptor_t *td, extract_f *ex,
            const enum asn_transfer_syntax *syn, size_t nsyn, const char *json,
            const struct want *w) {
	void *a;
	struct got g;
	size_t i;
	char err[100];
	size_t errlen = sizeof(err);

	decode_ok(td, ATS_JER, &a, json, strlen(json));
	ex(a, &g);
	same(&g, w);
	/* the identifier selects the open type's alternative (X.682 10.19) */
	assert(asn_check_constraints(td, a, err, &errlen) == 0);
	for(i = 0; i < nsyn; i++) {
		void *b = round_trip(td, syn[i], a, 0, 0);
		ex(b, &g);
		same(&g, w);
		errlen = sizeof(err);
		assert(asn_check_constraints(td, b, err, &errlen) == 0);
		ASN_STRUCT_FREE(*td, b);
	}
	ASN_STRUCT_FREE(*td, a);
}

/* How the JSON of a type is written. */
struct names {
	const char *prefix;	/* JSON members before the identifier */
	const char *id;		/* JSON key of the identifier */
	const char *value;	/* JSON key of the open type */
	const char *extra;	/* JSON members after the open type */
	const char *no_group;	/* JSON of a value without the group, or 0 */
	int after_id_only;	/* BER, DER and XER cannot decode it (above) */
};

/* The three alternatives of the open type, the members of the JSON object in
 * another order, and the group absent. */
static void
check_type(asn_TYPE_descriptor_t *td, extract_f *ex, const struct names *n) {
	static const struct {
		int id;
		const char *val;	/* JSON of the open type */
		struct want w;
	} alt[] = {
		{1, "true", {1, 1, 1, 1, "", 1}},
		{2, "7", {1, 2, 2, 7, "", 1}},
		{3, "\"hi\"", {1, 3, 3, 0, "hi", 1}},
	};
	const enum asn_transfer_syntax *syn =
	    n->after_id_only ? id_after_syntaxes : all_syntaxes;
	size_t nsyn = n->after_id_only ? NAFTER : NALL;
	size_t i;
	char json[200];
	struct want w;

	for(i = 0; i < sizeof(alt) / sizeof(alt[0]); i++) {
		w = alt[i].w;
		snprintf(json, sizeof(json), "{%s\"%s\":%d,\"%s\":%s%s}", n->prefix,
		         n->id, alt[i].id, n->value, alt[i].val, n->extra);
		check_value(td, ex, syn, nsyn, json, &w);
	}

	/* the members of the JSON object in another order */
	snprintf(json, sizeof(json), "{%s\"%s\":7,\"%s\":2%s}", n->prefix,
	         n->value, n->id, n->extra);
	w = alt[1].w;
	check_value(td, ex, syn, nsyn, json, &w);

	if(n->no_group) {
		memset(&w, 0, sizeof(w));
		check_value(td, ex, syn, nsyn, n->no_group, &w);
	}
}

/* A JSON text the type must refuse. */
static void
refuse_json(asn_TYPE_descriptor_t *td, const char *json) {
	assert(decode_fails(td, ATS_JER, json, strlen(json)));
}

/*
 * An identifier that the set does not have, written in every syntax by
 * the encoder (it does not know the set): the decoders refuse it, and the
 * constraint check does.
 */
static void
refuse_unknown_id(asn_TYPE_descriptor_t *td, void *st) {
	size_t i;
	char err[100];
	size_t errlen = sizeof(err);

	assert(asn_check_constraints(td, st, err, &errlen) != 0);
	for(i = 0; i < NALL; i++) {
		asn_encode_to_new_buffer_result_t er =
		    asn_encode_to_new_buffer(0, all_syntaxes[i], td, st);
		/* JER checks the identifier too, when it writes the open type */
		if(!er.buffer || er.result.encoded <= 0) {
			assert(all_syntaxes[i] == ATS_JER_MINIFIED);
			free(er.buffer);
			continue;
		}
		assert(decode_fails(td, all_syntaxes[i], er.buffer,
		                    (size_t)er.result.encoded));
		free(er.buffer);
	}
}

static void
check_unknown_and_wrong(void) {
	Seq_Same_t *a;
	Seq_Root_t *b;
	Set_Same_t *c;
	Set_Root_t *d;
	Seq_Back_t *e;
	const char *json;
	char err[100];
	size_t errlen = sizeof(err);

	json = "{\"a\":true,\"gid\":2,\"gvalue\":7}";
	decode_ok(&asn_DEF_Seq_Same, ATS_JER, (void **)&a, json, strlen(json));
	a->ext1->gid = 9;	/* no object has it */
	refuse_unknown_id(&asn_DEF_Seq_Same, a);
	a->ext1->gid = 1;	/* the object of a BOOLEAN, the value is INTEGER */
	errlen = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_Seq_Same, a, err, &errlen) != 0);
	ASN_STRUCT_FREE(asn_DEF_Seq_Same, a);

	json = "{\"rid\":2,\"rvalue\":7,\"rx\":true}";
	decode_ok(&asn_DEF_Seq_Root, ATS_JER, (void **)&b, json, strlen(json));
	b->rid = 9;
	refuse_unknown_id(&asn_DEF_Seq_Root, b);
	b->rid = 3;	/* the identifier in the root selects another type */
	errlen = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_Seq_Root, b, err, &errlen) != 0);
	ASN_STRUCT_FREE(asn_DEF_Seq_Root, b);

	json = "{\"bvalue\":7,\"bid\":2,\"bx\":true}";
	decode_ok(&asn_DEF_Seq_Back, ATS_JER, (void **)&e, json, strlen(json));
	e->ext1->bid = 9;
	refuse_unknown_id(&asn_DEF_Seq_Back, e);
	e->ext1->bid = 3;
	errlen = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_Seq_Back, e, err, &errlen) != 0);
	ASN_STRUCT_FREE(asn_DEF_Seq_Back, e);

	json = "{\"a\":true,\"gid\":2,\"gvalue\":7}";
	decode_ok(&asn_DEF_Set_Same, ATS_JER, (void **)&c, json, strlen(json));
	c->ext1->gid = 9;
	refuse_unknown_id(&asn_DEF_Set_Same, c);
	ASN_STRUCT_FREE(asn_DEF_Set_Same, c);

	json = "{\"rid\":2,\"rvalue\":7,\"rx\":true}";
	decode_ok(&asn_DEF_Set_Root, ATS_JER, (void **)&d, json, strlen(json));
	d->rid = 9;
	refuse_unknown_id(&asn_DEF_Set_Root, d);
	d->rid = 1;
	errlen = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_Set_Root, d, err, &errlen) != 0);
	ASN_STRUCT_FREE(asn_DEF_Set_Root, d);

	/* JSON: an unknown id, no id, no value, a member twice */
	refuse_json(&asn_DEF_Seq_Same, "{\"a\":true,\"gid\":9,\"gvalue\":7}");
	refuse_json(&asn_DEF_Seq_Same, "{\"a\":true,\"gvalue\":7}");
	refuse_json(&asn_DEF_Seq_Same, "{\"a\":true,\"gid\":2}");
	refuse_json(&asn_DEF_Seq_Same,
	            "{\"a\":true,\"gid\":2,\"gvalue\":7,\"gvalue\":7}");
	refuse_json(&asn_DEF_Seq_Root, "{\"rid\":9,\"rvalue\":7,\"rx\":true}");
	refuse_json(&asn_DEF_Seq_Root, "{\"rvalue\":7,\"rx\":true}");
	refuse_json(&asn_DEF_Seq_Back, "{\"bvalue\":7,\"bid\":9,\"bx\":true}");
	refuse_json(&asn_DEF_Set_Root, "{\"rid\":9,\"rvalue\":7,\"rx\":true}");
	refuse_json(&asn_DEF_Set_Back, "{\"bvalue\":7,\"bid\":9,\"bx\":true}");
	refuse_json(&asn_DEF_Seq_Rev, "{\"a\":true,\"vvalue\":7,\"vid\":9}");
	/* the group needs all its components (X.680 25.13) */
	refuse_json(&asn_DEF_Seq_Root, "{\"rid\":2,\"rvalue\":7}");
}

/*
 * The golden bytes of a value in one syntax; the value (in JSON) is encoded
 * to them, they decode to the value, and every proper prefix is refused.
 */
static void
check_golden(asn_TYPE_descriptor_t *td, extract_f *ex, const char *json,
             enum asn_transfer_syntax syntax, const uint8_t *bytes, size_t len,
             const struct want *w) {
	void *a;
	void *b;
	struct got g;
	size_t i;

	decode_ok(td, ATS_JER, &a, json, strlen(json));
	b = round_trip(td, syntax, a, bytes, len);	/* encodes to the bytes */
	ex(b, &g);
	same(&g, w);
	ASN_STRUCT_FREE(*td, b);
	ASN_STRUCT_FREE(*td, a);

	decode_ok(td, syntax, &a, bytes, len);
	ex(a, &g);
	same(&g, w);
	ASN_STRUCT_FREE(*td, a);

	for(i = 0; i < len; i++) assert(decode_fails(td, syntax, bytes, i));
}

static void
check_goldens(void) {
	/* Seq-Same: a TRUE, the group with gid 2 and gvalue INTEGER 7 */
	static const char *same_json = "{\"a\":true,\"gid\":2,\"gvalue\":7}";
	static const uint8_t same_uper[] = {0xc0, 0xc0, 0x80, 0x00, 0x40, 0x20, 0xe0};
	static const uint8_t same_aper[] = {0xc0, 0xc0, 0x04, 0x00, 0x02, 0x01, 0x07};
	static const uint8_t same_oer[] = {0x80, 0xff, 0x02, 0x06, 0x80,
	                                   0x04, 0x00, 0x02, 0x01, 0x07};
	static const struct want same_w = {1, 2, 2, 7, "", 1};
	/* Seq-Root: rid 2 in the root, the group with rvalue 7 and rx TRUE */
	static const char *root_json = "{\"rid\":2,\"rvalue\":7,\"rx\":true}";
	static const uint8_t root_uper[] = {0x80, 0x01, 0x00, 0x81,
	                                    0x80, 0x83, 0xc0, 0x00};
	static const uint8_t root_aper[] = {0x80, 0x00, 0x02, 0x01,
	                                    0x03, 0x01, 0x07, 0x80};
	static const uint8_t root_oer[] = {0x80, 0x00, 0x02, 0x02, 0x07,
	                                   0x80, 0x03, 0x01, 0x07, 0xff};
	static const struct want root_w = {1, 2, 2, 7, "", 1};
	/* Seq-Back: bvalue 7 in the root, the group with bid 2 and bx TRUE */
	static const char *back_json = "{\"bvalue\":7,\"bid\":2,\"bx\":true}";
	static const uint8_t back_uper[] = {0x80, 0x83, 0x80, 0x81,
	                                    0x80, 0x01, 0x40, 0x00};
	static const uint8_t back_aper[] = {0x80, 0x01, 0x07, 0x01,
	                                    0x03, 0x00, 0x02, 0x80};
	static const uint8_t back_oer[] = {0x80, 0x01, 0x07, 0x02, 0x07,
	                                   0x80, 0x03, 0x00, 0x02, 0xff};
	static const struct want back_w = {1, 2, 2, 7, "", 1};

	check_golden(&asn_DEF_Seq_Same, ex_seq_same, same_json,
	             ATS_UNALIGNED_BASIC_PER, same_uper, sizeof(same_uper), &same_w);
	check_golden(&asn_DEF_Seq_Same, ex_seq_same, same_json,
	             ATS_ALIGNED_BASIC_PER, same_aper, sizeof(same_aper), &same_w);
	check_golden(&asn_DEF_Seq_Same, ex_seq_same, same_json, ATS_BASIC_OER,
	             same_oer, sizeof(same_oer), &same_w);

	check_golden(&asn_DEF_Seq_Root, ex_seq_root, root_json,
	             ATS_UNALIGNED_BASIC_PER, root_uper, sizeof(root_uper), &root_w);
	check_golden(&asn_DEF_Seq_Root, ex_seq_root, root_json,
	             ATS_ALIGNED_BASIC_PER, root_aper, sizeof(root_aper), &root_w);
	check_golden(&asn_DEF_Seq_Root, ex_seq_root, root_json, ATS_BASIC_OER,
	             root_oer, sizeof(root_oer), &root_w);

	check_golden(&asn_DEF_Seq_Back, ex_seq_back, back_json,
	             ATS_UNALIGNED_BASIC_PER, back_uper, sizeof(back_uper), &back_w);
	check_golden(&asn_DEF_Seq_Back, ex_seq_back, back_json,
	             ATS_ALIGNED_BASIC_PER, back_aper, sizeof(back_aper), &back_w);
	check_golden(&asn_DEF_Seq_Back, ex_seq_back, back_json, ATS_BASIC_OER,
	             back_oer, sizeof(back_oer), &back_w);

	/* a SET with the same members is encoded the same (X.691 21.1) */
	{
		static const char *sj = "{\"rid\":2,\"rvalue\":7,\"rx\":true}";
		check_golden(&asn_DEF_Set_Root, ex_set_root, sj,
		             ATS_UNALIGNED_BASIC_PER, root_uper, sizeof(root_uper),
		             &root_w);
		check_golden(&asn_DEF_Set_Root, ex_set_root, sj, ATS_BASIC_OER,
		             root_oer, sizeof(root_oer), &root_w);
	}
}

/*
 * Only the decoders write the pointer from a group to its holder
 * (_asn_outer): a value built by the user, never decoded, has it NULL, and
 * one held in read-only memory is encoded and checked without a write.
 */
static const struct Seq_Root__ext1 ro_group = {
	{Seq_Root__ext1__rvalue_PR_INTEGER_0_255_, {7}, {0, 0, 0, 0, 0}}, 1, 0,
	{0, 0, 0, 0, 0}};

static void
same_encodings(asn_TYPE_descriptor_t *td, const void *st, const void *ref) {
	size_t i;
	char err[100];
	size_t errlen = sizeof(err);

	assert(asn_check_constraints(td, st, err, &errlen) == 0);
	for(i = 0; i < NALL; i++) {
		asn_encode_to_new_buffer_result_t a =
		    asn_encode_to_new_buffer(0, all_syntaxes[i], td, st);
		asn_encode_to_new_buffer_result_t b =
		    asn_encode_to_new_buffer(0, all_syntaxes[i], td, ref);
		assert(a.buffer && b.buffer && a.result.encoded > 0);
		assert(a.result.encoded == b.result.encoded);
		assert(memcmp(a.buffer, b.buffer, (size_t)a.result.encoded) == 0);
		free(a.buffer);
		free(b.buffer);
	}
}

static void
check_outer_null(void) {
	const char *json = "{\"rid\":2,\"rvalue\":7,\"rx\":true}";
	Seq_Root_t *ref;
	Seq_Root_t built;
	Set_Root_t *sref;
	Set_Root_t sbuilt;
	asn_TYPE_descriptor_t *gtd;
	asn_encode_to_new_buffer_result_t er;
	char err[100];
	size_t errlen = sizeof(err);

	/* a user-built value: _asn_outer is NULL; read-only group */
	decode_ok(&asn_DEF_Seq_Root, ATS_JER, (void **)&ref, json, strlen(json));
	memset(&built, 0, sizeof(built));
	built.rid = 2;
	built.ext1 = (struct Seq_Root__ext1 *)(uintptr_t)&ro_group;
	assert(ro_group._asn_outer == 0);
	same_encodings(&asn_DEF_Seq_Root, &built, ref);
	assert(ro_group._asn_outer == 0);
	/* the check of the OUTER structure still refuses a wrong alternative */
	built.rid = 3;
	errlen = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_Seq_Root, &built, err, &errlen) != 0);
	assert(ro_group._asn_outer == 0);
	ASN_STRUCT_FREE(asn_DEF_Seq_Root, ref);

	decode_ok(&asn_DEF_Set_Root, ATS_JER, (void **)&sref, json, strlen(json));
	memset(&sbuilt, 0, sizeof(sbuilt));
	sbuilt.rid = 2;
	/* the group of the SET has the same members */
	{
		static const struct Set_Root__ext1 sro = {
			{Set_Root__ext1__rvalue_PR_INTEGER_0_255_, {7}, {0, 0, 0, 0, 0}},
			1, 0, {0, 0, 0, 0, 0}};
		sbuilt.ext1 = (struct Set_Root__ext1 *)(uintptr_t)&sro;
		ASN_SET_MKPRESENT(&sbuilt._presence_map, 0);
		ASN_SET_MKPRESENT(&sbuilt._presence_map, 1);
		same_encodings(&asn_DEF_Set_Root, &sbuilt, sref);
		assert(sro._asn_outer == 0);
		sbuilt.rid = 1;
		errlen = sizeof(err);
		assert(asn_check_constraints(&asn_DEF_Set_Root, &sbuilt, err, &errlen)
		       != 0);
		assert(sro._asn_outer == 0);
	}
	ASN_STRUCT_FREE(asn_DEF_Set_Root, sref);

	/* a group alone has no holder: no crash; the check has nothing to compare
	 * the open type with and accepts, JER refuses to write it */
	gtd = asn_DEF_Seq_Root.elements[1].type;
	errlen = sizeof(err);
	assert(asn_check_constraints(gtd, &ro_group, err, &errlen) == 0);
	er = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, gtd, &ro_group);
	assert(er.result.encoded == -1);
	free(er.buffer);
	assert(ro_group._asn_outer == 0);
}

int
main(void) {
	static const struct names seq_same = {
		"\"a\":true,", "gid", "gvalue", "", "{\"a\":true}", 0};
	static const struct names seq_dot = {
		"\"a\":true,", "did", "dvalue", "", "{\"a\":true}", 0};
	static const struct names seq_root = {
		"", "rid", "rvalue", ",\"rx\":true", "{\"rid\":2}", 0};
	static const struct names seq_back = {
		"", "bid", "bvalue", ",\"bx\":true", 0, 1};
	static const struct names seq_later = {
		"\"a\":true,", "lid", "lvalue", ",\"lx\":true", "{\"a\":true}", 1};
	static const struct names seq_two = {
		"\"a\":true,", "tid", "tvalue", "", "{\"a\":true}", 0};
	static const struct names seq_rev = {
		"\"a\":true,", "vid", "vvalue", "", "{\"a\":true}", 1};

	check_type(&asn_DEF_Seq_Same, ex_seq_same, &seq_same);
	check_type(&asn_DEF_Seq_Dot, ex_seq_dot, &seq_dot);
	check_type(&asn_DEF_Seq_Root, ex_seq_root, &seq_root);
	check_type(&asn_DEF_Seq_Back, ex_seq_back, &seq_back);
	check_type(&asn_DEF_Seq_Later, ex_seq_later, &seq_later);
	check_type(&asn_DEF_Seq_Two, ex_seq_two, &seq_two);
	check_type(&asn_DEF_Seq_Rev, ex_seq_rev, &seq_rev);

	{
		/* The SETs, with the same JSON; BER, DER and XER of a SET set
		 * the open type of the root aside, but not one of a group */
		struct names n;
		n = seq_same;
		check_type(&asn_DEF_Set_Same, ex_set_same, &n);
		n = seq_root;
		check_type(&asn_DEF_Set_Root, ex_set_root, &n);
		n = seq_back;
		n.after_id_only = 0;
		check_type(&asn_DEF_Set_Back, ex_set_back, &n);
		n = seq_later;
		check_type(&asn_DEF_Set_Later, ex_set_later, &n);
		n = seq_two;
		check_type(&asn_DEF_Set_Two, ex_set_two, &n);
		n = seq_rev;
		check_type(&asn_DEF_Set_Rev, ex_set_rev, &n);
	}

	check_unknown_and_wrong();
	check_goldens();
	check_outer_null();
	return 0;
}
