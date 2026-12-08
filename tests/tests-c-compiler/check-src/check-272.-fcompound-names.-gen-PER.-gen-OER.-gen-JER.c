/*
 * Two or more [[ ]] groups in which the group that leads to an open type is
 * declared before the group that holds its identifier, and that group is
 * itself typed by a component outside it (see 272-at-late-groups-OK.asn1;
 * X.682 10.10, 10.18). PER and OER decode the groups after the roots, in the
 * order of the definition (X.691 19.7-19.9, X.696 16.4-16.5), BER and XER in
 * the order of the definition (X.690 8.9.2), a SET in any order (X.690
 * 8.11.2): the decoders skip the open types of the first group, which is
 * decoded again when the identifiers of all the groups are in
 * (ATF_OUTER_LATE). Round trips in every codec, a value of another type than
 * the identifier selects, an absent identifier, the members of a SET in other
 * orders in BER and XER, and input fed in short pieces.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <TwoOpen.h>
#include <TwoSeq.h>
#include <Three.h>
#include <Rev.h>
#include <Opt.h>
#include <STwoOpen.h>
#include <STwoSeq.h>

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

#define ALLOC(p) ((p) = calloc(1, sizeof(*(p))))

/*
 * mk(id, k1, k2): the root identifier id2 is k2 (1 or 2, and the open type
 * selected by it has kind k2); id is the identifier of the first open type
 * (-1: the group that holds it is absent); k1 is the kind of the first open
 * type (0: absent). get(st, &k1, &k2) returns the identifier (-1: absent).
 */
typedef void *(mk_f)(int id, int k1, int k2);
typedef int(get_f)(const void *st, int *k1, int *k2);

#define DEFS(P)                                                            \
	static void *P##twoopen_mk(int id, int k1, int k2) {                   \
		P##TwoOpen_t *s = (P##TwoOpen_t *)calloc(1, sizeof(*s));           \
		s->a = 1;                                                          \
		s->id2 = k2;                                                       \
		if(k1) {                                                           \
			ALLOC(s->ext1);                                                \
			SETV(&s->ext1->v, P##TwoOpen__ext1__v, k1);                    \
		}                                                                  \
		if(id >= 0) {                                                      \
			ALLOC(s->ext2);                                                \
			s->ext2->id = id;                                              \
			SETV(&s->ext2->u.w, P##TwoOpen__ext2__u__w, k2);               \
		}                                                                  \
		return s;                                                          \
	}                                                                      \
	static int P##twoopen_get(const void *st, int *k1, int *k2) {          \
		const P##TwoOpen_t *s = (const P##TwoOpen_t *)st;                  \
		*k1 = s->ext1 ? GETV(&s->ext1->v, P##TwoOpen__ext1__v) : 0;        \
		*k2 = (int)s->id2;                                                 \
		if(s->ext2)                                                        \
			assert(GETV(&s->ext2->u.w, P##TwoOpen__ext2__u__w) == *k2);    \
		return s->ext2 ? (int)s->ext2->id : -1;                            \
	}                                                                      \
	static void *P##twoseq_mk(int id, int k1, int k2) {                    \
		P##TwoSeq_t *s = (P##TwoSeq_t *)calloc(1, sizeof(*s));             \
		s->a = 1;                                                          \
		s->id2 = k2;                                                       \
		if(k1) {                                                           \
			ALLOC(s->ext1);                                                \
			SETV(&s->ext1->s.v, P##TwoSeq__ext1__s__v, k1);                \
		}                                                                  \
		if(id >= 0) {                                                      \
			ALLOC(s->ext2);                                                \
			s->ext2->id = id;                                              \
			SETV(&s->ext2->u.w, P##TwoSeq__ext2__u__w, k2);                \
		}                                                                  \
		return s;                                                          \
	}                                                                      \
	static int P##twoseq_get(const void *st, int *k1, int *k2) {           \
		const P##TwoSeq_t *s = (const P##TwoSeq_t *)st;                    \
		*k1 = s->ext1 ? GETV(&s->ext1->s.v, P##TwoSeq__ext1__s__v) : 0;    \
		*k2 = (int)s->id2;                                                 \
		if(s->ext2)                                                        \
			assert(GETV(&s->ext2->u.w, P##TwoSeq__ext2__u__w) == *k2);     \
		return s->ext2 ? (int)s->ext2->id : -1;                            \
	}

DEFS()
DEFS(S)

/* Three groups: the first two open types are selected by id (id3 is the
 * same; the second has the kind id selects), the third by the root */
static void *
three_mk(int id, int k1, int k2) {
	Three_t *s = (Three_t *)calloc(1, sizeof(*s));
	s->a = 1;
	s->id2 = k2;
	if(k1) {
		ALLOC(s->ext1);
		SETV(&s->ext1->v, Three__ext1__v, k1);
	}
	if(id >= 0) {
		ALLOC(s->ext2);
		s->ext2->id = id;
		SETV(&s->ext2->w, Three__ext2__w, id == 2 ? 2 : 1);
		ALLOC(s->ext3);
		s->ext3->id3 = id;
		SETV(&s->ext3->u.x, Three__ext3__u__x, k2);
	}
	return s;
}
static int
three_get(const void *st, int *k1, int *k2) {
	const Three_t *s = (const Three_t *)st;
	*k1 = s->ext1 ? GETV(&s->ext1->v, Three__ext1__v) : 0;
	*k2 = (int)s->id2;
	if(s->ext2) {
		assert(s->ext3 && s->ext3->id3 == s->ext2->id);
		assert(GETV(&s->ext3->u.x, Three__ext3__u__x) == *k2);
		assert(GETV(&s->ext2->w, Three__ext2__w) == (s->ext2->id == 2 ? 2 : 1));
	}
	return s->ext2 ? (int)s->ext2->id : -1;
}

/* The id group first */
static void *
rev_mk(int id, int k1, int k2) {
	Rev_t *s = (Rev_t *)calloc(1, sizeof(*s));
	s->a = 1;
	s->id2 = k2;
	if(id >= 0) {
		ALLOC(s->ext1);
		s->ext1->id = id;
		SETV(&s->ext1->u.w, Rev__ext1__u__w, k2);
	}
	if(k1) {
		ALLOC(s->ext2);
		SETV(&s->ext2->v, Rev__ext2__v, k1);
	}
	return s;
}
static int
rev_get(const void *st, int *k1, int *k2) {
	const Rev_t *s = (const Rev_t *)st;
	*k1 = s->ext2 ? GETV(&s->ext2->v, Rev__ext2__v) : 0;
	*k2 = (int)s->id2;
	if(s->ext1)
		assert(GETV(&s->ext1->u.w, Rev__ext1__u__w) == *k2);
	return s->ext1 ? (int)s->ext1->id : -1;
}

/* An open type and an id that may be absent: both groups are always there */
static void *
opt_mk(int id, int k1, int k2) {
	Opt_t *s = (Opt_t *)calloc(1, sizeof(*s));
	s->a = 1;
	s->id2 = k2;
	ALLOC(s->ext1);
	if(k1) {
		ALLOC(s->ext1->v);
		SETV(s->ext1->v, Opt__ext1__v, k1);
	}
	ALLOC(s->ext2);
	if(id >= 0) {
		ALLOC(s->ext2->id);
		*s->ext2->id = id;
	}
	SETV(&s->ext2->u.w, Opt__ext2__u__w, k2);
	return s;
}
static int
opt_get(const void *st, int *k1, int *k2) {
	const Opt_t *s = (const Opt_t *)st;
	/* a group with nothing in it may come back absent */
	*k1 = s->ext1 && s->ext1->v ? GETV(s->ext1->v, Opt__ext1__v) : 0;
	*k2 = (int)s->id2;
	assert(s->ext2);
	assert(GETV(&s->ext2->u.w, Opt__ext2__u__w) == *k2);
	return s->ext2->id ? (int)*s->ext2->id : -1;
}

struct ops {
	const char *name;
	asn_TYPE_descriptor_t *td;
	mk_f *mk;
	get_f *get;
	int set;	/* A SET: the order of the members is any in BER, XER */
	int always;	/* The group of the id is there even without an id */
};

static const struct ops all_ops[] = {
	{"TwoOpen", &asn_DEF_TwoOpen, twoopen_mk, twoopen_get, 0, 0},
	{"TwoSeq", &asn_DEF_TwoSeq, twoseq_mk, twoseq_get, 0, 0},
	{"Three", &asn_DEF_Three, three_mk, three_get, 0, 0},
	{"Rev", &asn_DEF_Rev, rev_mk, rev_get, 0, 0},
	{"Opt", &asn_DEF_Opt, opt_mk, opt_get, 0, 1},
	{"STwoOpen", &asn_DEF_STwoOpen, Stwoopen_mk, Stwoopen_get, 1, 0},
	{"STwoSeq", &asn_DEF_STwoSeq, Stwoseq_mk, Stwoseq_get, 1, 0},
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
check_valid(const struct ops *o, int id, int kind, int k2) {
	size_t s;
	void *st = o->mk(id, kind, k2);
	assert(check_ok(o->td, st));
	for(s = 0; s < NALL; s++) {
		uint8_t *buf, *buf2;
		size_t len, len2;
		int ok, k, kk2, gid;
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
		gid = o->get(back, &k, &kk2);
		if(gid != id || k != kind || kk2 != k2) {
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
check_invalid(const struct ops *o, int id, int kind, int k2, int all) {
	size_t s;
	void *st = o->mk(id, kind, k2);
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
check_orders(const struct ops *o, int id, int kind, int k2, int valid) {
	int xer, mode;
	void *st = o->mk(id, kind, k2);
	for(xer = 0; xer < 2; xer++) {
		uint8_t *buf, *pb;
		size_t len, plen;
		enum asn_transfer_syntax syn = xer ? ATS_BASIC_XER : ATS_DER;
		assert(encode(o->td, syn, st, &buf, &len));
		for(mode = 0; mode < 2; mode++) {
			int ok, k, kk2;
			void *back;
			pb = permute(buf, len, xer, mode, &plen);
			back = decode(o->td, xer ? ATS_BASIC_XER : ATS_BER, pb, plen, &ok);
			if(valid) {
				if(!ok || o->get(back, &k, &kk2) != id || k != kind || kk2 != k2) {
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


/* Feed the input in pieces of step octets, as a caller with a short buffer
 * does: the octets reported consumed are dropped, the rest is presented again
 * with more behind it. RC_WMORE until the last piece, then the value. */
static void
feed(const struct ops *o, enum asn_transfer_syntax syn, int id, int kind,
     int k2, size_t step) {
	void *st = o->mk(id, kind, k2);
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

	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		int id, k2;
		for(k2 = 1; k2 <= 2; k2++) {
			for(id = 1; id <= 2; id++) {
				check_valid(o, id, id, k2);
				check_valid(o, id, 0, k2);	/* an id and no link */
			}
			check_valid(o, -1, 0, k2);	/* no id and no link */
			check_invalid(o, 1, 2, k2, 0);	/* a value of another type */
			check_invalid(o, 2, 1, k2, 0);
			check_invalid(o, 3, 1, k2, 1);	/* an id of no object */
			check_invalid(o, -1, 1, k2, 1);	/* a link and no id */
		}
	}

	/* The members of a SET in any order in BER and XER */
	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		int k2;
		if(!o->set) continue;
		for(k2 = 1; k2 <= 2; k2++) {
			check_orders(o, 1, 1, k2, 1);
			check_orders(o, 2, 2, k2, 1);
			check_orders(o, 2, 0, k2, 1);
			check_orders(o, 1, 2, k2, 0);
			check_orders(o, 2, 1, k2, 0);
			check_orders(o, 3, 1, k2, 0);
		}
	}

	/* Input in short pieces: the group is decoded twice from the start of
	 * the call each time more input is needed */
	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		size_t step;
		for(step = 1; step <= 7; step += 3) {
			feed(o, ATS_DER, 2, 2, 1, step);
			feed(o, ATS_BASIC_XER, 1, 1, 2, step * 5);
			feed(o, ATS_BASIC_OER, 2, 2, 1, step);
			feed(o, ATS_UNALIGNED_BASIC_PER, 1, 1, 2, step);
		}
	}

	printf("Ok\n");
	return 0;
}
