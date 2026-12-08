/*
 * A component relation constraint whose identifier is named by a path of two
 * or more components ("@n.x.id", X.682 10.8, 10.9) and is declared AFTER the
 * component that holds the open type (see 269-at-late-path-OK.asn1; X.682
 * 10.10: the referenced component may be anywhere in the same set or
 * sequence "though possibly at a different level of nesting"). The selector
 * of the open type is generated before the types of the components on the
 * path: with -findirect-choice (and for a recursive type) a component is a
 * pointer there, and the selector has to read it as one. Round trips in every
 * codec, a value of another type than the identifier selects, an absent
 * identifier (X.682 10.18: the constraint is not satisfied unless the
 * referencing component is absent too), JSON members in any order.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <LateCh.h>
#include <LateSq.h>
#include <Late3.h>
#include <LateRf.h>
#include <LateOp.h>
#include <LateOc.h>
#include <LateSt.h>
#include <LateSs.h>
#include <LateUp.h>
#include <SameCh.h>
#include <SameSt.h>
#include <Same3.h>
#include <EarlySt.h>
#include <Early.h>
#include <Xs.h>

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

/* mk(id, kind): a value, id -1 leaves the identifier (or what holds it)
 * absent, kind 0 the open type absent or empty; get(st, &kind): the
 * identifier (-1: absent), kind 0 when there is no value of the type */
typedef void *(mk_f)(int id, int kind);
typedef int(get_f)(const void *st, int *kind);

/* Types with the open type VP (a member, not a pointer); SETUP builds the
 * component with the identifier */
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

SIMPLE(latech, LateCh_t,
       (s->n.present = LateCh__n_PR_x, s->n.choice.x = calloc(1, sizeof(*s->n.choice.x)), s->n.choice.x->id = id),
       (int)s->n.choice.x->id, &s->inner.v, LateCh__inner__v)
SIMPLE(latesq, LateSq_t, (s->n.x.id = id, s->n.o = 1), (int)s->n.x.id,
       &s->inner.v, LateSq__inner__v)
SIMPLE(late3, Late3_t,
       (s->n.m.present = Late3__n__m_PR_x, s->n.m.choice.x = calloc(1, sizeof(*s->n.m.choice.x)), s->n.m.choice.x->id = id),
       (int)s->n.m.choice.x->id, &s->inner.v, Late3__inner__v)
SIMPLE(latest, LateSt_t,
       (s->n.present = LateSt__n_PR_x, s->n.choice.x = calloc(1, sizeof(*s->n.choice.x)), s->n.choice.x->id = id),
       (int)s->n.choice.x->id, &s->inner.v, LateSt__inner__v)
SIMPLE(latess, LateSs_t, (s->n.x.id = id, s->n.o = 1), (int)s->n.x.id,
       &s->inner.v, LateSs__inner__v)
SIMPLE(lateup, LateUp_t,
       (s->a.n.present = LateUp__a__n_PR_x, s->a.n.choice.x = calloc(1, sizeof(*s->a.n.choice.x)), s->a.n.choice.x->id = id),
       (int)s->a.n.choice.x->id, &s->a.b.v, LateUp__a__b__v)
SIMPLE(samech, SameCh_t,
       (s->n.present = SameCh__n_PR_x, s->n.choice.x = calloc(1, sizeof(*s->n.choice.x)), s->n.choice.x->id = id),
       (int)s->n.choice.x->id, &s->v, SameCh__v)
SIMPLE(samest, SameSt_t,
       (s->n.present = SameSt__n_PR_x, s->n.choice.x = calloc(1, sizeof(*s->n.choice.x)), s->n.choice.x->id = id),
       (int)s->n.choice.x->id, &s->v, SameSt__v)
SIMPLE(same3, Same3_t,
       (s->n.m.present = Same3__n__m_PR_x, s->n.m.choice.x = calloc(1, sizeof(*s->n.m.choice.x)), s->n.m.choice.x->id = id),
       (int)s->n.m.choice.x->id, &s->v, Same3__v)
SIMPLE(earlyst, EarlySt_t,
       (s->n.present = EarlySt__n_PR_x, s->n.choice.x = calloc(1, sizeof(*s->n.choice.x)), s->n.choice.x->id = id),
       (int)s->n.choice.x->id, &s->inner.v, EarlySt__inner__v)
SIMPLE(early, Early_t,
       (s->n.present = Early__n_PR_x, s->n.choice.x = calloc(1, sizeof(*s->n.choice.x)), s->n.choice.x->id = id),
       (int)s->n.choice.x->id, &s->inner.v, Early__inner__v)

/* the alternative x is a reference to another type (a pointer) */
static void *
laterf_mk(int id, int kind) {
	LateRf_t *s = (LateRf_t *)calloc(1, sizeof(*s));
	s->n.present = LateRf__n_PR_x;
	s->n.choice.x = (Xs_t *)calloc(1, sizeof(Xs_t));
	s->n.choice.x->id = id;
	SETV(&s->inner.v, LateRf__inner__v, kind);
	return s;
}
static int
laterf_get(const void *st, int *kind) {
	const LateRf_t *s = (const LateRf_t *)st;
	*kind = GETV(&s->inner.v, LateRf__inner__v);
	return (int)s->n.choice.x->id;
}

/* OPTIONAL identifier holder: id -1 leaves x absent, kind 0 no value */
static void *
lateop_mk(int id, int kind) {
	LateOp_t *s = (LateOp_t *)calloc(1, sizeof(*s));
	s->n.o = 1;
	if(id >= 0) {
		s->n.x = (struct LateOp__n__x *)calloc(1, sizeof(*s->n.x));
		s->n.x->id = id;
	}
	if(kind) {
		s->inner.v = (struct LateOp__inner__v *)calloc(1, sizeof(*s->inner.v));
		SETV(s->inner.v, LateOp__inner__v, kind);
	}
	return s;
}
static int
lateop_get(const void *st, int *kind) {
	const LateOp_t *s = (const LateOp_t *)st;
	*kind = s->inner.v ? GETV(s->inner.v, LateOp__inner__v) : 0;
	return s->n.x ? (int)s->n.x->id : -1;
}

/* OPTIONAL CHOICE: id -1 leaves n absent, -2 selects the other alternative */
static void *
lateoc_mk(int id, int kind) {
	LateOc_t *s = (LateOc_t *)calloc(1, sizeof(*s));
	if(id != -1) {
		s->n = (struct LateOc__n *)calloc(1, sizeof(*s->n));
		if(id == -2) {
			s->n->present = LateOc__n_PR_o;
			s->n->choice.o = 1;
		} else {
			s->n->present = LateOc__n_PR_x;
			s->n->choice.x = (struct LateOc__n__x *)calloc(
			    1, sizeof(*s->n->choice.x));
			s->n->choice.x->id = id;
		}
	}
	if(kind) {
		s->inner.v = (struct LateOc__inner__v *)calloc(1, sizeof(*s->inner.v));
		SETV(s->inner.v, LateOc__inner__v, kind);
	}
	return s;
}
static int
lateoc_get(const void *st, int *kind) {
	const LateOc_t *s = (const LateOc_t *)st;
	*kind = s->inner.v ? GETV(s->inner.v, LateOc__inner__v) : 0;
	if(!s->n || s->n->present != LateOc__n_PR_x) return -1;
	return (int)s->n->choice.x->id;
}

struct ops {
	const char *name;
	asn_TYPE_descriptor_t *td;
	mk_f *mk;
	get_f *get;
};

static const struct ops all_ops[] = {
	{"LateCh", &asn_DEF_LateCh, latech_mk, latech_get},
	{"LateSq", &asn_DEF_LateSq, latesq_mk, latesq_get},
	{"Late3", &asn_DEF_Late3, late3_mk, late3_get},
	{"LateRf", &asn_DEF_LateRf, laterf_mk, laterf_get},
	{"LateSt", &asn_DEF_LateSt, latest_mk, latest_get},
	{"LateSs", &asn_DEF_LateSs, latess_mk, latess_get},
	{"LateUp", &asn_DEF_LateUp, lateup_mk, lateup_get},
	{"SameCh", &asn_DEF_SameCh, samech_mk, samech_get},
	{"SameSt", &asn_DEF_SameSt, samest_mk, samest_get},
	{"Same3", &asn_DEF_Same3, same3_mk, same3_get},
	{"EarlySt", &asn_DEF_EarlySt, earlyst_mk, earlyst_get},
	{"Early", &asn_DEF_Early, early_mk, early_get},
	{"LateOp", &asn_DEF_LateOp, lateop_mk, lateop_get},
	{"LateOc", &asn_DEF_LateOc, lateoc_mk, lateoc_get},
};
#define NOPS (sizeof(all_ops) / sizeof(all_ops[0]))
#define IDX_LATECH 0
#define IDX_SAMECH 7
#define IDX_LATEOP 12
#define IDX_LATEOC 13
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
		assert(encode(o->td, all_syntaxes[s], back, &buf2, &len2));
		assert(len == len2 && memcmp(buf, buf2, len) == 0);
		free(buf);
		free(buf2);
		ASN_STRUCT_FREE(*o->td, back);
	}
	ASN_STRUCT_FREE(*o->td, st);
}

/* A value of another type than the identifier selects, or an absent
 * identifier: the check, the JER encoder and the decoders refuse it */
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

/* Feed the input in pieces of step octets, as a caller with a short buffer
 * does: RC_WMORE until the last piece, then the value. */
static void
feed(const struct ops *o, enum asn_transfer_syntax syn, int id, int kind,
     size_t step) {
	void *st = o->mk(id, kind);
	uint8_t *buf, *buf2;
	size_t len, len2, off = 0, n = 0;
	void *back = 0;
	assert(encode(o->td, syn, st, &buf, &len));
	for(;;) {
		asn_dec_rval_t rv;
		n += step;
		if(n > len) n = len;
		rv = asn_decode(0, syn, o->td, &back, buf + off, n - off);
		assert(rv.consumed <= n - off);
		if(rv.code == RC_WMORE) {
			assert(n < len);
			off += rv.consumed;
			continue;
		}
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s fed %d (syntax %d): code %d at %d of %d\n",
			        o->name, (int)step, (int)syn, (int)rv.code, (int)n,
			        (int)len);
			assert(0);
		}
		break;
	}
	assert(encode(o->td, syn, back, &buf2, &len2));
	assert(len == len2 && memcmp(buf, buf2, len) == 0);
	free(buf);
	free(buf2);
	ASN_STRUCT_FREE(*o->td, back);
	ASN_STRUCT_FREE(*o->td, st);
}

/* Absent identifier holder (X.682 10.18): a value with no open type is
 * fine, one with an open type is refused */
static void
check_absent(const struct ops *o, int id_absent) {
	void *st = o->mk(id_absent, 0);
	size_t s;
	assert(check_ok(o->td, st));
	for(s = 0; s < NALL; s++) {
		uint8_t *buf;
		size_t len;
		int ok, k;
		void *back;
		assert(encode(o->td, all_syntaxes[s], st, &buf, &len));
		back = decode(o->td, all_syntaxes[s], buf, len, &ok);
		if(!ok) {
			fprintf(stderr, "%s absent: decoder failed (syntax %d)\n",
			        o->name, (int)all_syntaxes[s]);
			assert(0);
		}
		assert(o->get(back, &k) == -1 && k == 0);
		free(buf);
		ASN_STRUCT_FREE(*o->td, back);
	}
	ASN_STRUCT_FREE(*o->td, st);
	check_invalid(o, id_absent, 1, 1);
}

int
main(void) {
	size_t i;

	for(i = 0; i < NOPS - 2; i++) {
		const struct ops *o = &all_ops[i];
		check_valid(o, 1, 1);
		check_valid(o, 2, 2);
		check_invalid(o, 1, 2, 0);
		check_invalid(o, 2, 1, 0);
		check_invalid(o, 3, 1, 1);	/* an id of no object */
	}

	/* an OPTIONAL open type and an OPTIONAL intermediate or identifier */
	for(i = IDX_LATEOP; i <= IDX_LATEOC; i++) {
		const struct ops *o = &all_ops[i];
		check_valid(o, 1, 1);
		check_valid(o, 2, 2);
		check_valid(o, 1, 0);
		check_invalid(o, 1, 2, 0);
		check_invalid(o, 2, 1, 0);
		check_invalid(o, 3, 1, 1);
	}
	check_absent(&all_ops[IDX_LATEOP], -1);
	check_absent(&all_ops[IDX_LATEOC], -1);	/* n absent */
	check_absent(&all_ops[IDX_LATEOC], -2);	/* n is the other alternative */

	/* Input in short pieces */
	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		size_t step;
		for(step = 1; step <= 7; step += 3) {
			feed(o, ATS_DER, 2, 2, step);
			feed(o, ATS_BASIC_XER, 1, 1, step * 5);
			feed(o, ATS_BASIC_OER, 2, 2, step);
		}
	}

	/* JSON members in any order: the identifier may precede the value */
	check_json(&asn_DEF_LateCh,
	           "{\"inner\":{\"v\":true},\"n\":{\"x\":{\"id\":1}}}", 1, 1,
	           &all_ops[IDX_LATECH]);
	check_json(&asn_DEF_LateCh,
	           "{\"n\":{\"x\":{\"id\":2}},\"inner\":{\"v\":77}}", 2, 2,
	           &all_ops[IDX_LATECH]);
	check_json_bad(&asn_DEF_LateCh,
	               "{\"inner\":{\"v\":77},\"n\":{\"x\":{\"id\":1}}}");
	check_json_bad(&asn_DEF_LateCh,
	               "{\"inner\":{\"v\":true},\"n\":{\"o\":true}}");
	check_json(&asn_DEF_SameCh,
	           "{\"v\":true,\"n\":{\"x\":{\"id\":1}}}", 1, 1,
	           &all_ops[IDX_SAMECH]);
	check_json(&asn_DEF_SameCh,
	           "{\"n\":{\"x\":{\"id\":2}},\"v\":77}", 2, 2,
	           &all_ops[IDX_SAMECH]);

	printf("Ok\n");
	return 0;
}
