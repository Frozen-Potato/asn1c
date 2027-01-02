/*
 * With -fopen-type-unknown, a value that no listed type decodes is kept only
 * where every table constraint may permit it (X.681 12.5, 12.9; X.682 10.19
 * to 10.21), in all codecs. The Send* types write the same encodings.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <TwoRel.h>
#include <TwoSet.h>
#include <Simple.h>
#include <Linked.h>
#include <Three.h>
#include <Closed.h>
#include <Listed.h>
#include <Third.h>
#include <ByGroup.h>
#include <Sealed.h>
#include <ByGroupMore.h>
#include <ByGroupRel.h>
#include <ByKey.h>
#include <Send.h>
#include <SendSet.h>
#include <Other.h>

static const enum asn_transfer_syntax syns[] = {
	ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_CANONICAL_PER, ATS_JER_MINIFIED, ATS_CANONICAL_XER };
#define	NSYNS	(sizeof(syns) / sizeof(syns[0]))
#define	DECODE_AS(s)	((s) == ATS_DER ? ATS_BER : (s))

static size_t
encode(const asn_TYPE_descriptor_t *td, const void *st,
       enum asn_transfer_syntax syn, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, syn, td, st, buf, size);
	if(er.encoded < 0 || (size_t)er.encoded > size) return 0;
	return (size_t)er.encoded;
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
       const uint8_t *buf, size_t size, enum asn_dec_rval_code_e *code) {
	void *st = 0;
	asn_dec_rval_t rv =
		asn_decode(0, DECODE_AS(syn), td, &st, buf, size);
	if(rv.code == RC_OK && rv.consumed != size) rv.code = RC_FAIL;
	if(code) *code = rv.code;
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return 0;
	}
	return st;
}

/* The XML element of the whole value is named after its type */
static size_t
rename_root(const asn_TYPE_descriptor_t *sent, const asn_TYPE_descriptor_t *td,
            uint8_t *buf, size_t n) {
	size_t from = strlen(sent->xml_tag);
	uint8_t body[2048];
	size_t len = n - 2 * from - 5;

	memcpy(body, buf + from + 2, len);
	n = (size_t)sprintf((char *)buf, "<%s>", td->xml_tag);
	memcpy(buf + n, body, len);
	n += len;
	n += (size_t)sprintf((char *)buf + n, "</%s>", td->xml_tag);
	return n;
}

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[256];
	size_t len = sizeof(err);
	return asn_check_constraints(td, st, err, &len);
}

/* BER and XER decoding in two parts: more is needed, then the same value;
 * OER and PER: every prefix is refused */
static void
split(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
      const uint8_t *buf, size_t size, const void *whole) {
	size_t k;

	if(syn == ATS_JER_MINIFIED)
		return;
	if(syn != ATS_DER && syn != ATS_CANONICAL_XER) {
		/* OER and PER: no truncated message is a value */
		for(k = 0; k < size; k++) {
			void *st = 0;
			asn_dec_rval_t rv =
				asn_decode(0, DECODE_AS(syn), td, &st, buf, k);
			if(rv.code == RC_OK)
				fprintf(stderr, "%s, syntax %d: %zu of %zu taken\n",
					td->name, (int)syn, k, size);
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(*td, st);
		}
		return;
	}
	for(k = 0; k < size; k++) {
		void *st = 0;
		asn_dec_rval_t rv =
			asn_decode(0, DECODE_AS(syn), td, &st, buf, k);
		size_t at = rv.consumed;
		assert(rv.code == RC_WMORE);
		/* the XER decoder wants the text again, the BER one goes on */
		assert(at <= k);
		rv = asn_decode(0, DECODE_AS(syn), td, &st, buf + at, size - at);
		assert(rv.code == RC_OK && at + rv.consumed == size);
		if(whole) assert(td->op->compare_struct(td, st, whole) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

static void
put(OPEN_TYPE_raw_t *st, enum asn_transfer_syntax syn, long x) {
	Other_t o;
	memset(&o, 0, sizeof(o));
	o.x = x;
	o.y = 6;
	assert(!OPEN_TYPE_raw_fromType(st, syn, &asn_DEF_Other, &o));
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_TwoRel(const void *p) {
	const TwoRel_t *t = p;
	assert(t->v.present == TwoRel__v_PR_unknown);
	assert(t->o && t->o->present == TwoRel__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == TwoRel__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == TwoRel__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == TwoRel__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_TwoRel(long id) {
	TwoRel_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = TwoRel__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_TwoRel, &t);
	ASN_STRUCT_RESET(asn_DEF_TwoRel, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_TwoSet(const void *p) {
	const TwoSet_t *t = p;
	assert(t->v.present == TwoSet__v_PR_unknown);
	assert(t->o && t->o->present == TwoSet__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == TwoSet__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == TwoSet__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == TwoSet__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_TwoSet(long id) {
	TwoSet_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = TwoSet__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_TwoSet, &t);
	ASN_STRUCT_RESET(asn_DEF_TwoSet, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_Simple(const void *p) {
	const Simple_t *t = p;
	assert(t->v.present == Simple__v_PR_unknown);
	assert(t->o && t->o->present == Simple__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == Simple__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == Simple__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == Simple__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_Simple(long id) {
	Simple_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = Simple__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_Simple, &t);
	ASN_STRUCT_RESET(asn_DEF_Simple, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_Linked(const void *p) {
	const Linked_t *t = p;
	assert(t->v.present == Linked__v_PR_unknown);
	assert(t->o && t->o->present == Linked__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == Linked__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == Linked__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == Linked__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_Linked(long id) {
	Linked_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = Linked__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_Linked, &t);
	ASN_STRUCT_RESET(asn_DEF_Linked, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_Three(const void *p) {
	const Three_t *t = p;
	assert(t->v.present == Three__v_PR_unknown);
	assert(t->o && t->o->present == Three__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == Three__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == Three__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == Three__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_Three(long id) {
	Three_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = Three__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_Three, &t);
	ASN_STRUCT_RESET(asn_DEF_Three, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_Closed(const void *p) {
	const Closed_t *t = p;
	assert(t->v.present == Closed__v_PR_unknown);
	assert(t->o && t->o->present == Closed__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == Closed__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == Closed__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == Closed__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_Closed(long id) {
	Closed_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = Closed__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_Closed, &t);
	ASN_STRUCT_RESET(asn_DEF_Closed, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_Listed(const void *p) {
	const Listed_t *t = p;
	assert(t->v.present == Listed__v_PR_unknown);
	assert(t->o && t->o->present == Listed__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == Listed__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == Listed__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == Listed__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_Listed(long id) {
	Listed_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = Listed__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_Listed, &t);
	ASN_STRUCT_RESET(asn_DEF_Listed, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_Third(const void *p) {
	const Third_t *t = p;
	assert(t->v.present == Third__v_PR_unknown);
	assert(t->o && t->o->present == Third__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == Third__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == Third__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == Third__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_Third(long id) {
	Third_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = Third__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_Third, &t);
	ASN_STRUCT_RESET(asn_DEF_Third, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_ByGroup(const void *p) {
	const ByGroup_t *t = p;
	assert(t->v.present == ByGroup__v_PR_unknown);
	assert(t->o && t->o->present == ByGroup__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == ByGroup__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == ByGroup__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == ByGroup__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_ByGroup(long id) {
	ByGroup_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = ByGroup__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_ByGroup, &t);
	ASN_STRUCT_RESET(asn_DEF_ByGroup, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_ByGroupMore(const void *p) {
	const ByGroupMore_t *t = p;
	assert(t->v.present == ByGroupMore__v_PR_unknown);
	assert(t->o && t->o->present == ByGroupMore__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == ByGroupMore__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == ByGroupMore__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == ByGroupMore__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_ByGroupMore(long id) {
	ByGroupMore_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = ByGroupMore__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_ByGroupMore, &t);
	ASN_STRUCT_RESET(asn_DEF_ByGroupMore, &t);
	return r;
}

/* one raw value in every component, then as <T>_PR_unknown or refused */
static void
is_ByGroupRel(const void *p) {
	const ByGroupRel_t *t = p;
	assert(t->v.present == ByGroupRel__v_PR_unknown);
	assert(t->o && t->o->present == ByGroupRel__o_PR_unknown);
	assert(t->l.list.count == 2);
	assert(t->l.list.array[0]->present == ByGroupRel__l__Member_PR_unknown);
	assert(t->l.list.array[1]->present == ByGroupRel__l__Member_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == ByGroupRel__ext1__g_PR_unknown);
}

/* a raw value set by hand: the check judges it too */
static int
hand_ByGroupRel(long id) {
	ByGroupRel_t t;
	int r;
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.present = ByGroupRel__v_PR_unknown;
	put(&t.v.choice.unknown, ATS_DER, 5);
	r = check(&asn_DEF_ByGroupRel, &t);
	ASN_STRUCT_RESET(asn_DEF_ByGroupRel, &t);
	return r;
}

static void
fill_Send(Send_t *s, enum asn_transfer_syntax syn, long id) {
	Other_t o;
	int i;
	memset(s, 0, sizeof(*s));
	memset(&o, 0, sizeof(o));
	o.x = 5;
	o.y = 6;
	s->id = id;
	s->v.present = Send__v_PR_Other;
	s->v.choice.Other = o;
	s->o = calloc(1, sizeof(*s->o));
	assert(s->o);
	s->o->present = Send__o_PR_Other;
	s->o->choice.Other = o;
	for(i = 0; i < 2; i++) {
		Send__l__Member *m = calloc(1, sizeof(*m));
		assert(m);
		m->present = Send__l__Member_PR_Other;
		m->choice.Other = o;
		assert(!ASN_SEQUENCE_ADD(&s->l.list, m));
	}
	s->ext1 = calloc(1, sizeof(*s->ext1));
	assert(s->ext1);
	s->ext1->g = calloc(1, sizeof(*s->ext1->g));
	assert(s->ext1->g);
	s->ext1->g->present = Send__ext1__g_PR_Other;
	s->ext1->g->choice.Other = o;
	(void)syn;
}

static void
fill_SendSet(SendSet_t *s, enum asn_transfer_syntax syn, long id) {
	Other_t o;
	int i;
	memset(s, 0, sizeof(*s));
	memset(&o, 0, sizeof(o));
	o.x = 5;
	o.y = 6;
	s->id = id;
	s->v.present = SendSet__v_PR_Other;
	s->v.choice.Other = o;
	s->o = calloc(1, sizeof(*s->o));
	assert(s->o);
	s->o->present = SendSet__o_PR_Other;
	s->o->choice.Other = o;
	for(i = 0; i < 2; i++) {
		SendSet__l__Member *m = calloc(1, sizeof(*m));
		assert(m);
		m->present = SendSet__l__Member_PR_Other;
		m->choice.Other = o;
		assert(!ASN_SEQUENCE_ADD(&s->l.list, m));
	}
	s->ext1 = calloc(1, sizeof(*s->ext1));
	assert(s->ext1);
	s->ext1->g = calloc(1, sizeof(*s->ext1->g));
	assert(s->ext1->g);
	s->ext1->g->present = SendSet__ext1__g_PR_Other;
	s->ext1->g->choice.Other = o;
	(void)syn;
}

static void
try_one(const asn_TYPE_descriptor_t *sent, const void *value,
        const asn_TYPE_descriptor_t *td, void (*is)(const void *),
        enum asn_transfer_syntax syn) {
	uint8_t buf[2048], out[2048];
	size_t n = encode(sent, value, syn, buf, sizeof(buf));
	enum asn_dec_rval_code_e code;
	void *st, *copy;

	assert(n);
	if(syn == ATS_CANONICAL_XER) n = rename_root(sent, td, buf, n);
	st = decode(td, syn, buf, n, &code);
	if(!is) {
		if(st) fprintf(stderr, "%s, syntax %d: not refused\n",
			td->name, (int)syn);
		assert(!st);
		return;
	}
	if(!st) fprintf(stderr, "%s, syntax %d: refused\n", td->name, (int)syn);
	assert(st);
	is(st);
	assert(check(td, st) == 0);
	assert(encode(td, st, syn, out, sizeof(out)) == n);
	assert(memcmp(buf, out, n) == 0);
	copy = decode(td, syn, out, n, 0);
	assert(copy && td->op->compare_struct(td, st, copy) == 0);
	split(td, syn, buf, n, st);
	ASN_STRUCT_FREE(*td, copy);
	ASN_STRUCT_FREE(*td, st);
}

/* random values pass the checks and come back from every codec */
static void
filled(const asn_TYPE_descriptor_t *td) {
	int i;
	size_t s;
	int done = 0;

	for(i = 0; i < 40; i++) {
		void *st = 0;
		uint8_t buf[8192];
		if(asn_random_fill(td, &st, 64) || check(td, st)) {
			ASN_STRUCT_FREE(*td, st);
			continue;
		}
		for(s = 0; s < NSYNS; s++) {
			size_t n = encode(td, st, syns[s], buf, sizeof(buf));
			void *copy;
			if(!n) continue;
			copy = decode(td, syns[s], buf, n, 0);
			if(!copy) fprintf(stderr, "%s, syntax %d: refused\n",
				td->name, (int)syns[s]);
			assert(copy);
			assert(check(td, copy) == 0);
			ASN_STRUCT_FREE(*td, copy);
			done++;
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(done > 40);
}

static void
jer_key(long key, int kept) {
	char buf[80];
	int n = snprintf(buf, sizeof(buf), "{\"key\":%ld,\"grp\":1,\"v\":\"AB\"}",
		key);
	void *st = decode(&asn_DEF_ByKey, ATS_JER_MINIFIED,
		(const uint8_t *)buf, (size_t)n, 0);
	assert(!st == !kept);
	ASN_STRUCT_FREE(asn_DEF_ByKey, st);
}

int
main(void) {
	size_t s;
	long id;

	for(s = 0; s < NSYNS; s++) {
		enum asn_transfer_syntax syn = syns[s];
		for(id = 1; id <= 2; id++) {
			Send_t v;
			SendSet_t w;
			/* id 2 has a closed linked set */
			int one = id == 1;
			fill_Send(&v, syn, id);
			fill_SendSet(&w, syn, id);
#define	TRY(T, kept) \
	try_one(&asn_DEF_Send, &v, &asn_DEF_##T, (kept) ? is_##T : 0, syn)
			TRY(TwoRel, one);
			TRY(Simple, one);
			TRY(Linked, one);
			TRY(Three, one);
			TRY(Closed, 0);
			TRY(Listed, 0);
			TRY(Third, 0);
			/* no UNIQUE field: any type for a group of the set */
			TRY(ByGroup, 1);
			TRY(ByGroupMore, 1);
			TRY(ByGroupRel, one);
			try_one(&asn_DEF_Send, &v, &asn_DEF_Sealed, 0, syn);
			try_one(&asn_DEF_SendSet, &w, &asn_DEF_TwoSet,
				one ? is_TwoSet : 0, syn);
			ASN_STRUCT_RESET(asn_DEF_Send, &v);
			ASN_STRUCT_RESET(asn_DEF_SendSet, &w);
		}
	}

	assert(hand_TwoRel(1) == 0 && hand_TwoRel(2) != 0);
	assert(hand_Simple(1) == 0 && hand_Simple(2) != 0);
	assert(hand_Linked(1) == 0);
	assert(hand_Closed(1) != 0);
	assert(hand_Listed(1) != 0);
	assert(hand_Third(1) != 0);
	assert(hand_ByGroup(1) == 0);
	assert(hand_ByGroupMore(1) == 0);
	assert(hand_ByGroupRel(1) == 0);

	filled(&asn_DEF_TwoRel);
	filled(&asn_DEF_Simple);
	filled(&asn_DEF_Closed);
	filled(&asn_DEF_Listed);
	filled(&asn_DEF_Third);
	filled(&asn_DEF_ByGroup);
	filled(&asn_DEF_ByGroupMore);

	/* a UNIQUE field which is referred to and found decides the type */
	jer_key(1, 0);
	jer_key(9, 1);
	return 0;
}
