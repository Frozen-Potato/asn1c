/*
 * A component relation constraint whose identifier may be decoded AFTER the
 * component that leads to the open type, where that component is an extension
 * addition or in a [[ ]] group, in a SEQUENCE and in a SET (see
 * 271-at-late-ext-OK.asn1; X.682 10.10; the extension additions are decoded
 * after the roots by PER and OER, X.691 19.7-19.9, X.696 16; BER and XER keep
 * the order of the definition, a SET any order, X.690 8.9.2, 8.11.2). The
 * decoders skip the open types while they decode that component the first
 * time and decode it again when the identifier is in (ATF_OUTER_LATE). Round
 * trips in every codec, a value of another type than the identifier selects,
 * an absent identifier (X.682 10.18), an absent link, the members of a SET
 * in other orders in BER and XER, JSON members in any order, and input fed in
 * short pieces.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <AddRoot.h>
#include <AddAdd.h>
#include <GrpRoot.h>
#include <GrpAdd.h>
#include <GrpGrp.h>
#include <GrpSame.h>
#include <AddGrp.h>
#include <DeepAdd.h>
#include <ListAdd.h>
#include <SAddRoot.h>
#include <SAddAdd.h>
#include <SGrpRoot.h>
#include <SGrpAdd.h>
#include <SGrpGrp.h>
#include <SGrpSame.h>
#include <SAddGrp.h>
#include <SDeepAdd.h>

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

/* mk(id, kind): a value (id -1: no identifier, kind 0: no link); get(st,
 * &kind): the identifier (-1: absent), kind 0 when there is no value of the
 * type */
typedef void *(mk_f)(int id, int kind);
typedef int(get_f)(const void *st, int *kind);

/* An identifier that is a pointer (an extension addition) */
#define PID_SET(s, id)                                                     \
	do {                                                                   \
		if((id) >= 0) {                                                    \
			(s)->id = (asn_int_t *)calloc(1, sizeof(asn_int_t));           \
			*(s)->id = (id);                                               \
		}                                                                  \
	} while(0)
#define PID_GET(s) ((s)->id ? (int)*(s)->id : -1)

/*
 * NAME, T, the statements that set the identifier (id is the argument) and
 * (kind 0 excepted) make the link, the pointer to the link (NULL: absent),
 * the value of the open type, its prefix, the expression of the identifier.
 */
#define SIMPLE(NAME, T, SETID, MKLINK, LINKP, VP, PFX, GETID)              \
	static void *NAME##_mk(int idv, int kind) {                            \
		T *s = (T *)calloc(1, sizeof(*s));                                 \
		int id = idv;                                                      \
		s->a = 1;                                                          \
		SETID;                                                             \
		if(kind) {                                                         \
			MKLINK;                                                        \
			SETV(VP, PFX, kind);                                           \
		}                                                                  \
		return s;                                                          \
	}                                                                      \
	static int NAME##_get(const void *st, int *kind) {                     \
		const T *s = (const T *)st;                                        \
		*kind = (LINKP) ? GETV(VP, PFX) : 0;                               \
		return GETID;                                                      \
	}

#define ALLOC(p) ((p) = calloc(1, sizeof(*(p))))

#define PID(s, id) PID_SET(s, id)

#define DEFS(P)                                                       \
	SIMPLE(P##addroot, P##AddRoot_t, s->id = id, ALLOC(s->s), s->s,        \
	       &s->s->v, P##AddRoot__s__v, s->id)                              \
	SIMPLE(P##addadd, P##AddAdd_t, PID(s, id), ALLOC(s->s), s->s,          \
	       &s->s->v, P##AddAdd__s__v, PID_GET(s))                          \
	SIMPLE(P##grproot, P##GrpRoot_t, s->id = id, ALLOC(s->ext1), s->ext1,  \
	       &s->ext1->s.v, P##GrpRoot__ext1__s__v, s->id)                   \
	SIMPLE(P##grpadd, P##GrpAdd_t, PID(s, id), ALLOC(s->ext1), s->ext1,    \
	       &s->ext1->s.v, P##GrpAdd__ext1__s__v, PID_GET(s))               \
	SIMPLE(P##grpgrp, P##GrpGrp_t,                                         \
	       (id >= 0 ? (ALLOC(s->ext2), s->ext2->id = id) : 0),             \
	       ALLOC(s->ext1), s->ext1, &s->ext1->s.v,                         \
	       P##GrpGrp__ext1__s__v, s->ext2 ? (int)s->ext2->id : -1)         \
	SIMPLE(P##grpsame, P##GrpSame_t, (void)id,                             \
	       (ALLOC(s->ext1), s->ext1->id = id), s->ext1, &s->ext1->s.v,     \
	       P##GrpSame__ext1__s__v, s->ext1 ? (int)s->ext1->id : -1)        \
	SIMPLE(P##addgrp, P##AddGrp_t,                                         \
	       (id >= 0 ? (ALLOC(s->ext1), s->ext1->id = id) : 0),             \
	       ALLOC(s->s), s->s, &s->s->v, P##AddGrp__s__v,                   \
	       s->ext1 ? (int)s->ext1->id : -1)                                \
	SIMPLE(P##deepadd, P##DeepAdd_t, PID(s, id), ALLOC(s->t), s->t,        \
	       &s->t->u.v, P##DeepAdd__t__u__v, PID_GET(s))

DEFS()
DEFS(S)

/* ListAdd: the addition is a list of two open types */
static void *
listadd_mk(int idv, int kind) {
	ListAdd_t *s = (ListAdd_t *)calloc(1, sizeof(*s));
	int id = idv, i;
	s->a = 1;
	PID(s, id);
	if(kind) {
		ALLOC(s->vals);
		for(i = 0; i < 2; i++) {
			ListAdd__vals__Member *m =
			    (ListAdd__vals__Member *)calloc(1, sizeof(*m));
			SETV(m, ListAdd__vals__Member, kind);
			assert(ASN_SEQUENCE_ADD(&s->vals->list, m) == 0);
		}
	}
	return s;
}
static int
listadd_get(const void *st, int *kind) {
	const ListAdd_t *s = (const ListAdd_t *)st;
	int i;
	*kind = 0;
	if(s->vals) {
		assert(s->vals->list.count == 2);
		*kind = GETV(s->vals->list.array[0], ListAdd__vals__Member);
		for(i = 1; i < 2; i++)
			assert(GETV(s->vals->list.array[i], ListAdd__vals__Member)
			       == *kind);
	}
	return PID_GET(s);
}

struct ops {
	const char *name;
	asn_TYPE_descriptor_t *td;
	mk_f *mk;
	get_f *get;
	int set;	/* A SET: the order of the members is any in BER, XER */
	int absent;	/* The identifier may be absent */
	int nolink;	/* A value with an identifier and no link is not allowed */
};

#define ROW(NM, P, lc, SETV_, ABS, NOL)                                    \
	{#P #NM, &asn_DEF_##P##NM, P##lc##_mk, P##lc##_get, SETV_, ABS, NOL}
#define OPS(P, SETV_)                                                      \
	ROW(AddRoot, P, addroot, SETV_, 0, 0),                                 \
	ROW(AddAdd, P, addadd, SETV_, 1, 0),                                   \
	ROW(GrpRoot, P, grproot, SETV_, 0, 0),                                 \
	ROW(GrpAdd, P, grpadd, SETV_, 1, 0),                                   \
	ROW(GrpGrp, P, grpgrp, SETV_, 1, 0),                                   \
	ROW(GrpSame, P, grpsame, SETV_, 0, 1),                                 \
	ROW(AddGrp, P, addgrp, SETV_, 1, 0),                                   \
	ROW(DeepAdd, P, deepadd, SETV_, 1, 0)

static const struct ops all_ops[] = {
	OPS(, 0),
	{"ListAdd", &asn_DEF_ListAdd, listadd_mk, listadd_get, 0, 1, 0},
	OPS(S, 1),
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
		if(gid != id || k != kind) {
			fprintf(stderr, "%s id %d kind %d: got %d %d (syntax %d)\n",
			        o->name, id, kind, gid, k, (int)all_syntaxes[s]);
			assert(0);
		}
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

/* the open type of PER and OER has no tag: a value read as another type of
 * the same length may decode */
static int
tagged_syntax(enum asn_transfer_syntax s) {
	return s == ATS_DER || s == ATS_BER || s == ATS_BASIC_XER
	       || s == ATS_JER || s == ATS_JER_MINIFIED;
}

/* A value of another type than the identifier selects, or an absent
 * identifier: the check, the JER encoder and the decoders refuse it (all:
 * every codec; else the codecs whose values carry a tag or a name) */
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

/*
 * The members of a SET in another order (X.690 8.11.2: any order, X.693
 * 9.6.1): the children of the outermost element or TLV of buf, reversed
 * (mode 0) or the first one last (mode 1).
 */
static size_t
split_ber(const uint8_t *buf, size_t len, size_t *off, size_t *sz,
          size_t *hdr) {
	size_t p, n = 0;
	assert(buf[0] == 0x31 && buf[1] < 0x80);
	*hdr = 2;
	assert((size_t)buf[1] + 2 == len);
	for(p = 2; p < len;) {
		size_t l;
		assert((buf[p] & 0x1f) != 0x1f);
		assert(buf[p + 1] < 0x80);
		l = 2 + (size_t)buf[p + 1];
		off[n] = p;
		sz[n] = l;
		n++;
		p += l;
	}
	assert(p == len);
	return n;
}

static size_t
split_xer(const uint8_t *buf, size_t len, size_t *off, size_t *sz,
          size_t *hdr) {
	size_t p = 0, n = 0, start = 0;
	int depth = 0;
	/* skip the outermost opening tag */
	while(buf[p] != '>') p++;
	p++;
	*hdr = p;
	for(; p < len;) {
		size_t q = p;
		int closing, empty;
		if(buf[p] != '<') { p++; continue; }
		while(buf[q] != '>') q++;
		closing = buf[p + 1] == '/';
		empty = buf[q - 1] == '/';
		if(closing) {
			if(depth == 0) break;	/* the outermost closing tag */
			depth--;
			if(depth == 0) { off[n] = start; sz[n] = q + 1 - start; n++; }
		} else if(empty) {
			if(depth == 0) { off[n] = p; sz[n] = q + 1 - p; n++; }
		} else {
			if(depth == 0) start = p;
			depth++;
		}
		p = q + 1;
	}
	return n;
}

static uint8_t *
permute(const uint8_t *buf, size_t len, int xer, int mode, size_t *outlen) {
	size_t off[16], sz[16], hdr, n, i, o = 0;
	uint8_t *out = (uint8_t *)malloc(len + 16);
	size_t tail = 0;
	n = xer ? split_xer(buf, len, off, sz, &hdr) : split_ber(buf, len, off, sz, &hdr);
	assert(n >= 2 && n <= 16);
	if(xer) {
		/* the closing tag */
		tail = len - (off[n - 1] + sz[n - 1]);
	}
	memcpy(out, buf, hdr);
	o = hdr;
	for(i = 0; i < n; i++) {
		size_t j = mode == 0 ? n - 1 - i : (i + 1) % n;
		memcpy(out + o, buf + off[j], sz[j]);
		o += sz[j];
	}
	memcpy(out + o, buf + len - tail, tail);
	o += tail;
	*outlen = o;
	return out;
}

static void
check_orders(const struct ops *o, int id, int kind, int valid) {
	int xer, mode;
	void *st = o->mk(id, kind);
	for(xer = 0; xer < 2; xer++) {
		uint8_t *buf, *pb;
		size_t len, plen;
		enum asn_transfer_syntax syn = xer ? ATS_BASIC_XER : ATS_DER;
		assert(encode(o->td, syn, st, &buf, &len));
		for(mode = 0; mode < 2; mode++) {
			int ok, k;
			void *back;
			pb = permute(buf, len, xer, mode, &plen);
			back = decode(o->td, xer ? ATS_BASIC_XER : ATS_BER, pb, plen, &ok);
			if(valid) {
				if(!ok || o->get(back, &k) != id || k != kind) {
					fprintf(stderr, "%s (SET) order %d syntax %d: %d\n",
					        o->name, mode, xer, ok);
					assert(0);
				}
				assert(check_ok(o->td, back));
				ASN_STRUCT_FREE(*o->td, back);
			} else {
				assert(!ok);
			}
			free(pb);
		}
		free(buf);
	}
	ASN_STRUCT_FREE(*o->td, st);
}

static void
check_json(const struct ops *o, const char *json, int id, int kind) {
	int ok, k;
	void *st = decode(o->td, ATS_JER, json, strlen(json), &ok);
	if(!ok) {
		fprintf(stderr, "%s: JSON decoder failed: %s\n", o->name, json);
		assert(0);
	}
	assert(o->get(st, &k) == id && k == kind);
	assert(check_ok(o->td, st));
	ASN_STRUCT_FREE(*o->td, st);
}

static void
check_json_bad(const struct ops *o, const char *json) {
	int ok;
	void *st = decode(o->td, ATS_JER, json, strlen(json), &ok);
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

static const struct ops *
find(const char *name) {
	size_t i;
	for(i = 0; i < NOPS; i++)
		if(strcmp(all_ops[i].name, name) == 0) return &all_ops[i];
	assert(0);
	return 0;
}

int
main(void) {
	size_t i;

	/* _asn_outer is the member right before _asn_ctx (the skeletons find
	 * it there) */
	assert(offsetof(struct AddRoot__s, _asn_ctx)
	       - offsetof(struct AddRoot__s, _asn_outer) == sizeof(void *));
	assert(offsetof(struct GrpSame__ext1, _asn_ctx)
	       - offsetof(struct GrpSame__ext1, _asn_outer) == sizeof(void *));
	assert(offsetof(struct ListAdd__vals, _asn_ctx)
	       - offsetof(struct ListAdd__vals, _asn_outer) == sizeof(void *));

	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		check_valid(o, 1, 1);
		check_valid(o, 2, 2);
		if(!o->nolink) check_valid(o, 2, 0);	/* an id with no link */
		check_invalid(o, 1, 2, 0);
		check_invalid(o, 2, 1, 0);
		check_invalid(o, 3, 1, 1);	/* an id of no object */
		if(o->absent) {
			check_valid(o, -1, 0);	/* no id and no link */
			check_invalid(o, -1, 1, 1);	/* a link and no id */
		}
	}

	/* The members of a SET in any order in BER and XER */
	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		if(!o->set) continue;
		check_orders(o, 1, 1, 1);
		check_orders(o, 2, 2, 1);
		if(!o->nolink) check_orders(o, 2, 0, 1);
		check_orders(o, 1, 2, 0);
		check_orders(o, 2, 1, 0);
		check_orders(o, 3, 1, 0);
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
	check_json(find("AddAdd"), "{\"a\":true,\"id\":1,\"s\":{\"v\":true}}", 1, 1);
	check_json(find("AddAdd"), "{\"a\":true,\"s\":{\"v\":true},\"id\":1}", 1, 1);
	check_json(find("AddAdd"), "{\"s\":{\"v\":77},\"id\":2,\"a\":true}", 2, 2);
	check_json_bad(find("AddAdd"), "{\"a\":true,\"s\":{\"v\":77},\"id\":1}");
	check_json_bad(find("AddAdd"), "{\"a\":true,\"s\":{\"v\":true}}");
	check_json(find("GrpAdd"), "{\"a\":true,\"s\":{\"v\":true},\"id\":1}", 1, 1);
	check_json(find("GrpAdd"), "{\"a\":true,\"id\":1,\"s\":{\"v\":true}}", 1, 1);
	check_json(find("GrpSame"), "{\"a\":true,\"s\":{\"v\":true},\"id\":1}", 1, 1);
	check_json(find("SAddAdd"), "{\"s\":{\"v\":true},\"id\":1,\"a\":true}", 1, 1);
	check_json(find("ListAdd"), "{\"a\":true,\"vals\":[true,true],\"id\":1}", 1, 1);
	check_json_bad(find("ListAdd"), "{\"a\":true,\"vals\":[true,5],\"id\":1}");

	printf("Ok\n");
	return 0;
}
