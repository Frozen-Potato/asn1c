/*
 * Check functions of types with names of more than a hundred characters, see
 * 2628-value-set-long-name-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>

static void
check(const char *doc, int want) {
	A_t *st = 0;
	asn_dec_rval_t rv = xer_decode(0, &asn_DEF_A, (void **)&st, doc,
				       strlen(doc));
	assert(rv.code == RC_OK);
	assert(!asn_check_constraints(&asn_DEF_A, st, 0, 0) == want);
	ASN_STRUCT_FREE(asn_DEF_A, st);
}

int
main(void) {
	check("<A><v><m>1</m></v></A>", 1);
	check("<A><v><m>3</m></v></A>", 0);
	check("<A><v><m>2</m></v><w><m>1</m></w></A>", 1);
	check("<A><v><m>2</m></v><w><m>3</m></w></A>", 0);
	return 0;
}
