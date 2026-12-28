/*
 * An open type whose type nothing selects (see 2410-open-value-OK.asn1) is
 * kept as its encoding (OPEN_TYPE_raw_t): it is written in the rules in which
 * it was received or filled, and in no other.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <BOOLEAN.h>
#include <INTEGER.h>
#include <T.h>
#include <TO.h>
#include <TS.h>
#include <TL.h>
#include <TC.h>
#include <TV.h>
#include <PI.h>
#include <PL.h>
#include <Big.h>

static const enum asn_transfer_syntax syns[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};
#define	NSYNS	(sizeof(syns) / sizeof(syns[0]))

static int
same_rules(size_t a, size_t b) {
	/* BASIC-XER and CANONICAL-XER read each other's values */
	return a == b || ((a == 4 || a == 5) && (b == 4 || b == 5));
}

static int
passes(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen) == 0;
}

/* The encoding of st, or NULL */
static void *
encode(size_t s, const asn_TYPE_descriptor_t *td, const void *st,
       size_t *size) {
	asn_encode_to_new_buffer_result_t res =
		asn_encode_to_new_buffer(0, syns[s], td, st);
	if(res.result.encoded < 0) {
		free(res.buffer);
		return 0;
	}
	assert(res.buffer);
	*size = res.result.encoded;
	return res.buffer;
}

static void *
decode(size_t s, const asn_TYPE_descriptor_t *td, const void *buf,
       size_t size) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syns[s], td, &st, buf, size);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return 0;
	}
	return st;
}

static void
fill_bool(OPEN_TYPE_raw_t *st, size_t s) {
	BOOLEAN_t v = 1;
	assert(OPEN_TYPE_raw_fromType(st, syns[s], &asn_DEF_BOOLEAN, &v) == 0);
}

static void
fill_big(OPEN_TYPE_raw_t *st, size_t s) {
	Big_t v;
	memset(&v, 0, sizeof(v));
	v.a = 1;
	assert(OCTET_STRING_fromBuf(&v.b, "ab", 2) == 0);
	assert(OPEN_TYPE_raw_fromType(st, syns[s], &asn_DEF_Big, &v) == 0);
	ASN_STRUCT_RESET(asn_DEF_Big, &v);
}

/* st, filled for the rules of syns[s], survives them and no other rules */
static void
round_trip(size_t s, const asn_TYPE_descriptor_t *td, const void *st,
           int has_value) {
	size_t size, size2, o;
	void *buf, *buf2, *back;

	assert(passes(td, st));
	buf = encode(s, td, st, &size);
	assert(buf);
	back = decode(s, td, buf, size);
	assert(back);
	assert(passes(td, back));
	buf2 = encode(s, td, back, &size2);
	assert(buf2 && size2 == size && !memcmp(buf, buf2, size));
	free(buf2);
	for(o = 0; o < NSYNS && has_value; o++) {
		if(same_rules(s, o)) continue;
		/* BASIC-XER writes a value from BER, PER or OER as hex text */
		if(o == 4 && s < 4) continue;
		buf2 = encode(o, td, back, &size2);
		if(buf2) {
			fprintf(stderr, "%s: %zu written by %zu\n", td->name, s, o);
			assert(!buf2);
		}
	}
	ASN_STRUCT_FREE(*td, back);
	free(buf);
}

static void
check_values(size_t s) {
	OPEN_TYPE_raw_t a, b, c;
	T_t t;
	TO_t to;
	struct TO__ext1 ext;
	TS_t ts;
	TL_t tl;
	TC_t tc;
	TV_t tv;
	PI_t pi;
	PL_t pl;

	memset(&a, 0, sizeof(a));
	memset(&b, 0, sizeof(b));
	memset(&c, 0, sizeof(c));
	fill_bool(&a, s);
	fill_big(&b, s);
	fill_big(&c, s);

	memset(&t, 0, sizeof(t));
	t.v = a;
	round_trip(s, &asn_DEF_T, &t, 1);

	memset(&to, 0, sizeof(to));
	to.a = 1;
	round_trip(s, &asn_DEF_TO, &to, 0);
	to.v = &b;
	to.w = &a;
	memset(&ext, 0, sizeof(ext));
	ext.x = c;
	to.ext1 = &ext;
	round_trip(s, &asn_DEF_TO, &to, 1);

	memset(&ts, 0, sizeof(ts));
	ts.v = a;
	ts.w = &b;
	round_trip(s, &asn_DEF_TS, &ts, 1);

	memset(&tl, 0, sizeof(tl));
	assert(ASN_SEQUENCE_ADD(&tl.l, &a) == 0);
	assert(ASN_SEQUENCE_ADD(&tl.l, &b) == 0);
	assert(ASN_SET_ADD(&tl.s, &c) == 0);
	round_trip(s, &asn_DEF_TL, &tl, 1);
	free(tl.l.list.array);
	free(tl.s.list.array);

	memset(&tc, 0, sizeof(tc));
	tc.present = TC_PR_v;
	tc.choice.v = b;
	round_trip(s, &asn_DEF_TC, &tc, 1);
	tc.present = TC_PR_w;
	round_trip(s, &asn_DEF_TC, &tc, 1);

	memset(&tv, 0, sizeof(tv));
	tv.v = b;
	round_trip(s, &asn_DEF_TV, &tv, 1);

	memset(&pi, 0, sizeof(pi));
	pi.z = 1;
	round_trip(s, &asn_DEF_PI, &pi, 0);
	pi.v = &b;
	round_trip(s, &asn_DEF_PI, &pi, 1);

	memset(&pl, 0, sizeof(pl));
	assert(ASN_SEQUENCE_ADD(&pl.list, &a) == 0);
	assert(ASN_SEQUENCE_ADD(&pl.list, &b) == 0);
	round_trip(s, &asn_DEF_PL, &pl, 1);
	free(pl.list.array);

	/* and the value can be decoded as its type */
	{
		Big_t *big = 0;
		assert(OPEN_TYPE_raw_toType(&b, &asn_DEF_Big, (void **)&big) == 0);
		assert(big->a == 1 && big->b.size == 2);
		ASN_STRUCT_FREE(asn_DEF_Big, big);
	}

	FREEMEM(a.raw.buf);
	FREEMEM(b.raw.buf);
	FREEMEM(c.raw.buf);
}

/* The octets of T holding the BOOLEAN TRUE, DER, UPER, APER and OER */
static void
check_octets(void) {
	static const char *want[] = {
		"\x30\x05\xa0\x03\x01\x01\xff", "\x01\x80", "\x01\x80", "\x01\xff"
	};
	static const size_t len[] = { 7, 2, 2, 2 };
	size_t s, size;

	for(s = 0; s < 4; s++) {
		T_t t;
		void *buf;
		memset(&t, 0, sizeof(t));
		fill_bool(&t.v, s);
		buf = encode(s, &asn_DEF_T, &t, &size);
		assert(buf && size == len[s] && !memcmp(buf, want[s], size));
		free(buf);
		FREEMEM(t.v.raw.buf);
	}
}

/* A value which was not filled */
static void
check_unset(void) {
	T_t t;
	size_t s, size;

	memset(&t, 0, sizeof(t));
	assert(!passes(&asn_DEF_T, &t));
	for(s = 0; s < NSYNS; s++)
		assert(!encode(s, &asn_DEF_T, &t, &size));
}

/* XER: the XML value of the type, or an xmlhstring (X.693 8.5) */
static void
check_xer(void) {
	static const struct {
		const char *xer;
		int read;
		const char *der;	/* NULL: the encoder fails */
		size_t der_len;
		const char *uper;
		size_t uper_len;
	} cases[] = {
		{ "<T><v><BOOLEAN><true/></BOOLEAN></v></T>", 1, 0, 0, 0, 0 },
		{ "<T><v>0101FF</v></T>", 1,
		  "\x30\x05\xa0\x03\x01\x01\xff", 7, "\x03\x01\x01\xff", 4 },
		{ "<T><v> 01 <!-- c --> 01 FF </v></T>", 1,
		  "\x30\x05\xa0\x03\x01\x01\xff", 7, "\x03\x01\x01\xff", 4 },
		{ "<T><v>80</v></T>", 1, 0, 0, "\x01\x80", 2 },
		{ "<T><v>0101FF00</v></T>", 1, 0, 0, "\x04\x01\x01\xff\x00", 5 },
		{ "<T><v></v></T>", 1, 0, 0, 0, 0 },
		{ "<T><v>0</v></T>", 0, 0, 0, 0, 0 },
		{ "<T><v>0G</v></T>", 0, 0, 0, 0, 0 },
		{ "<T><v>01<a/></v></T>", 0, 0, 0, 0, 0 },
		{ "<T><v><a/>01</v></T>", 0, 0, 0, 0, 0 },
		{ "<T><v><a></v></T>", 0, 0, 0, 0, 0 },
	};
	size_t i, size;

	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		T_t *t = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_T,
			(void **)&t, cases[i].xer, strlen(cases[i].xer));
		char *buf;
		fprintf(stderr, "%s\n", cases[i].xer);
		assert((rv.code == RC_OK) == cases[i].read);
		if(rv.code == RC_OK) {
			assert(passes(&asn_DEF_T, t));
			buf = encode(0, &asn_DEF_T, t, &size);
			assert(!buf == !cases[i].der);
			if(buf) assert(size == cases[i].der_len
				       && !memcmp(buf, cases[i].der, size));
			free(buf);
			buf = encode(1, &asn_DEF_T, t, &size);
			assert(!buf == !cases[i].uper);
			if(buf) assert(size == cases[i].uper_len
				       && !memcmp(buf, cases[i].uper, size));
			free(buf);
			/* BASIC-XER writes what it has read */
			buf = encode(4, &asn_DEF_T, t, &size);
			assert(buf);
			free(buf);
		}
		ASN_STRUCT_FREE(asn_DEF_T, t);
	}

	/* an element of a list, also as it was written before */
	{
		static const char *list[] = {
			"<TL><l><OPEN_TYPE>0101FF</OPEN_TYPE></l><s></s></TL>",
			"<TL><l><ANY>0101FF</ANY></l><s></s></TL>"
		};
		for(i = 0; i < sizeof(list) / sizeof(list[0]); i++) {
			TL_t *tl = 0;
			asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER,
				&asn_DEF_TL, (void **)&tl, list[i], strlen(list[i]));
			assert(rv.code == RC_OK && tl->l.list.count == 1);
			ASN_STRUCT_FREE(asn_DEF_TL, tl);
		}
	}

	/* hex text which a program puts in is checked */
	{
		static const char *bad[] = { "0", "0G", "01 0" };
		for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
			T_t t;
			memset(&t, 0, sizeof(t));
			t.v.codec = OPEN_TYPE_RAW_XER;
			t.v.raw.buf = (uint8_t *)bad[i];
			t.v.raw.size = strlen(bad[i]);
			assert(!passes(&asn_DEF_T, &t));
			assert(!encode(1, &asn_DEF_T, &t, &size));
		}
	}
}

/* No value of a type which nothing selects can be made up */
static void
check_random_fill(void) {
	int i;

	for(i = 0; i < 50; i++) {
		T_t *t = 0;
		TO_t *to = 0;
		assert(asn_random_fill(&asn_DEF_T, (void **)&t, 64) != 0);
		assert(!t);
		assert(asn_random_fill(&asn_DEF_TO, (void **)&to, 64) == 0);
		assert(!to->v && !to->w);
		ASN_STRUCT_FREE(asn_DEF_TO, to);
	}
}

int
main(void) {
	size_t s;

	for(s = 0; s < NSYNS; s++) {
		fprintf(stderr, "syntax %zu\n", s);
		check_values(s);
	}
	check_octets();
	check_unset();
	check_xer();
	check_random_fill();

	return 0;
}
