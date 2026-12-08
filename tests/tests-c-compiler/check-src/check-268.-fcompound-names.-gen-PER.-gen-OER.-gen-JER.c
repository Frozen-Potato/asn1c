/*
 * A component relation constraint whose identifier is a component of a SET
 * and whose open type is inside another component of that SET, or a SET
 * that leads to the open type of an identifier declared after it (see
 * 268-at-outer-set-OK.asn1; X.682 10.10; the members of a SET come in any
 * order, X.690 8.11.2, X.691 clause 21). The decoders skip the open types
 * while they decode that member the first time and decode it again when
 * every member is in (ATF_OUTER_LATE). Round trips in every codec, a value
 * of another type than the identifier selects, an absent identifier
 * (X.682 10.18), and input fed in short pieces.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SetA.h>
#include <SetB.h>
#include <SetL.h>
#include <SetE.h>
#include <SetO.h>
#include <SeqS.h>
#include <SeqL.h>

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

SIMPLE(seta, SetA_t, s->id = id, s->id, &s->inner.v, SetA__inner__v)
SIMPLE(setb, SetB_t, s->id = id, s->id, &s->inner.v, SetB__inner__v)
SIMPLE(sete, SetE_t,
       (s->id = (asn_int_t *)calloc(1, sizeof(*s->id)), *s->id = id),
       (int)*s->id, &s->inner.v, SetE__inner__v)
SIMPLE(seqs, SeqS_t, s->s.id = id, s->s.id, &s->s.inner.v,
       SeqS__s__inner__v)
SIMPLE(seql, SeqL_t, (s->id = id, s->s.a = 1), s->id, &s->s.inner.v,
       SeqL__s__inner__v)

/* OPTIONAL identifier and OPTIONAL link: id -1 is absent, kind 0 no link */
static void *
seto_mk(int id, int kind) {
	SetO_t *s = (SetO_t *)calloc(1, sizeof(*s));
	if(id >= 0) {
		s->id = (asn_int_t *)calloc(1, sizeof(*s->id));
		*s->id = id;
	}
	if(kind) {
		s->inner = (struct SetO__inner *)calloc(1, sizeof(*s->inner));
		SETV(&s->inner->v, SetO__inner__v, kind);
	}
	return s;
}
static int
seto_get(const void *st, int *kind) {
	const SetO_t *s = (const SetO_t *)st;
	*kind = s->inner ? GETV(&s->inner->v, SetO__inner__v) : 0;
	return s->id ? (int)*s->id : -1;
}

/* SetL: two open types in the list */
static void *
setl_mk(int id, int kind) {
	SetL_t *s = (SetL_t *)calloc(1, sizeof(*s));
	int i;
	s->id = id;
	for(i = 0; i < 2; i++) {
		SetL__vals__Member *m = (SetL__vals__Member *)calloc(1, sizeof(*m));
		SETV(m, SetL__vals__Member, kind);
		assert(ASN_SEQUENCE_ADD(&s->vals.list, m) == 0);
	}
	return s;
}
static int
setl_get(const void *st, int *kind) {
	const SetL_t *s = (const SetL_t *)st;
	int i;
	assert(s->vals.list.count == 2);
	*kind = GETV(s->vals.list.array[0], SetL__vals__Member);
	for(i = 1; i < 2; i++)
		assert(GETV(s->vals.list.array[i], SetL__vals__Member) == *kind);
	return s->id;
}

struct ops {
	const char *name;
	asn_TYPE_descriptor_t *td;
	mk_f *mk;
	get_f *get;
};

static const struct ops all_ops[] = {
	{"SetA", &asn_DEF_SetA, seta_mk, seta_get},
	{"SetB", &asn_DEF_SetB, setb_mk, setb_get},
	{"SetL", &asn_DEF_SetL, setl_mk, setl_get},
	{"SetE", &asn_DEF_SetE, sete_mk, sete_get},
	{"SetO", &asn_DEF_SetO, seto_mk, seto_get},
	{"SeqS", &asn_DEF_SeqS, seqs_mk, seqs_get},
	{"SeqL", &asn_DEF_SeqL, seql_mk, seql_get},
};
#define NOPS (sizeof(all_ops) / sizeof(all_ops[0]))
#define IDX_OPTA 4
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

	assert(offsetof(struct SetA__inner, _asn_ctx)
	       - offsetof(struct SetA__inner, _asn_outer) == sizeof(void *));
	assert(offsetof(struct SeqL__s, _asn_ctx)
	       - offsetof(struct SeqL__s, _asn_outer) == sizeof(void *));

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

	printf("Ok\n");
	return 0;
}
