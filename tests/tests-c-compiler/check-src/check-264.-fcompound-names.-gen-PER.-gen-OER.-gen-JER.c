/*
 * A component relation constraint that names a component outside the
 * SEQUENCE or SET that holds the open type (see 264-at-outer-chain-OK.asn1):
 * "@id" is a component of the outermost textually enclosing set, sequence or
 * choice type (X.682 10.10 a)), "@..id", "@...id" move up through the
 * enclosing set, set-of, sequence, sequence-of and choice types (10.10 b),
 * the ErrorMessage example). The structures between the open type and the
 * type with the identifier have a member _asn_outer, set by the decoders.
 * Round trips in every codec, a value of another type than the identifier
 * selects (the constraint check, the JER encoder and every decoder refuse
 * it), an absent identifier (X.682 10.18), JSON members in any order, the
 * identifier that is an alternative of the CHOICE that holds the value.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <ErrMsg.h>
#include <Out.h>
#include <Up.h>
#include <ChL.h>
#include <Opt.h>
#include <Lst.h>
#include <Ext.h>
#include <Grp.h>
#include <SetL.h>
#include <Ct.h>
#include <ExtL.h>
#include <GrpL.h>

/* The value of an open type: kind 1 is BOOLEAN true, 2 is INTEGER 77 */
#define SETV(v, PFX, kind)                                                 \
	do {                                                                   \
		if((kind) == 1) {                                                  \
			(v)->present = PFX##_PR_BOOLEAN;                               \
			(v)->choice.BOOLEAN = 1;                                       \
		} else if((kind) == 2) {                                           \
			(v)->present = PFX##_PR_INTEGER_0_255_;                        \
			(v)->choice.INTEGER_0_255_ = 77;                               \
		}                                                                  \
	} while(0)
#define GETV(v, PFX)                                                       \
	((v)->present == PFX##_PR_BOOLEAN                                      \
	     ? ((v)->choice.BOOLEAN ? 1 : 0)                                   \
	     : (v)->present == PFX##_PR_INTEGER_0_255_                         \
	           ? ((v)->choice.INTEGER_0_255_ == 77 ? 2 : 0)                \
	           : 0)

/* mk(id, kind): a value; get(st, &kind): the identifier (-1: absent),
 * kind 0 when there is no value of the type */
typedef void *(mk_f)(int id, int kind);
typedef int(get_f)(const void *st, int *kind);

#define SIMPLE(NAME, T, SETUP, ID, VP, PFX)                                \
	static void *NAME##_mk(int id, int kind) {                             \
		T *s = (T *)calloc(1, sizeof(*s));                                 \
		SETUP;                                                             \
		SETV(VP, PFX, kind);                                               \
		return s;                                                          \
	}                                                                      \
	static int NAME##_get(const void *st, int *kind) {                     \
		const T *s = (const T *)st;                                        \
		*kind = GETV(VP, PFX);                                             \
		return ID;                                                         \
	}

SIMPLE(out, Out_t, s->id = id, s->id, &s->inner.v, Out__inner__v)
SIMPLE(up, Up_t, s->a.id = id, s->a.id, &s->a.b.v, Up__a__b__v)
SIMPLE(chl, ChL_t,
       (s->id = id, s->c.present = ChL__c_PR_x),
       s->id, &s->c.choice.x.v, ChL__c__x__v)
SIMPLE(ext, Ext_t,
       (s->id = id, s->s = (struct Ext__s *)calloc(1, sizeof(*s->s))),
       s->id, &s->s->v, Ext__s__v)
SIMPLE(grp, Grp_t,
       (s->id = id, s->ext1 = (struct Grp__ext1 *)calloc(1, sizeof(*s->ext1))),
       s->id, &s->ext1->s.v, Grp__ext1__s__v)
SIMPLE(setl, SetL_t,
       (s->id = id, s->s.a = 1,
        ASN_SET_MKPRESENT(&s->s._presence_map, 0),
        ASN_SET_MKPRESENT(&s->s._presence_map, 1)),
       s->id, &s->s.v, SetL__s__v)

/* OPTIONAL identifier and OPTIONAL link: id -1 is absent, kind 0 no link */
static void *
opt_mk(int id, int kind) {
	Opt_t *s = (Opt_t *)calloc(1, sizeof(*s));
	if(id >= 0) {
		s->id = (asn_int_t *)calloc(1, sizeof(*s->id));
		*s->id = id;
	}
	if(kind) {
		s->o = (struct Opt__o *)calloc(1, sizeof(*s->o));
		SETV(&s->o->w, Opt__o__w, kind);
	}
	return s;
}
static int
opt_get(const void *st, int *kind) {
	const Opt_t *s = (const Opt_t *)st;
	*kind = s->o ? GETV(&s->o->w, Opt__o__w) : 0;
	return s->id ? (int)*s->id : -1;
}

/* Ct: kind 3 is the alternative id (the value is the identifier) */
static void *
ct_mk(int id, int kind) {
	Ct_t *s = (Ct_t *)calloc(1, sizeof(*s));
	if(kind == 3) {
		s->present = Ct_PR_id;
		s->choice.id = id;
	} else {
		s->present = Ct_PR_s;
		SETV(&s->choice.s.v, Ct__s__v, kind);
	}
	return s;
}
static int
ct_get(const void *st, int *kind) {
	const Ct_t *s = (const Ct_t *)st;
	if(s->present == Ct_PR_id) {
		*kind = 3;
		return (int)s->choice.id;
	}
	*kind = GETV(&s->choice.s.v, Ct__s__v);
	return -1;
}

/* Lst: the elements are open types, two of them (kind, then kind) */
static void *
lst_mk(int id, int kind) {
	Lst_t *s = (Lst_t *)calloc(1, sizeof(*s));
	int i;
	s->id = id;
	for(i = 0; i < 2; i++) {
		struct Lst__inner__vals__Member *m =
		    (struct Lst__inner__vals__Member *)calloc(1, sizeof(*m));
		SETV(m, Lst__inner__vals__Member, kind);
		assert(ASN_SEQUENCE_ADD(&s->inner.vals.list, m) == 0);
	}
	return s;
}
static int
lst_get(const void *st, int *kind) {
	const Lst_t *s = (const Lst_t *)st;
	int i;
	assert(s->inner.vals.list.count == 2);
	*kind = GETV(s->inner.vals.list.array[0], Lst__inner__vals__Member);
	for(i = 1; i < 2; i++)
		assert(GETV(s->inner.vals.list.array[i], Lst__inner__vals__Member)
		       == *kind);
	return s->id;
}

/* ExtL, GrpL: the list is an extension addition, or in a [[ ]] group */
static void *
extl_mk(int id, int kind) {
	ExtL_t *s = (ExtL_t *)calloc(1, sizeof(*s));
	int i;
	s->id = id;
	s->vals = (struct ExtL__vals *)calloc(1, sizeof(*s->vals));
	for(i = 0; i < 2; i++) {
		struct ExtL__vals__Member *m =
		    (struct ExtL__vals__Member *)calloc(1, sizeof(*m));
		SETV(m, ExtL__vals__Member, kind);
		assert(ASN_SEQUENCE_ADD(&s->vals->list, m) == 0);
	}
	return s;
}
static int
extl_get(const void *st, int *kind) {
	const ExtL_t *s = (const ExtL_t *)st;
	assert(s->vals && s->vals->list.count == 2);
	*kind = GETV(s->vals->list.array[0], ExtL__vals__Member);
	assert(GETV(s->vals->list.array[1], ExtL__vals__Member) == *kind);
	return s->id;
}
static void *
grpl_mk(int id, int kind) {
	GrpL_t *s = (GrpL_t *)calloc(1, sizeof(*s));
	int i;
	s->id = id;
	s->ext1 = (struct GrpL__ext1 *)calloc(1, sizeof(*s->ext1));
	for(i = 0; i < 2; i++) {
		struct GrpL__ext1__vals__Member *m =
		    (struct GrpL__ext1__vals__Member *)calloc(1, sizeof(*m));
		SETV(m, GrpL__ext1__vals__Member, kind);
		assert(ASN_SEQUENCE_ADD(&s->ext1->vals.list, m) == 0);
	}
	return s;
}
static int
grpl_get(const void *st, int *kind) {
	const GrpL_t *s = (const GrpL_t *)st;
	assert(s->ext1 && s->ext1->vals.list.count == 2);
	*kind = GETV(s->ext1->vals.list.array[0], GrpL__ext1__vals__Member);
	assert(GETV(s->ext1->vals.list.array[1], GrpL__ext1__vals__Member)
	       == *kind);
	return s->id;
}

/* ErrMsg: two parameters; kind is the kind of every value of the first, the
 * second has id 2 and an INTEGER (kind 2) value */
static void *
errmsg_mk(int id, int kind) {
	ErrMsg_t *s = (ErrMsg_t *)calloc(1, sizeof(*s));
	int p, d;
	for(p = 0; p < 2; p++) {
		struct ErrMsg__parameters__Member *pm =
		    (struct ErrMsg__parameters__Member *)calloc(1, sizeof(*pm));
		pm->errorId = p == 0 ? id : 2;
		for(d = 0; d < 2; d++) {
			struct ErrMsg__parameters__Member__data__Member *dm =
			    (struct ErrMsg__parameters__Member__data__Member *)calloc(
			        1, sizeof(*dm));
			SETV(&dm->value, ErrMsg__parameters__Member__data__Member__value,
			     p == 0 ? kind : 2);
			assert(OCTET_STRING_fromString(&dm->text, d ? "b" : "a") == 0);
			assert(ASN_SEQUENCE_ADD(&pm->data.list, dm) == 0);
		}
		assert(ASN_SEQUENCE_ADD(&s->parameters.list, pm) == 0);
	}
	return s;
}
static int
errmsg_get(const void *st, int *kind) {
	const ErrMsg_t *s = (const ErrMsg_t *)st;
	int p, d, k0 = 0;
	assert(s->parameters.list.count == 2);
	for(p = 0; p < 2; p++) {
		const struct ErrMsg__parameters__Member *pm =
		    s->parameters.list.array[p];
		assert(pm->data.list.count == 2);
		for(d = 0; d < 2; d++) {
			const struct ErrMsg__parameters__Member__data__Member *dm =
			    pm->data.list.array[d];
			int k = GETV(&dm->value,
			             ErrMsg__parameters__Member__data__Member__value);
			if(p == 0) k0 = k;
			else assert(k == 2 && pm->errorId == 2);
			assert(dm->text.size == 1 && dm->text.buf[0] == (d ? 'b' : 'a'));
		}
	}
	*kind = k0;
	return (int)((const struct ErrMsg__parameters__Member *)
	                 s->parameters.list.array[0])->errorId;
}

struct ops {
	const char *name;
	asn_TYPE_descriptor_t *td;
	mk_f *mk;
	get_f *get;
};

static const struct ops all_ops[] = {
	{"ErrMsg", &asn_DEF_ErrMsg, errmsg_mk, errmsg_get},
	{"Out", &asn_DEF_Out, out_mk, out_get},
	{"Up", &asn_DEF_Up, up_mk, up_get},
	{"ChL", &asn_DEF_ChL, chl_mk, chl_get},
	{"Opt", &asn_DEF_Opt, opt_mk, opt_get},
	{"Lst", &asn_DEF_Lst, lst_mk, lst_get},
	{"Ext", &asn_DEF_Ext, ext_mk, ext_get},
	{"Grp", &asn_DEF_Grp, grp_mk, grp_get},
	{"SetL", &asn_DEF_SetL, setl_mk, setl_get},
	{"ExtL", &asn_DEF_ExtL, extl_mk, extl_get},
	{"GrpL", &asn_DEF_GrpL, grpl_mk, grpl_get},
};
#define NOPS (sizeof(all_ops) / sizeof(all_ops[0]))

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BER, ATS_BASIC_XER, ATS_JER, ATS_JER_MINIFIED
};
#define NALL (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

static int
check_ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen) == 0;
}

/* Encode st; returns 0 when the encoder refuses it. *buf is malloc'd. */
static int
encode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *st, uint8_t **buf, size_t *len) {
	asn_encode_to_new_buffer_result_t er =
	    asn_encode_to_new_buffer(0, syntax, td, st);
	if(!er.buffer || er.result.encoded <= 0) {
		free(er.buffer);
		return 0;
	}
	*buf = (uint8_t *)er.buffer;
	*len = (size_t)er.result.encoded;
	return 1;
}

static void *
decode(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *buf, size_t len, int *ok) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, buf, len);
	*ok = rv.code == RC_OK;
	if(!*ok) {
		ASN_STRUCT_FREE(*td, st);
		return 0;
	}
	return st;
}

/* A value of the type the identifier selects: every codec round trips */
static void
check_valid(const struct ops *o, int id, int kind) {
	size_t s;
	void *st = o->mk(id, kind);
	assert(check_ok(o->td, st));
	for(s = 0; s < NALL; s++) {
		uint8_t *buf, *buf2;
		size_t len, len2;
		int ok, k, gid;
		void *back;
		if(!encode(o->td, all_syntaxes[s], st, &buf, &len)) {
			fprintf(stderr, "%s id %d kind %d: encoder failed (syntax %d)\n",
			        o->name, id, kind, (int)all_syntaxes[s]);
			assert(0);
		}
		back = decode(o->td, all_syntaxes[s], buf, len, &ok);
		if(!ok) {
			fprintf(stderr, "%s id %d kind %d: decoder failed (syntax %d)\n",
			        o->name, id, kind, (int)all_syntaxes[s]);
			assert(0);
		}
		gid = o->get(back, &k);
		assert(gid == id && k == kind);
		assert(check_ok(o->td, back));
		/* the decoder leaves no pointer to the structure that held it
		 * where the encoders look: encode again, the same bytes */
		assert(encode(o->td, all_syntaxes[s], back, &buf2, &len2));
		assert(len == len2 && memcmp(buf, buf2, len) == 0);
		free(buf);
		free(buf2);
		ASN_STRUCT_FREE(*o->td, back);
	}
	ASN_STRUCT_FREE(*o->td, st);
}

/* A value of another type than the identifier selects, or an absent
 * identifier: the check, the JER encoder and every decoder refuse it */
static int
tagged_syntax(enum asn_transfer_syntax s) {
	/* the open type of PER and OER has no tag: a value read as another
	 * type of the same length may decode */
	return s == ATS_DER || s == ATS_BER || s == ATS_BASIC_XER
	       || s == ATS_JER || s == ATS_JER_MINIFIED;
}

/* all: every codec refuses it (no type is selected); else the codecs whose
 * values carry a tag or a name */
static void
check_invalid(const struct ops *o, int id, int kind, int all) {
	size_t s;
	void *st = o->mk(id, kind);
	uint8_t *buf;
	size_t len;
	assert(!check_ok(o->td, st));
	assert(!encode(o->td, ATS_JER_MINIFIED, st, &buf, &len));
	for(s = 0; s < NALL; s++) {
		int ok;
		void *back;
		if(!encode(o->td, all_syntaxes[s], st, &buf, &len)) continue;
		if(!all && !tagged_syntax(all_syntaxes[s])) {
			free(buf);
			continue;
		}
		back = decode(o->td, all_syntaxes[s], buf, len, &ok);
		if(ok) {
			fprintf(stderr, "%s id %d kind %d: decoded (syntax %d)\n",
			        o->name, id, kind, (int)all_syntaxes[s]);
			ASN_STRUCT_FREE(*o->td, back);
			assert(0);
		}
		free(buf);
	}
	ASN_STRUCT_FREE(*o->td, st);
}

static void
check_json(asn_TYPE_descriptor_t *td, const char *json, int id, int kind,
           const struct ops *o) {
	int ok, k;
	void *st = decode(td, ATS_JER, json, strlen(json), &ok);
	if(!ok) {
		fprintf(stderr, "%s: JSON decoder failed: %s\n", td->name, json);
		assert(0);
	}
	assert(o->get(st, &k) == id && k == kind);
	assert(check_ok(td, st));
	ASN_STRUCT_FREE(*td, st);
}

static void
check_json_bad(asn_TYPE_descriptor_t *td, const char *json) {
	int ok;
	void *st = decode(td, ATS_JER, json, strlen(json), &ok);
	assert(!ok);
	(void)st;
}

int
main(void) {
	size_t i;

	/* _asn_outer is the member right before _asn_ctx (the skeletons find
	 * it there) */
	assert(offsetof(struct ChL__c, _asn_ctx)
	       - offsetof(struct ChL__c, _asn_outer) == sizeof(void *));
	assert(offsetof(struct ChL__c__x, _asn_ctx)
	       - offsetof(struct ChL__c__x, _asn_outer) == sizeof(void *));
	assert(offsetof(struct SetL__s, _asn_ctx)
	       - offsetof(struct SetL__s, _asn_outer) == sizeof(void *));
	assert(offsetof(struct Grp__ext1, _asn_ctx)
	       - offsetof(struct Grp__ext1, _asn_outer) == sizeof(void *));
	assert(offsetof(struct Lst__inner, _asn_ctx)
	       - offsetof(struct Lst__inner, _asn_outer) == sizeof(void *));
	assert(offsetof(struct ErrMsg__parameters__Member__data,  _asn_ctx)
	       - offsetof(struct ErrMsg__parameters__Member__data, _asn_outer)
	       == sizeof(void *));

	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		check_valid(o, 1, 1);
		check_valid(o, 2, 2);
		check_invalid(o, 1, 2, 0);
		check_invalid(o, 2, 1, 0);
		check_invalid(o, 3, 1, 1);	/* an id of no object */
	}

	/* An OPTIONAL identifier: absent with no link is a value, absent with a
	 * link is refused (X.682 10.18) */
	{
		const struct ops *o = &all_ops[4];
		void *st = o->mk(-1, 0);
		int s;
		assert(check_ok(o->td, st));
		for(s = 0; s < (int)NALL; s++) {
			uint8_t *buf;
			size_t len;
			int ok, k;
			void *back;
			assert(encode(o->td, all_syntaxes[s], st, &buf, &len));
			back = decode(o->td, all_syntaxes[s], buf, len, &ok);
			assert(ok && o->get(back, &k) == -1 && k == 0);
			free(buf);
			ASN_STRUCT_FREE(*o->td, back);
		}
		ASN_STRUCT_FREE(*o->td, st);
		check_invalid(o, -1, 1, 1);
	}

	/* The identifier is an alternative of the CHOICE: the alternative with
	 * the value never has it (X.682 10.9, 10.18) */
	{
		struct ops ct = {"Ct", &asn_DEF_Ct, ct_mk, ct_get};
		size_t s;
		void *st = ct_mk(2, 3);
		assert(check_ok(ct.td, st));
		for(s = 0; s < NALL; s++) {
			uint8_t *buf;
			size_t len;
			int ok, k;
			void *back;
			assert(encode(ct.td, all_syntaxes[s], st, &buf, &len));
			back = decode(ct.td, all_syntaxes[s], buf, len, &ok);
			assert(ok && ct_get(back, &k) == 2 && k == 3);
			free(buf);
			ASN_STRUCT_FREE(*ct.td, back);
		}
		ASN_STRUCT_FREE(*ct.td, st);
		check_invalid(&ct, 0, 1, 1);
		check_invalid(&ct, 0, 2, 1);
	}

	/* JSON members in any order: the identifier may follow the value */
	check_json(&asn_DEF_Out, "{\"id\":1,\"inner\":{\"v\":true}}", 1, 1,
	           &all_ops[1]);
	check_json(&asn_DEF_Out, "{\"inner\":{\"v\":true},\"id\":1}", 1, 1,
	           &all_ops[1]);
	check_json(&asn_DEF_Out, "{\"inner\":{\"v\":77},\"id\":2}", 2, 2,
	           &all_ops[1]);
	check_json_bad(&asn_DEF_Out, "{\"inner\":{\"v\":77},\"id\":1}");
	check_json(&asn_DEF_Up, "{\"a\":{\"b\":{\"v\":true},\"id\":1}}", 1, 1,
	           &all_ops[2]);
	check_json(&asn_DEF_Lst,
	           "{\"inner\":{\"vals\":[true,true]},\"id\":1}", 1, 1,
	           &all_ops[5]);
	check_json_bad(&asn_DEF_Lst, "{\"inner\":{\"vals\":[true,5]},\"id\":1}");
	check_json_bad(&asn_DEF_Out, "{\"inner\":{\"v\":true}}");

	printf("Ok\n");
	return 0;
}
