/*
 * Enumerators as actual parameters of parameterized value sets
 * (2661-enumerator-value-set-OK.asn1, X.683 8.12, 9.8).
 */
#undef	NDEBUG
#include <assert.h>

#include <Plain.h>
#include <Named.h>
#include <Referred.h>
#include <Nested.h>
#include <Union.h>
#include <Itself.h>

static void
check(const asn_TYPE_descriptor_t *td, unsigned permitted) {
	asn_int_t n;	/* not a long: 32 bits on Windows */
	for(n = 0; n < 3; n++) {
		const void *st;
		st = &n;	/* the ENUMERATED types are native */
		assert((asn_check_constraints(td, st, 0, 0) == 0)
		       == ((permitted >> n) & 1));
	}
}

int
main() {
	check(&asn_DEF_Plain, 2);
	check(&asn_DEF_Named, 1);
	check(&asn_DEF_Referred, 2);
	check(&asn_DEF_Nested, 2);
	check(&asn_DEF_Union, 6);
	check(&asn_DEF_Itself, 2);
	return 0;
}
