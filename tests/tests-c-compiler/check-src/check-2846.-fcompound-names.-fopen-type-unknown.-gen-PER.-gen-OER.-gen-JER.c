/*
 * With -fopen-type-unknown, a value that no listed type of an extensible
 * linked object set decodes is kept as received (X.681 12.5, 12.9), in all
 * codecs. The S* types write the same encodings.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <U.h>
#include <W.h>
#include <ST.h>
#include <SU.h>
#include <SW.h>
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

/* BER and XER decoding in two parts: more is needed, then the same value */
static void
split(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
      const uint8_t *buf, size_t size, const void *whole) {
	size_t k;

	if(syn != ATS_DER && syn != ATS_CANONICAL_XER)
		return;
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

static OPEN_TYPE_raw_t *
add(void *list, enum asn_transfer_syntax syn, long x) {
	OPEN_TYPE_raw_t *v = calloc(1, sizeof(*v));
	assert(v);
	put(v, syn, x);
	assert(!ASN_SEQUENCE_ADD(list, v));
	return v;
}

/* every open value of T, U and W is <T>_PR_unknown */
static void
all_unknown_T(const T_t *t) {
	int i;
	assert(t->v.present == T__v_PR_unknown);
	assert(t->o && t->o->present == T__o_PR_unknown);
	assert(t->l.list.count == 3);
	for(i = 0; i < 3; i++)
		assert(t->l.list.array[i]->present == T__l__Member_PR_unknown);
	assert(t->s.list.count == 1);
	assert(t->s.list.array[0]->present == T__s__Member_PR_unknown);
	assert(t->c.present == T__c_PR_a);
	assert(t->c.choice.a.present == T__c__a_PR_unknown);
	assert(t->n.v.present == T__n__v_PR_unknown);
	assert(t->ext1 && t->ext1->g
	       && t->ext1->g->present == T__ext1__g_PR_unknown);
}

static void
all_unknown_U(const U_t *u) {
	assert(u->v.present == U__v_PR_unknown);
	assert(u->l.list.count == 1);
	assert(u->l.list.array[0]->present == U__l__Member_PR_unknown);
}

static void
all_unknown_W(const W_t *w) {
	assert(w->v.present == W__v_PR_unknown);
	assert(w->l.list.count == 2);
	assert(w->l.list.array[0]->present == W__l__Member_PR_unknown);
	assert(w->l.list.array[1]->present == W__l__Member_PR_unknown);
}

static void
try_one(const asn_TYPE_descriptor_t *sent, const void *value,
        const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
        int refused) {
	uint8_t buf[2048], out[2048];
	size_t n = encode(sent, value, syn, buf, sizeof(buf));
	enum asn_dec_rval_code_e code;
	void *st, *copy = 0;
	FILE *null;

	assert(n);
	if(syn == ATS_CANONICAL_XER) n = rename_root(sent, td, buf, n);
	st = decode(td, syn, buf, n, &code);
	if(refused) {
		assert(!st);
		return;
	}
	assert(st);
	if(td == &asn_DEF_T) all_unknown_T(st);
	else if(td == &asn_DEF_U) all_unknown_U(st);
	else all_unknown_W(st);
	assert(check(td, st) == 0);
	assert(encode(td, st, syn, out, sizeof(out)) == n);
	assert(memcmp(buf, out, n) == 0);
	copy = decode(td, syn, out, n, 0);
	assert(copy && td->op->compare_struct(td, st, copy) == 0);
	null = tmpfile();
	assert(null && asn_fprint(null, td, st) == 0);
	fclose(null);
	split(td, syn, buf, n, st);
	ASN_STRUCT_FREE(*td, copy);
	ASN_STRUCT_FREE(*td, st);
}

static void
try_sent(enum asn_transfer_syntax syn, long id, long x) {
	ST_t t;
	SU_t u;
	SW_t w;
	/* ids 3 and above: closed (3), or not in Single */
	int closed = id == 3;

	memset(&t, 0, sizeof(t));
	t.id = id;
	put(&t.v, syn, x);
	t.o = calloc(1, sizeof(*t.o));
	assert(t.o);
	put(t.o, syn, x);
	add(&t.l.list, syn, x);
	add(&t.l.list, syn, x + 1);
	add(&t.l.list, syn, x + 2);
	add(&t.s.list, syn, x);
	t.c.present = ST__c_PR_a;
	put(&t.c.choice.a, syn, x);
	put(&t.n.v, syn, x);
	t.ext1 = calloc(1, sizeof(*t.ext1));
	assert(t.ext1);
	t.ext1->g = calloc(1, sizeof(*t.ext1->g));
	assert(t.ext1->g);
	put(t.ext1->g, syn, x);
	try_one(&asn_DEF_ST, &t, &asn_DEF_T, syn, closed);
	ASN_STRUCT_RESET(asn_DEF_ST, &t);

	memset(&u, 0, sizeof(u));
	u.id = id;
	put(&u.v, syn, x);
	add(&u.l.list, syn, x);
	if(id == 2 || id == 3)	/* Single has no other ids */
		try_one(&asn_DEF_SU, &u, &asn_DEF_U, syn, closed);
	ASN_STRUCT_RESET(asn_DEF_SU, &u);

	memset(&w, 0, sizeof(w));
	ASN_SET_MKPRESENT(&w, SW_PR_v);
	ASN_SET_MKPRESENT(&w, SW_PR_l);
	ASN_SET_MKPRESENT(&w, SW_PR_id);
	w.id = id;
	put(&w.v, syn, x);
	add(&w.l.list, syn, x);
	add(&w.l.list, syn, x + 1);
	try_one(&asn_DEF_SW, &w, &asn_DEF_W, syn, closed);
	ASN_STRUCT_RESET(asn_DEF_SW, &w);
}

/* Values of the listed types are decoded as those types, none refused */
static void
listed(const asn_TYPE_descriptor_t *td) {
	int i, done = 0;

	for(i = 0; i < 100; i++) {
		void *st = 0;
		size_t s;
		if(asn_random_fill(td, &st, 60) != 0 || check(td, st)) {
			ASN_STRUCT_FREE(*td, st);
			continue;
		}
		done++;
		for(s = 0; s < NSYNS; s++) {
			static uint8_t buf[65536], out[65536];
			size_t n = encode(td, st, syns[s], buf, sizeof(buf));
			void *got;
			assert(n);
			got = decode(td, syns[s], buf, n, 0);
			assert(got);
			assert(check(td, got) == 0);
			assert(encode(td, got, syns[s], out, sizeof(out)) == n);
			assert(memcmp(buf, out, n) == 0);
			if(i < 3) split(td, syns[s], buf, n, got);
			ASN_STRUCT_FREE(*td, got);
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(done > 30);
}

/* U with id 2 and the octets of v */
static U_t *
ber_U(const uint8_t *v, size_t size) {
	uint8_t buf[64] = { 0x30, 0, 0x80, 0x01, 0x02, 0xa1, 0 };
	size_t n = 7;

	buf[6] = (uint8_t)size;
	memcpy(buf + n, v, size);
	n += size;
	buf[n++] = 0xa2;
	buf[n++] = 0x00;
	buf[1] = (uint8_t)(n - 2);
	return decode(&asn_DEF_U, ATS_BER, buf, n, 0);
}

int
main(void) {
	static const long ids[] = { 1, 2, 3, 4, 5 };
	static const uint8_t cut[] = { 0x02, 0x02, 0x00 };
	static const uint8_t two[] = { 0x05, 0x00, 0x05, 0x00 };
	static const uint8_t eoc[] = { 0x00, 0x00 };
	static const uint8_t open_end[] = { 0x24, 0x80, 0x04, 0x01, 0x41 };
	static const uint8_t whole[] = { 0x0c, 0x01, 0x41 };
	static const uint8_t indefinite[] = {
		0x30, 0x80, 0x80, 0x01, 0x02, 0xa1, 0x80,
		0x30, 0x80, 0x02, 0x01, 0x05, 0x02, 0x01, 0x06, 0x00, 0x00,
		0x00, 0x00, 0xa2, 0x00, 0x00, 0x00 };
	static const uint8_t small[] = {
		0x30, 0x0a, 0x80, 0x01, 0x06, 0xa1, 0x03, 0x02, 0x01, 0x09,
		0xa2, 0x00 };
	U_t *u;
	size_t i, s;

	for(s = 0; s < NSYNS; s++) {
		for(i = 0; i < sizeof(ids) / sizeof(ids[0]); i++) {
			try_sent(syns[s], ids[i], 5);
			try_sent(syns[s], ids[i], 100000);
		}
		fprintf(stderr, "syntax %d\n", (int)syns[s]);
	}
	/* indefinite lengths, cut at every octet */
	u = decode(&asn_DEF_U, ATS_BER, indefinite, sizeof(indefinite), 0);
	assert(u);
	assert(u->v.present == U__v_PR_unknown);
	split(&asn_DEF_U, ATS_DER, indefinite, sizeof(indefinite), u);
	ASN_STRUCT_FREE(asn_DEF_U, u);

	/* what is not one whole value stays refused */
	assert(!ber_U(cut, sizeof(cut)));
	assert(!ber_U(two, sizeof(two)));
	assert(!ber_U(eoc, sizeof(eoc)));
	assert(!ber_U(open_end, sizeof(open_end)));
	u = ber_U(whole, sizeof(whole));
	assert(u && u->v.present == U__v_PR_unknown);
	assert(check(&asn_DEF_U, u) == 0);
	/* the closed linked set of id 3 does not permit it */
	u->id = 3;
	assert(check(&asn_DEF_U, u) != 0);
	ASN_STRUCT_FREE(asn_DEF_U, u);

	/* INTEGER (0..7) is listed: 9 is decoded as it and refused */
	u = decode(&asn_DEF_U, ATS_BER, small, sizeof(small), 0);
	assert(u && u->v.present == U__v_PR_INTEGER_0_7_ && u->v.choice.INTEGER_0_7_ == 9);
	assert(check(&asn_DEF_U, u) != 0);
	ASN_STRUCT_FREE(asn_DEF_U, u);

	listed(&asn_DEF_T);
	listed(&asn_DEF_U);
	listed(&asn_DEF_W);
	return 0;
}
