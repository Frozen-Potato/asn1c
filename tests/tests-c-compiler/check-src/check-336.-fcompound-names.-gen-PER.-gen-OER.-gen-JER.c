/*
 * An actual parameter written inline is the table constraint of a
 * parameterized type when it is the parameter alone, and a type specialized
 * in another module than its own gets the set of its set expression (see
 * 336-param-object-inline-and-cross-module-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <PlA.h>
#include <PlB.h>
#include <PlC.h>
#include <ExA.h>
#include <ExB.h>
#include <UnA.h>
#include <PlX.h>
#include <PlY.h>
#include <ExX.h>
#include <ExY.h>
#include <UnX.h>

/* the XER document decodes and satisfies its constraints */
static int
accepts(const asn_TYPE_descriptor_t *td, const char *doc) {
	void *st = 0;
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	asn_dec_rval_t rv = xer_decode(0, td, &st, doc, strlen(doc));
	int ok = rv.code == RC_OK
		 && asn_check_constraints(td, st, errbuf, &errlen) == 0;
	ASN_STRUCT_FREE(*td, st);
	return ok;
}

static char *
doc_pl(const char *name, int id, const char *v) {
	static char buf[256];
	snprintf(buf, sizeof(buf), "<%s><id>%d</id><v>%s</v></%s>", name, id, v,
		 name);
	return buf;
}

static char *
doc_ex(const char *name, int id) {
	static char buf[256];
	snprintf(buf, sizeof(buf), "<%s><id>%d</id></%s>", name, id, name);
	return buf;
}

#define NUL "<NULL/>"
#define BOO "<BOOLEAN><true/></BOOLEAN>"

/* the ids (bit n set: n is in the table) of a SEQUENCE of an id alone */
static void
ex_ids(const asn_TYPE_descriptor_t *td, const char *name, unsigned want) {
	int n;
	for(n = 1; n <= 9; n++)
		assert(accepts(td, doc_ex(name, n)) == (int)((want >> n) & 1));
}

/* the same, and the open type of the id: NULL for the ids in `nul` */
static void
pl_ids(const asn_TYPE_descriptor_t *td, const char *name, unsigned want,
       unsigned nul) {
	int n;
	for(n = 1; n <= 9; n++) {
		int in = (want >> n) & 1, is_nul = (nul >> n) & 1;
		assert(accepts(td, doc_pl(name, n, is_nul ? NUL : BOO)) == in);
		/* the other type of the open type is not the one of the id */
		assert(!accepts(td, doc_pl(name, n, is_nul ? BOO : NUL)));
	}
}

#define B(n) (1u << (n))

int
main(void) {
	/* the parameter alone, objects written inline */
	pl_ids(&asn_DEF_PlA, "PlA", B(5) | B(6), B(5));
	/* a named set and an object written inline */
	pl_ids(&asn_DEF_PlB, "PlB", B(1) | B(2) | B(7), B(2));
	/* extensible: the ids of the root */
	assert(accepts(&asn_DEF_PlC, doc_pl("PlC", 5, NUL)));
	assert(accepts(&asn_DEF_PlC, doc_pl("PlC", 6, BOO)));
	assert(!accepts(&asn_DEF_PlC, doc_pl("PlC", 5, BOO)));
	/* a set expression: Set EXCEPT S1, Set | S1 | S9 (S1 = { 2, 4 }) */
	ex_ids(&asn_DEF_ExA, "ExA", B(3));
	ex_ids(&asn_DEF_ExB, "ExB", B(1));
	ex_ids(&asn_DEF_UnA, "UnA", B(1) | B(2) | B(4) | B(9));
	/* the same types used from another module */
	pl_ids(&asn_DEF_PlX, "PlX", B(5) | B(6), B(5));
	pl_ids(&asn_DEF_PlY, "PlY", B(1) | B(2) | B(3) | B(7), B(2) | B(3));
	ex_ids(&asn_DEF_ExX, "ExX", B(1) | B(3));
	ex_ids(&asn_DEF_ExY, "ExY", B(8));
	ex_ids(&asn_DEF_UnX, "UnX", B(1) | B(2) | B(3) | B(4) | B(9));
	printf("OK\n");
	return 0;
}
