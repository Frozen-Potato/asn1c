/*
 * Plus zero and minus zero of a REAL member of an identifier value are two
 * values (X.680 21.3 NOTE): the table selects the open type by the member as
 * it does for a REAL id (see 337-table-composite-id-real-zero-OK.asn1). The
 * REAL held as REAL_t (-fwide-types).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <TR.h>
#include <TC.h>
#include <TS.h>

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
#define INT "<INTEGER>4</INTEGER>"

static void
seq(void) {
	const asn_TYPE_descriptor_t *td = &asn_DEF_TR;
	assert(accepts(td, "<TR><id><a>1</a><r>0</r></id><v>" BOO "</v></TR>"));
	assert(!accepts(td, "<TR><id><a>1</a><r>0</r></id><v>" NUL "</v></TR>"));
	assert(accepts(td, "<TR><id><a>1</a><r>-0</r></id><v>" NUL "</v></TR>"));
	assert(!accepts(td, "<TR><id><a>1</a><r>-0</r></id><v>" BOO "</v></TR>"));
	assert(accepts(td, "<TR><id><a>1</a><r>1.5</r></id><v>" INT "</v></TR>"));
	assert(!accepts(td, "<TR><id><a>1</a><r>1.5</r></id><v>" BOO "</v></TR>"));
	assert(!accepts(td, "<TR><id><a>2</a><r>0</r></id><v>" BOO "</v></TR>"));
}

static void
choice(void) {
	const asn_TYPE_descriptor_t *td = &asn_DEF_TC;
	assert(accepts(td, "<TC><id><r>0</r></id><v>" BOO "</v></TC>"));
	assert(!accepts(td, "<TC><id><r>0</r></id><v>" NUL "</v></TC>"));
	assert(accepts(td, "<TC><id><r>-0</r></id><v>" NUL "</v></TC>"));
	assert(!accepts(td, "<TC><id><r>-0</r></id><v>" BOO "</v></TC>"));
	assert(accepts(td, "<TC><id><n>0</n></id><v>" INT "</v></TC>"));
}

static void
list(void) {
	const asn_TYPE_descriptor_t *td = &asn_DEF_TS;
#define L(a, b) "<id><REAL>" a "</REAL><REAL>" b "</REAL></id>"
	assert(accepts(td, "<TS>" L("0", "2") "<v>" BOO "</v></TS>"));
	assert(!accepts(td, "<TS>" L("0", "2") "<v>" NUL "</v></TS>"));
	assert(accepts(td, "<TS>" L("-0", "2") "<v>" NUL "</v></TS>"));
	assert(!accepts(td, "<TS>" L("-0", "2") "<v>" BOO "</v></TS>"));
	assert(accepts(td, "<TS>" L("0", "-0") "<v>" INT "</v></TS>"));
	assert(!accepts(td, "<TS>" L("0", "0") "<v>" INT "</v></TS>"));
#undef L
}

int
main(void) {
	seq();
	choice();
	list();
	printf("OK\n");
	return 0;
}
