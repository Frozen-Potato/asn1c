/*
 * An object written Module.object is an element of an object set, and a
 * parameterized type specialized in another module finds the objects of its
 * module that its set expression names (see
 * 347-objectset-external-object-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A1.h>
#include <E1.h>
#include <B1.h>
#include <E2.h>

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

#define NUL "<NULL/>"
#define BOO "<BOOLEAN><true/></BOOLEAN>"

/* the ids (bit n set: n is in the table) of a SEQUENCE of an id and its value */
static void
pair_ids(const asn_TYPE_descriptor_t *td, const char *name, unsigned want,
	 unsigned nul) {
	int n;
	for(n = 1; n <= 9; n++) {
		char buf[256];
		int in = (want >> n) & 1, is_nul = (nul >> n) & 1;
		snprintf(buf, sizeof(buf), "<%s><id>%d</id><v>%s</v></%s>", name, n,
			 is_nul ? NUL : BOO, name);
		assert(accepts(td, buf) == in);
		/* the other type of the open type is not the one of the id */
		snprintf(buf, sizeof(buf), "<%s><id>%d</id><v>%s</v></%s>", name, n,
			 is_nul ? BOO : NUL, name);
		assert(!accepts(td, buf));
	}
}

/* the ids of a SEQUENCE of an id alone */
static void
ids(const asn_TYPE_descriptor_t *td, const char *name, unsigned want) {
	int n;
	for(n = 1; n <= 9; n++) {
		char buf[256];
		snprintf(buf, sizeof(buf), "<%s><id>%d</id></%s>", name, n, name);
		assert(accepts(td, buf) == (int)((want >> n) & 1));
	}
}

#define B(n) (1u << (n))

int
main(void) {
	/* K347A.o1 | K347A.S1: 1 (NULL), 2 (BOOLEAN), 3 (NULL) */
	pair_ids(&asn_DEF_A1, "A1", B(1) | B(2) | B(3), B(1) | B(3));
	/* Set | o1 with Set = S1: 1, 2, 3 */
	ids(&asn_DEF_E1, "E1", B(1) | B(2) | B(3));
	/* K347A.o2 | o4 | K347A.S1: 2, 4 (BOOLEAN), 3 (NULL) */
	pair_ids(&asn_DEF_B1, "B1", B(2) | B(3) | B(4), B(3));
	/* the object o1 of K347A, found from K347B, and o4 of K347B */
	ids(&asn_DEF_E2, "E2", B(1) | B(4));
	printf("OK\n");
	return 0;
}
