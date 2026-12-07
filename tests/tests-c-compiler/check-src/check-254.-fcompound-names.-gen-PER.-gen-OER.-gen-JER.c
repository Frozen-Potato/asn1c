/*
 * An open type whose identifier is named by a dotted path (X.682 10.7-10.10,
 * see 254-open-type-dotted-id-OK.asn1): "@n.id", "@sel.x.id", "@a.b.id" and
 * "@.n.id", with the identifier in a SEQUENCE, SET or CHOICE member, inline
 * or by a reference, before or after the open type, optional, and in the
 * groups of an extension addition. Every codec selects the type of the open
 * type by that identifier, and the constraint check compares them.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Seq-Before.h>
#include <Seq-After.h>
#include <Seq-Opt.h>
#include <Set-Before.h>
#include <Seq-Choice.h>
#include <Seq-Deep.h>
#include <Seq-Ref.h>
#include <Seq-Ref-Ch.h>
#include <Seq-Inner.h>
#include <Seq-Group-Same.h>
#include <Seq-Group-Root.h>
#include <Seq-Group-Back.h>
#include <Seq-Group-Two.h>
#include <Set-Group-Same.h>

/* What a value holds, whatever its type: the identifier and the open type. */
struct got {
	int has_id;	/* the member with the identifier is present */
	asn_int_t id;
	int has_v;	/* the open type is present */
	int kind;	/* the alternative: 1 BOOLEAN, 2 INTEGER, 3 UTF8String */
	asn_int_t ival;	/* BOOLEAN or INTEGER */
	char sval[16];	/* UTF8String */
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
typedef void(setid_f)(void *st, asn_int_t id);

/* IDP: pointer to the identifier (or 0), VP: pointer to the open type (or 0) */
#define ACCESS(NAME, T, IDP, VP)                                           \
	static void ex_##NAME(const void *st, struct got *g) {                 \
		const T *s = (const T *)st;                                        \
		const asn_int_t *ip = IDP;                                         \
		memset(g, 0, sizeof(*g));                                          \
		if(ip) {                                                           \
			g->has_id = 1;                                                 \
			g->id = *ip;                                                   \
		}                                                                  \
		if(VP) {                                                           \
			g->has_v = 1;                                                  \
			GOT_VAL(g, *(VP));                                             \
		}                                                                  \
	}                                                                      \
	static void set_##NAME(void *st, asn_int_t id) {                       \
		T *s = (T *)st;                                                    \
		asn_int_t *ip = IDP;                                               \
		assert(ip);                                                        \
		*ip = id;                                                          \
	}

ACCESS(seq_before, Seq_Before_t, &s->n.id, &s->v)
ACCESS(seq_after, Seq_After_t, &s->n.id, &s->v)
ACCESS(seq_opt, Seq_Opt_t, s->n ? &s->n->id : 0, s->v)
ACCESS(set_before, Set_Before_t, &s->n.id, &s->v)
ACCESS(seq_choice, Seq_Choice_t,
       s->sel.present == Seq_Choice__sel_PR_x ? &s->sel.choice.x.id : 0, s->v)
ACCESS(seq_deep, Seq_Deep_t, &s->a.b.id, &s->v)
ACCESS(seq_ref, Seq_Ref_t, &s->n.id, &s->v)
ACCESS(seq_ref_ch, Seq_Ref_Ch_t,
       s->n.present == Ref_Ch_PR_x ? &s->n.choice.x.id : 0, s->v)
ACCESS(seq_inner, Seq_Inner_t, &s->h.n.id, &s->h.v)
ACCESS(seq_group_same, Seq_Group_Same_t, s->ext1 ? &s->ext1->n.id : 0,
       s->ext1 ? &s->ext1->v : 0)
ACCESS(seq_group_root, Seq_Group_Root_t, &s->n.id, s->ext1 ? &s->ext1->v : 0)
ACCESS(seq_group_back, Seq_Group_Back_t, s->ext1 ? &s->ext1->n.id : 0, &s->v)
ACCESS(seq_group_two, Seq_Group_Two_t, s->ext1 ? &s->ext1->n.id : 0,
       s->ext2 ? &s->ext2->v : 0)
ACCESS(set_group_same, Set_Group_Same_t, s->ext1 ? &s->ext1->n.id : 0,
       s->ext1 ? &s->ext1->v : 0)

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
	ATS_DER, ATS_BER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};
#define NALL (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

struct want {
	int has_id;
	asn_int_t id;
	int has_v;
	int kind;
	asn_int_t ival;
	const char *sval;
};

static void
same(const struct got *g, const struct want *w) {
	assert(g->has_id == w->has_id);
	assert(g->has_v == w->has_v);
	if(w->has_id) assert(g->id == w->id);
	if(!w->has_v) return;
	assert(g->kind == w->kind);
	if(w->kind == 3)
		assert(strcmp(g->sval, w->sval) == 0);
	else
		assert(g->ival == w->ival);
}

/* Decode the JSON, then write it and read it back in every syntax. */
static void
check_value(asn_TYPE_descriptor_t *td, extract_f *ex, const char *json,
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
	for(i = 0; i < NALL; i++) {
		void *b = round_trip(td, all_syntaxes[i], a, 0, 0);
		ex(b, &g);
		same(&g, w);
		errlen = sizeof(err);
		assert(asn_check_constraints(td, b, err, &errlen) == 0);
		ASN_STRUCT_FREE(*td, b);
	}
	ASN_STRUCT_FREE(*td, a);
}

/*
 * An identifier that the set does not have (written by the encoders, which do
 * not know the set): the constraint check refuses it, and so do the decoders.
 * An identifier of another type than the open type's: the constraint check.
 */
static void
check_refused(asn_TYPE_descriptor_t *td, setid_f *set, const char *json) {
	void *a;
	size_t i;
	char err[100];
	size_t errlen = sizeof(err);

	decode_ok(td, ATS_JER, &a, json, strlen(json));	/* id 2, INTEGER 7 */
	set(a, 1);	/* the object of a BOOLEAN */
	assert(asn_check_constraints(td, a, err, &errlen) != 0);
	set(a, 9);	/* no object has it */
	errlen = sizeof(err);
	assert(asn_check_constraints(td, a, err, &errlen) != 0);
	for(i = 0; i < NALL; i++) {
		asn_encode_to_new_buffer_result_t er =
		    asn_encode_to_new_buffer(0, all_syntaxes[i], td, a);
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
	ASN_STRUCT_FREE(*td, a);
}

/* The JSON text fmt with @ID@ the identifier and @V@ the open type. */
static void
fill(char *out, size_t size, const char *fmt, int id, const char *v) {
	size_t n = 0;
	while(*fmt && n + 20 < size) {
		if(!strncmp(fmt, "@ID@", 4)) {
			n += (size_t)sprintf(out + n, "%d", id);
			fmt += 4;
		} else if(!strncmp(fmt, "@V@", 3)) {
			n += (size_t)sprintf(out + n, "%s", v);
			fmt += 3;
		} else {
			out[n++] = *fmt++;
		}
	}
	out[n] = 0;
}

/*
 * One type: `fmt` is the JSON text of its values, once per alternative of
 * the open type.
 */
static void
check_type(asn_TYPE_descriptor_t *td, extract_f *ex, setid_f *set,
           const char *fmt) {
	static const struct {
		int id;
		const char *val;	/* JSON of the open type */
		struct want w;
	} alt[] = {
		{1, "true", {1, 1, 1, 1, 1, ""}},
		{2, "7", {1, 2, 1, 2, 7, ""}},
		{3, "\"hi\"", {1, 3, 1, 3, 0, "hi"}},
	};
	size_t i;
	char json[300];
	for(i = 0; i < sizeof(alt) / sizeof(alt[0]); i++) {
		fill(json, sizeof(json), fmt, alt[i].id, alt[i].val);
		check_value(td, ex, json, &alt[i].w);
	}
	fill(json, sizeof(json), fmt, 2, "7");
	check_refused(td, set, json);
	/* the identifier of an object the set does not have */
	fill(json, sizeof(json), fmt, 9, "7");
	assert(decode_fails(td, ATS_JER, json, strlen(json)));
	/* the open type of another type than its identifier selects */
	fill(json, sizeof(json), fmt, 1, "7");
	assert(decode_fails(td, ATS_JER, json, strlen(json)));
}

#define TYPE(NAME, ASN, FMT)                                               \
	check_type(&asn_DEF_##ASN, ex_##NAME, set_##NAME, FMT)

static void
check_goldens(void) {
	/* Seq-Before: n { pad TRUE, id 2 } and v INTEGER 7 */
	static const char *json =
	    "{\"n\":{\"pad\":true,\"id\":2},\"v\":7}";
	static const uint8_t uper[] = {0x80, 0x01, 0x00, 0x83, 0x80};
	static const uint8_t aper[] = {0x80, 0x00, 0x02, 0x01, 0x07};
	static const uint8_t oer[] = {0xff, 0x00, 0x02, 0x01, 0x07};
	/* the open type is explicitly tagged [1] (X.680 31.2.7) */
	static const uint8_t der[] = {0x30, 0x0d, 0xa0, 0x06, 0x80, 0x01, 0xff,
	                              0x81, 0x01, 0x02, 0xa1, 0x03, 0x02, 0x01,
	                              0x07};
	void *a;
	void *b;
	struct got g;
	size_t i;
	static const struct {
		enum asn_transfer_syntax syntax;
		const uint8_t *bytes;
		size_t len;
	} gold[] = {
		{ATS_UNALIGNED_BASIC_PER, uper, sizeof(uper)},
		{ATS_ALIGNED_BASIC_PER, aper, sizeof(aper)},
		{ATS_BASIC_OER, oer, sizeof(oer)},
		{ATS_DER, der, sizeof(der)},
	};
	for(i = 0; i < sizeof(gold) / sizeof(gold[0]); i++) {
		size_t j;
		decode_ok(&asn_DEF_Seq_Before, ATS_JER, &a, json, strlen(json));
		b = round_trip(&asn_DEF_Seq_Before, gold[i].syntax, a, gold[i].bytes,
		               gold[i].len);
		ASN_STRUCT_FREE(asn_DEF_Seq_Before, b);
		ASN_STRUCT_FREE(asn_DEF_Seq_Before, a);

		decode_ok(&asn_DEF_Seq_Before, gold[i].syntax, &a, gold[i].bytes,
		          gold[i].len);
		ex_seq_before(a, &g);
		assert(g.has_id && g.id == 2 && g.has_v && g.kind == 2 && g.ival == 7);
		ASN_STRUCT_FREE(asn_DEF_Seq_Before, a);
		for(j = 0; j < gold[i].len; j++)
			assert(decode_fails(&asn_DEF_Seq_Before, gold[i].syntax,
			                    gold[i].bytes, j));
	}
}

/* The members that are absent: no identifier, so no open type. */
static void
check_absent(void) {
	struct want none = {0, 0, 0, 0, 0, ""};
	struct want only_id = {1, 3, 0, 0, 0, ""};
	const char *json;

	/* Seq-Opt: neither, or the identifier only (the open type is OPTIONAL) */
	check_value(&asn_DEF_Seq_Opt, ex_seq_opt, "{\"a\":true}", &none);
	check_value(&asn_DEF_Seq_Opt, ex_seq_opt, "{\"a\":false,\"n\":{\"id\":3}}",
	            &only_id);
	/* an open type with no identifier to select its type is refused */
	json = "{\"a\":true,\"v\":7}";
	assert(decode_fails(&asn_DEF_Seq_Opt, ATS_JER, json, strlen(json)));
	/* the CHOICE alternative that has no identifier */
	check_value(&asn_DEF_Seq_Choice, ex_seq_choice,
	            "{\"sel\":{\"y\":null},\"z\":true}", &none);
	json = "{\"sel\":{\"y\":null},\"v\":7,\"z\":true}";
	assert(decode_fails(&asn_DEF_Seq_Choice, ATS_JER, json, strlen(json)));
}

int
main(void) {
	TYPE(seq_before, Seq_Before,
	     "{\"n\":{\"pad\":true,\"id\":@ID@},\"v\":@V@}");
	TYPE(seq_after, Seq_After, "{\"v\":@V@,\"n\":{\"id\":@ID@,\"pad\":true}}");
	TYPE(seq_opt, Seq_Opt, "{\"a\":true,\"n\":{\"id\":@ID@},\"v\":@V@}");
	TYPE(set_before, Set_Before,
	     "{\"v\":@V@,\"n\":{\"pad\":true,\"id\":@ID@},\"z\":true}");
	TYPE(seq_choice, Seq_Choice,
	     "{\"sel\":{\"x\":{\"id\":@ID@}},\"v\":@V@,\"z\":true}");
	TYPE(seq_deep, Seq_Deep, "{\"a\":{\"b\":{\"id\":@ID@}},\"v\":@V@}");
	TYPE(seq_ref, Seq_Ref, "{\"n\":{\"pad\":false,\"id\":@ID@},\"v\":@V@}");
	TYPE(seq_ref_ch, Seq_Ref_Ch,
	     "{\"v\":@V@,\"n\":{\"x\":{\"pad\":true,\"id\":@ID@}}}");
	TYPE(seq_inner, Seq_Inner,
	     "{\"top\":true,\"h\":{\"n\":{\"id\":@ID@},\"v\":@V@}}");
	TYPE(seq_group_same, Seq_Group_Same,
	     "{\"a\":true,\"n\":{\"id\":@ID@},\"v\":@V@}");
	TYPE(seq_group_root, Seq_Group_Root,
	     "{\"n\":{\"id\":@ID@},\"v\":@V@,\"x\":true}");
	TYPE(seq_group_back, Seq_Group_Back,
	     "{\"v\":@V@,\"n\":{\"id\":@ID@},\"x\":true}");
	TYPE(seq_group_two, Seq_Group_Two,
	     "{\"a\":true,\"n\":{\"id\":@ID@},\"v\":@V@}");
	TYPE(set_group_same, Set_Group_Same,
	     "{\"a\":true,\"n\":{\"id\":@ID@},\"v\":@V@}");
	check_goldens();
	check_absent();
	return 0;
}
