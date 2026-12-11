/*
 * An object without an identifier field that has a DEFAULT, identifier
 * fields of composite types, and constructed DEFAULTs with a REAL member and
 * a group (see 328-table-id-default-composite-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Ti.h>
#include <Ts.h>
#include <Tp.h>
#include <Tx.h>
#include <Tg.h>
#include <Df.h>

#define NFILL 300

static int
ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen);
}

static void
fill(const asn_TYPE_descriptor_t *td) {
	int k;
	for(k = 0; k < NFILL; k++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 64) == 0);
		assert(ok(td, st) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

/* decode the XER document into a new structure */
static void *
xer(const asn_TYPE_descriptor_t *td, const char *doc) {
	void *st = 0;
	asn_dec_rval_t rv = xer_decode(0, td, &st, doc, strlen(doc));
	assert(rv.code == RC_OK);
	return st;
}

/* does the XER document decode? */
static int
xer_ok(const asn_TYPE_descriptor_t *td, const char *doc) {
	void *st = 0;
	asn_dec_rval_t rv = xer_decode(0, td, &st, doc, strlen(doc));
	ASN_STRUCT_FREE(*td, st);
	return rv.code == RC_OK;
}

static void
integer_id(void) {
	Ti_t t;
	memset(&t, 0, sizeof(t));
	/* the object V INTEGER (0..5) has the id 3, the DEFAULT */
	t.id = 3;
	t.v.present = Ti__v_PR_INTEGER_0_5_;
	t.v.choice.INTEGER_0_5_ = 4;
	assert(ok(&asn_DEF_Ti, &t) == 0);
	t.v.choice.INTEGER_0_5_ = 6;
	assert(ok(&asn_DEF_Ti, &t) != 0);
	t.v.present = Ti__v_PR_BOOLEAN;
	t.v.choice.BOOLEAN = 1;
	assert(ok(&asn_DEF_Ti, &t) != 0);	/* id 3 selects the INTEGER */
	t.id = 1;
	assert(ok(&asn_DEF_Ti, &t) == 0);
	t.id = 2;				/* in no object */
	assert(ok(&asn_DEF_Ti, &t) != 0);
	fill(&asn_DEF_Ti);
}

static void
string_id(void) {
	Ts_t t;
	memset(&t, 0, sizeof(t));
	assert(OCTET_STRING_fromBuf(&t.id, "ab", 2) == 0);
	t.v.present = Ts__v_PR_NULL;
	assert(ok(&asn_DEF_Ts, &t) == 0);
	t.v.present = Ts__v_PR_BOOLEAN;
	assert(ok(&asn_DEF_Ts, &t) != 0);
	ASN_STRUCT_RESET(asn_DEF_Ts, &t);
	fill(&asn_DEF_Ts);
}

static void
composite_default_id(void) {
	void *st = xer(&asn_DEF_Tp,
	               "<Tp><id><a>3</a></id><v><NULL/></v></Tp>");
	assert(ok(&asn_DEF_Tp, st) == 0);	/* { a 3 } is the DEFAULT */
	ASN_STRUCT_FREE(asn_DEF_Tp, st);
	/* the id { a 3 } selects NULL: a BOOLEAN there is not decoded */
	assert(!xer_ok(&asn_DEF_Tp,
	    "<Tp><id><a>3</a></id><v><BOOLEAN><true/></BOOLEAN></v></Tp>"));
	assert(xer_ok(&asn_DEF_Tp,
	    "<Tp><id><a>1</a></id><v><BOOLEAN><true/></BOOLEAN></v></Tp>"));
	assert(!xer_ok(&asn_DEF_Tp,
	    "<Tp><id><a>3</a><b><false/></b></id><v><BOOLEAN><true/></BOOLEAN></v></Tp>"));
	fill(&asn_DEF_Tp);
}

static void
inline_real_id(void) {
	void *st = xer(&asn_DEF_Tx,
	    "<Tx><id><a>2</a><r>2.5</r></id><v><NULL/></v></Tx>");
	assert(ok(&asn_DEF_Tx, st) == 0);
	ASN_STRUCT_FREE(asn_DEF_Tx, st);
	/* the id { a 2, r 1.5 } is in no object: NULL is not decoded */
	assert(!xer_ok(&asn_DEF_Tx,
	    "<Tx><id><a>2</a><r>1.5</r></id><v><NULL/></v></Tx>"));
	fill(&asn_DEF_Tx);
}

static void
group_id(void) {
	void *st = xer(&asn_DEF_Tg,
	    "<Tg><id><a>1</a><b><true/></b><c>2</c></id>"
	    "<v><BOOLEAN><true/></BOOLEAN></v></Tg>");
	assert(ok(&asn_DEF_Tg, st) == 0);
	ASN_STRUCT_FREE(asn_DEF_Tg, st);
	st = xer(&asn_DEF_Tg,
	    "<Tg><id><a>2</a></id><v><NULL/></v></Tg>");
	assert(ok(&asn_DEF_Tg, st) == 0);
	ASN_STRUCT_FREE(asn_DEF_Tg, st);
	fill(&asn_DEF_Tg);
}

static void
constructed_default(void) {
	/* an empty document is a SEQUENCE with the DEFAULTs of its members */
	Df_t *d = xer(&asn_DEF_Df, "<Df></Df>");
	assert(d->r && d->r->a == 1);
	assert(d->g && d->g->a == 1);
	ASN_STRUCT_FREE(asn_DEF_Df, d);
	fill(&asn_DEF_Df);
}

int
main(void) {
	integer_id();
	string_id();
	composite_default_id();
	inline_real_id();
	group_id();
	constructed_default();
	printf("OK\n");
	return 0;
}
