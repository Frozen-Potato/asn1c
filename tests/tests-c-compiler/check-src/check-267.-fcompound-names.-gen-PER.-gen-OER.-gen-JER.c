/*
 * A component relation constraint whose identifier is declared AFTER the
 * component that leads to the open type, or is an extension addition (see
 * 267-at-outer-late-OK.asn1; X.682 10.10: "though possibly at a different
 * level of nesting"; the components of a SEQUENCE are in the order of the
 * definition, X.690 8.9.2, X.691 19, X.696 16). The decoders skip the open
 * types while they decode that component the first time and decode the
 * component again when the identifier is in (ATF_OUTER_LATE). Round trips
 * in every codec, a value of another type than the identifier selects, an
 * absent identifier (X.682 10.18), JSON members in any order, and input fed
 * in short pieces.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <ErrMsg.h>
#include <OutA.h>
#include <UpA.h>
#include <Up2A.h>
#include <ChA.h>
#include <OptA.h>
#include <LstA.h>
#include <LstB.h>
#include <ExtA.h>
#include <GrpA.h>
#include <TailA.h>
#include <TwoA.h>
#include <NestA.h>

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

SIMPLE(outa, OutA_t, s->id = id, s->id, &s->inner.v, OutA__inner__v)
SIMPLE(upa, UpA_t, s->a.id = id, s->a.id, &s->a.b.v, UpA__a__b__v)
SIMPLE(up2a, Up2A_t, s->id = id, s->id, &s->a.b.v, Up2A__a__b__v)
SIMPLE(exta, ExtA_t,
       (s->id = (asn_int_t *)calloc(1, sizeof(*s->id)), *s->id = id),
       (int)*s->id, &s->s.v, ExtA__s__v)
SIMPLE(grpa, GrpA_t,
       (s->ext1 = (struct GrpA__ext1 *)calloc(1, sizeof(*s->ext1)),
        s->ext1->id = id),
       (int)s->ext1->id, &s->s.v, GrpA__s__v)
SIMPLE(taila, TailA_t,
       (s->a = 1, s->id = (asn_int_t *)calloc(1, sizeof(*s->id)), *s->id = id),
       (int)*s->id, &s->s.v, TailA__s__v)

/* a CHOICE between: the alternative x */
SIMPLE(cha, ChA_t, (s->id = id, s->c.present = ChA__c_PR_x), s->id,
       &s->c.choice.x.v, ChA__c__x__v)

/* OPTIONAL identifier and OPTIONAL link: id -1 is absent, kind 0 no link */
static void *
opta_mk(int id, int kind) {
	OptA_t *s = (OptA_t *)calloc(1, sizeof(*s));
	if(id >= 0) {
		s->id = (asn_int_t *)calloc(1, sizeof(*s->id));
		*s->id = id;
	}
	if(kind) {
		s->o = (struct OptA__o *)calloc(1, sizeof(*s->o));
		SETV(&s->o->w, OptA__o__w, kind);
	}
	return s;
}
static int
opta_get(const void *st, int *kind) {
	const OptA_t *s = (const OptA_t *)st;
	*kind = s->o ? GETV(&s->o->w, OptA__o__w) : 0;
	return s->id ? (int)*s->id : -1;
}

/* LstA, LstB: the elements are open types, two of them (kind, then kind) */
static void *
lsta_mk(int id, int kind) {
	LstA_t *s = (LstA_t *)calloc(1, sizeof(*s));
	int i;
	s->id = id;
	for(i = 0; i < 2; i++) {
		LstA__vals__Member *m =
		    (LstA__vals__Member *)calloc(1, sizeof(*m));
		SETV(m, LstA__vals__Member, kind);
		assert(ASN_SEQUENCE_ADD(&s->vals.list, m) == 0);
	}
	return s;
}
static int
lsta_get(const void *st, int *kind) {
	const LstA_t *s = (const LstA_t *)st;
	int i;
	assert(s->vals.list.count == 2);
	*kind = GETV(s->vals.list.array[0], LstA__vals__Member);
	for(i = 1; i < 2; i++)
		assert(GETV(s->vals.list.array[i], LstA__vals__Member) == *kind);
	return s->id;
}
static void *
lstb_mk(int id, int kind) {
	LstB_t *s = (LstB_t *)calloc(1, sizeof(*s));
	int i;
	s->id = id;
	for(i = 0; i < 2; i++) {
		LstB__inner__vals__Member *m =
		    (LstB__inner__vals__Member *)calloc(1, sizeof(*m));
		SETV(m, LstB__inner__vals__Member, kind);
		assert(ASN_SEQUENCE_ADD(&s->inner.vals.list, m) == 0);
	}
	return s;
}
static int
lstb_get(const void *st, int *kind) {
	const LstB_t *s = (const LstB_t *)st;
	int i;
	assert(s->inner.vals.list.count == 2);
	*kind = GETV(s->inner.vals.list.array[0], LstB__inner__vals__Member);
	for(i = 1; i < 2; i++)
		assert(GETV(s->inner.vals.list.array[i], LstB__inner__vals__Member)
		       == *kind);
	return s->id;
}

/* TwoA: the first open type is selected by id1 (the id before it comes
 * first), the second by id2, which is the other id */
static void *
twoa_mk(int id, int kind) {
	TwoA_t *s = (TwoA_t *)calloc(1, sizeof(*s));
	int other = id == 1 ? 2 : 1;
	s->id1 = id;
	s->id2 = other;
	SETV(&s->first.v1, TwoA__first__v1, kind);
	SETV(&s->second.v2, TwoA__second__v2, other);
	return s;
}
static int
twoa_get(const void *st, int *kind) {
	const TwoA_t *s = (const TwoA_t *)st;
	*kind = GETV(&s->first.v1, TwoA__first__v1);
	assert(s->id2 == (s->id1 == 1 ? 2 : 1));
	assert(GETV(&s->second.v2, TwoA__second__v2) == (int)s->id2);
	return (int)s->id1;
}

/* NestA: v is selected by x.id, w by id2 (the other id) */
static void *
nesta_mk(int id, int kind) {
	NestA_t *s = (NestA_t *)calloc(1, sizeof(*s));
	int other = id == 1 ? 2 : 1;
	s->x.id = id;
	s->id2 = other;
	SETV(&s->x.y.v, NestA__x__y__v, kind);
	SETV(&s->x.y.w, NestA__x__y__w, other);
	return s;
}
static int
nesta_get(const void *st, int *kind) {
	const NestA_t *s = (const NestA_t *)st;
	*kind = GETV(&s->x.y.v, NestA__x__y__v);
	assert(s->id2 == (s->x.id == 1 ? 2 : 1));
	assert(GETV(&s->x.y.w, NestA__x__y__w) == (int)s->id2);
	return (int)s->x.id;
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
	{"OutA", &asn_DEF_OutA, outa_mk, outa_get},
	{"UpA", &asn_DEF_UpA, upa_mk, upa_get},
	{"Up2A", &asn_DEF_Up2A, up2a_mk, up2a_get},
	{"ChA", &asn_DEF_ChA, cha_mk, cha_get},
	{"OptA", &asn_DEF_OptA, opta_mk, opta_get},
	{"LstA", &asn_DEF_LstA, lsta_mk, lsta_get},
	{"LstB", &asn_DEF_LstB, lstb_mk, lstb_get},
	{"ExtA", &asn_DEF_ExtA, exta_mk, exta_get},
	{"GrpA", &asn_DEF_GrpA, grpa_mk, grpa_get},
	{"TailA", &asn_DEF_TailA, taila_mk, taila_get},
	{"TwoA", &asn_DEF_TwoA, twoa_mk, twoa_get},
	{"NestA", &asn_DEF_NestA, nesta_mk, nesta_get},
};
#define NOPS (sizeof(all_ops) / sizeof(all_ops[0]))
#define IDX_OUTA 1
#define IDX_UPA 2
#define IDX_LSTB 7
#define IDX_OPTA 5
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


/* Feed the input in pieces of step octets, as a caller with a short buffer
 * does: the octets reported consumed are dropped, the rest is presented again
 * with more behind it. RC_WMORE until the last piece, then the value. */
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

int
main(void) {
	size_t i;

	/* _asn_outer is the member right before _asn_ctx (the skeletons find
	 * it there) */
	assert(offsetof(struct OutA__inner, _asn_ctx)
	       - offsetof(struct OutA__inner, _asn_outer) == sizeof(void *));
	assert(offsetof(struct NestA__x__y, _asn_ctx)
	       - offsetof(struct NestA__x__y, _asn_outer) == sizeof(void *));
	assert(offsetof(struct LstA__vals, _asn_ctx)
	       - offsetof(struct LstA__vals, _asn_outer) == sizeof(void *));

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
		const struct ops *o = &all_ops[IDX_OPTA];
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

	/* Input in short pieces: the member is decoded twice from the start of
	 * the call each time more input is needed */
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
	check_json(&asn_DEF_OutA, "{\"id\":1,\"inner\":{\"v\":true}}", 1, 1,
	           &all_ops[IDX_OUTA]);
	check_json(&asn_DEF_OutA, "{\"inner\":{\"v\":true},\"id\":1}", 1, 1,
	           &all_ops[IDX_OUTA]);
	check_json(&asn_DEF_OutA, "{\"inner\":{\"v\":77},\"id\":2}", 2, 2,
	           &all_ops[IDX_OUTA]);
	check_json_bad(&asn_DEF_OutA, "{\"inner\":{\"v\":77},\"id\":1}");
	check_json(&asn_DEF_UpA, "{\"a\":{\"id\":1,\"b\":{\"v\":true}}}", 1, 1,
	           &all_ops[IDX_UPA]);
	check_json(&asn_DEF_LstB,
	           "{\"id\":1,\"inner\":{\"vals\":[true,true]}}", 1, 1,
	           &all_ops[IDX_LSTB]);
	check_json_bad(&asn_DEF_LstB, "{\"inner\":{\"vals\":[true,5]},\"id\":1}");
	check_json_bad(&asn_DEF_OutA, "{\"inner\":{\"v\":true}}");

	printf("Ok\n");
	return 0;
}
