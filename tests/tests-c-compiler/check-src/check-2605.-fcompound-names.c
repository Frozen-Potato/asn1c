/*
 * Inline types with several tags and a permitted alphabet: the types compile
 * and their constraints are checked.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <A.h>
#include <B.h>

/* XER of a value, and whether the constraints hold */
static void
check(const asn_TYPE_descriptor_t *td, const char *xer, int ok) {
	void *v = NULL;
	char err[128];
	size_t errlen = sizeof(err);
	asn_dec_rval_t r;

	r = xer_decode(0, td, &v, xer, strlen(xer));
	assert(r.code == RC_OK);
	assert(!asn_check_constraints(td, v, err, &errlen) == ok);
	ASN_STRUCT_FREE(*td, v);
}

int
main(void) {
	check(&asn_DEF_A, "<A><IA5String>ab</IA5String></A>", 1);
	check(&asn_DEF_A, "<A><IA5String>abcd</IA5String></A>", 0);
	check(&asn_DEF_A, "<A><IA5String>\xc3\xa9</IA5String></A>", 0);
	check(&asn_DEF_B, "<B><a>12</a><b><IA5String>c</IA5String></b></B>", 1);
	check(&asn_DEF_B, "<B><a>1x</a><b/></B>", 0);
	check(&asn_DEF_B, "<B><a>1</a><b><IA5String>dd</IA5String></b></B>", 0);
	return 0;
}
