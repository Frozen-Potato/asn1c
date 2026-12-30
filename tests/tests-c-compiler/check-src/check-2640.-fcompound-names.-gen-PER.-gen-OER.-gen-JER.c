/*
 * The sizes of 2640-size-except-nested-OK.asn1: exactly those which its
 * constraints leave, and random filling makes no other (X.680 50.2 d,
 * 51.5.3).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <To.h>
#include <Tb.h>
#include <Ts.h>
#include <Tl.h>
#include <Ta.h>
#include <Tn.h>

/* check a value of `size` octets, bits, characters or elements */
static int
permits(const asn_TYPE_descriptor_t *td, int size) {
	static char xml[1024];
	const char *name = td->xml_tag;
	void *st = 0;
	asn_dec_rval_t rv;
	int i, n, ok;

	n = sprintf(xml, "<%s>", name);
	for(i = 0; i < size; i++) {
		const char *one = td == &asn_DEF_Tl ? "<BOOLEAN><true/></BOOLEAN>"
			: td == &asn_DEF_Tb ? "1"
			: td == &asn_DEF_Ts ? "a" : "AB";
		n += sprintf(xml + n, "%s", one);
	}
	n += sprintf(xml + n, "</%s>", name);
	rv = xer_decode(0, td, &st, xml, n);
	assert(rv.code == RC_OK);
	ok = asn_check_constraints(td, st, 0, 0) == 0;
	ASN_STRUCT_FREE(*td, st);
	return ok;
}

static void
check(const asn_TYPE_descriptor_t *td, const char *sizes) {
	int size, i;

	for(size = 0; size < 25; size++) {
		int want = strchr(sizes, 'a' + size) != 0;
		if(permits(td, size) != want) {
			fprintf(stderr, "%s: size %d\n", td->name, size);
			assert(0);
		}
	}
	for(i = 0; i < 100; i++) {
		void *st = 0;
		assert(asn_random_fill(td, &st, 64) == 0);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main() {
	/* the size n is written as the letter 'a' + n */
	check(&asn_DEF_To, "f");
	check(&asn_DEF_Tb, "f");
	check(&asn_DEF_Ts, "flmnopqrstu");
	check(&asn_DEF_Tl, "fh");
	check(&asn_DEF_Ta, "de");
	/* 5 and more than 10 */
	check(&asn_DEF_Tn, "flmnopqrstuvwxy");
	return 0;
}
