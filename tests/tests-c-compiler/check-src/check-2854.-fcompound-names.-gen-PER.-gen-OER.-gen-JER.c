#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <U.h>

static unsigned char buf[4][65536];

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};
#define NSYNTAX	(sizeof(syntax) / sizeof(syntax[0]))

static size_t
encode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax s,
		const void *st, unsigned char *out) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, s, td, st, out, sizeof(buf[0]));
	assert(er.encoded >= 0 && er.encoded <= (ssize_t)sizeof(buf[0]));
	return er.encoded;
}

static void *
xer(const asn_TYPE_descriptor_t *td, const char *text) {
	void *st = 0;
	asn_dec_rval_t rd = xer_decode(0, td, &st, text, strlen(text));
	assert(rd.code == RC_OK);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	return st;
}

#define HAS(v, n) \
	assert((v) && (v)->choice.INTEGER == (n))

/* The decoders filled every DEFAULT in */
static void
filled(const T_t *t) {
	int i;
	HAS(t->set.s.v, 5);
	HAS(t->set.s.x, 6);
	assert(t->set.s.ext1);
	HAS(t->set.s.ext1->g.v, 7);
	if(t->ch.c.present == T__ch__c_PR_s)
		HAS(t->ch.c.choice.s.v, 5);
	else
		HAS(t->ch.c.choice.e.v, 6);
	assert(t->of.l.list.count == 3);
	for(i = 0; i < 3; i++) HAS(t->of.l.list.array[i]->v, 5);
	HAS(t->so.l.list.array[0]->v, 5);
	assert(t->deep.l.list.array[0]->present == T__deep__l__Member_PR_s);
	for(i = 0; i < 3; i++)
		HAS(t->deep.l.list.array[0]->choice.s.d.list.array[i]->v, 5);
	HAS(t->late.l.list.array[0]->v, 5);
}

/* As made by hand: no structure knows its holder */
static void
by_hand(T_t *t) {
	int i, j;
	t->set._asn_outer = 0;
	t->set.s._asn_outer = 0;
	t->set.s.ext1->_asn_outer = 0;
	t->set.s.ext1->g._asn_outer = 0;
	t->ch.c._asn_outer = 0;
	if(t->ch.c.present == T__ch__c_PR_s)
		t->ch.c.choice.s._asn_outer = 0;
	else
		t->ch.c.choice.e._asn_outer = 0;
	t->of.l._asn_outer = 0;
	for(i = 0; i < t->of.l.list.count; i++)
		t->of.l.list.array[i]->_asn_outer = 0;
	t->so.l._asn_outer = 0;
	for(i = 0; i < t->so.l.list.count; i++)
		t->so.l.list.array[i]->_asn_outer = 0;
	t->deep.l._asn_outer = 0;
	for(i = 0; i < t->deep.l.list.count; i++) {
		struct T__deep__l__Member *m = t->deep.l.list.array[i];
		m->_asn_outer = 0;
		if(m->present != T__deep__l__Member_PR_s) continue;
		m->choice.s._asn_outer = 0;
		m->choice.s.d._asn_outer = 0;
		for(j = 0; j < m->choice.s.d.list.count; j++)
			m->choice.s.d.list.array[j]->_asn_outer = 0;
	}
	t->late.l._asn_outer = 0;
	for(i = 0; i < t->late.l.list.count; i++)
		t->late.l.list.array[i]->_asn_outer = 0;
}

static void
check_t(const char *absent, const char *given) {
	const char *other =
		"<T><set><id>1</id><s><k>0</k><v><INTEGER>15</INTEGER></v><x>"
		"<INTEGER>16</INTEGER></x><g><v><INTEGER>17</INTEGER></v></g>"
		"<y/></s></set><ch><id>1</id><c><s><v><INTEGER>15</INTEGER></"
		"v></s></c></ch><of><id>1</id><l><SEQUENCE><v><INTEGER>15</IN"
		"TEGER></v></SEQUENCE><SEQUENCE><v><INTEGER>15</INTEGER></v><"
		"/SEQUENCE><SEQUENCE><v><INTEGER>15</INTEGER></v></SEQUENCE><"
		"/l></of><so><id>1</id><l><SEQUENCE><v><INTEGER>15</INTEGER><"
		"/v></SEQUENCE></l></so><deep><id>1</id><l><s><d><SEQUENCE><v"
		"><INTEGER>15</INTEGER></v></SEQUENCE><SEQUENCE><v><INTEGER>1"
		"5</INTEGER></v></SEQUENCE><SEQUENCE><v><INTEGER>15</INTEGER>"
		"</v></SEQUENCE></d></s><n/></l></deep><late><l><SEQUENCE><v>"
		"<INTEGER>15</INTEGER></v></SEQUENCE></l><id>1</id></late></T"
		">";
	unsigned int i;

	for(i = 0; i < NSYNTAX; i++) {
		T_t *a = xer(&asn_DEF_T, absent);
		T_t *g = xer(&asn_DEF_T, given);
		T_t *o = xer(&asn_DEF_T, other);
		T_t *b = 0;
		asn_dec_rval_t rd;
		size_t len, olen;

		len = encode(&asn_DEF_T, syntax[i], g, buf[0]);
		assert(len == encode(&asn_DEF_T, syntax[i], a, buf[1]));
		assert(memcmp(buf[0], buf[1], len) == 0);
		by_hand(g);
		assert(len == encode(&asn_DEF_T, syntax[i], g, buf[1]));
		assert(memcmp(buf[0], buf[1], len) == 0);

		rd = asn_decode(0, syntax[i], &asn_DEF_T, (void **)&b,
			buf[0], len);
		assert(rd.code == RC_OK);
		filled(b);
		ASN_STRUCT_FREE(asn_DEF_T, b);
		b = 0;

		/* other values are not left out */
		olen = encode(&asn_DEF_T, syntax[i], o, buf[2]);
		assert(olen > len);
		by_hand(o);
		assert(olen == encode(&asn_DEF_T, syntax[i], o, buf[3]));
		assert(memcmp(buf[2], buf[3], olen) == 0);
		rd = asn_decode(0, syntax[i], &asn_DEF_T, (void **)&b,
			buf[2], olen);
		assert(rd.code == RC_OK);
		assert(olen == encode(&asn_DEF_T, syntax[i], b, buf[3]));
		assert(memcmp(buf[2], buf[3], olen) == 0);

		ASN_STRUCT_FREE(asn_DEF_T, a);
		ASN_STRUCT_FREE(asn_DEF_T, g);
		ASN_STRUCT_FREE(asn_DEF_T, o);
		ASN_STRUCT_FREE(asn_DEF_T, b);
	}
}

static void
random_values(const asn_TYPE_descriptor_t *td) {
	int n, made = 0;
	unsigned int i;

	for(n = 0; n < 100; n++) {
		void *a = 0;
		if(asn_random_fill(td, &a, 200) != 0) continue;
		made++;
		assert(asn_check_constraints(td, a, 0, 0) == 0);
		for(i = 0; i < NSYNTAX; i++) {
			void *b = 0;
			size_t len = encode(td, syntax[i], a, buf[0]);
			asn_dec_rval_t rd = asn_decode(0, syntax[i], td, &b,
				buf[0], len);
			assert(rd.code == RC_OK);
			assert(len == encode(td, syntax[i], b, buf[1]));
			assert(memcmp(buf[0], buf[1], len) == 0);
			ASN_STRUCT_FREE(*td, b);
		}
		ASN_STRUCT_FREE(*td, a);
	}
	assert(made > 20);
}

int
main(void) {
	const char *u_absent = "<U><a><id>1</id><c></c></a></U>";
	const char *u_given =
		"<U><a><id>1</id><c><v><INTEGER>5</INTEGER></v></c></a></U>";
	unsigned int i;

	check_t(
		"<T><set><id>1</id><s><k>0</k><g></g><y/></s></set><ch><id>1<"
		"/id><c><s></s></c></ch><of><id>1</id><l><SEQUENCE></SEQUENCE"
		"><SEQUENCE></SEQUENCE><SEQUENCE></SEQUENCE></l></of><so><id>"
		"1</id><l><SEQUENCE></SEQUENCE></l></so><deep><id>1</id><l><s"
		"><d><SEQUENCE></SEQUENCE><SEQUENCE></SEQUENCE><SEQUENCE></SE"
		"QUENCE></d></s><n/></l></deep><late><l><SEQUENCE></SEQUENCE>"
		"</l><id>1</id></late></T>",
		"<T><set><id>1</id><s><k>0</k><v><INTEGER>5</INTEGER></v><x><"
		"INTEGER>6</INTEGER></x><g><v><INTEGER>7</INTEGER></v></g><y/"
		"></s></set><ch><id>1</id><c><s><v><INTEGER>5</INTEGER></v></"
		"s></c></ch><of><id>1</id><l><SEQUENCE><v><INTEGER>5</INTEGER"
		"></v></SEQUENCE><SEQUENCE><v><INTEGER>5</INTEGER></v></SEQUE"
		"NCE><SEQUENCE><v><INTEGER>5</INTEGER></v></SEQUENCE></l></of"
		"><so><id>1</id><l><SEQUENCE><v><INTEGER>5</INTEGER></v></SEQ"
		"UENCE></l></so><deep><id>1</id><l><s><d><SEQUENCE><v><INTEGE"
		"R>5</INTEGER></v></SEQUENCE><SEQUENCE><v><INTEGER>5</INTEGER"
		"></v></SEQUENCE><SEQUENCE><v><INTEGER>5</INTEGER></v></SEQUE"
		"NCE></d></s><n/></l></deep><late><l><SEQUENCE><v><INTEGER>5<"
		"/INTEGER></v></SEQUENCE></l><id>1</id></late></T>");
	check_t(
		"<T><set><id>1</id><s><k>0</k><g></g><y/></s></set><ch><id>1<"
		"/id><c><e></e></c></ch><of><id>1</id><l><SEQUENCE></SEQUENCE"
		"><SEQUENCE></SEQUENCE><SEQUENCE></SEQUENCE></l></of><so><id>"
		"1</id><l><SEQUENCE></SEQUENCE></l></so><deep><id>1</id><l><s"
		"><d><SEQUENCE></SEQUENCE><SEQUENCE></SEQUENCE><SEQUENCE></SE"
		"QUENCE></d></s><n/></l></deep><late><l><SEQUENCE></SEQUENCE>"
		"</l><id>1</id></late></T>",
		"<T><set><id>1</id><s><k>0</k><v><INTEGER>5</INTEGER></v><x><"
		"INTEGER>6</INTEGER></x><g><v><INTEGER>7</INTEGER></v></g><y/"
		"></s></set><ch><id>1</id><c><e><v><INTEGER>6</INTEGER></v></"
		"e></c></ch><of><id>1</id><l><SEQUENCE><v><INTEGER>5</INTEGER"
		"></v></SEQUENCE><SEQUENCE><v><INTEGER>5</INTEGER></v></SEQUE"
		"NCE><SEQUENCE><v><INTEGER>5</INTEGER></v></SEQUENCE></l></of"
		"><so><id>1</id><l><SEQUENCE><v><INTEGER>5</INTEGER></v></SEQ"
		"UENCE></l></so><deep><id>1</id><l><s><d><SEQUENCE><v><INTEGE"
		"R>5</INTEGER></v></SEQUENCE><SEQUENCE><v><INTEGER>5</INTEGER"
		"></v></SEQUENCE><SEQUENCE><v><INTEGER>5</INTEGER></v></SEQUE"
		"NCE></d></s><n/></l></deep><late><l><SEQUENCE><v><INTEGER>5<"
		"/INTEGER></v></SEQUENCE></l><id>1</id></late></T>");

	for(i = 0; i < NSYNTAX; i++) {
		U_t *a = xer(&asn_DEF_U, u_absent);
		U_t *g = xer(&asn_DEF_U, u_given);
		U_t *b = 0;
		size_t len = encode(&asn_DEF_U, syntax[i], g, buf[0]);

		assert(len == encode(&asn_DEF_U, syntax[i], a, buf[1]));
		assert(memcmp(buf[0], buf[1], len) == 0);
		g->choice.a.c._asn_outer = 0;
		assert(len == encode(&asn_DEF_U, syntax[i], g, buf[1]));
		assert(memcmp(buf[0], buf[1], len) == 0);
		assert(asn_decode(0, syntax[i], &asn_DEF_U, (void **)&b,
			buf[0], len).code == RC_OK);
		HAS(b->choice.a.c.v, 5);
		ASN_STRUCT_FREE(asn_DEF_U, a);
		ASN_STRUCT_FREE(asn_DEF_U, g);
		ASN_STRUCT_FREE(asn_DEF_U, b);
	}

	random_values(&asn_DEF_T);
	random_values(&asn_DEF_U);

	return 0;
}
