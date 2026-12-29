/*
 * asn_random_fill() gives values which pass the check, for single values
 * beside ranges and beside inner subtyping.
 */
#undef	NDEBUG
#include <stdio.h>
#include <assert.h>

#include <Beside.h>
#include <First.h>
#include <Several.h>
#include <Open.h>
#include <Unbounded.h>
#include <Both.h>
#include <Far.h>
#include <Members.h>
#include <Inner.h>

int
main() {
	const asn_TYPE_descriptor_t *types[] = {
		&asn_DEF_Beside, &asn_DEF_First, &asn_DEF_Several,
		&asn_DEF_Open, &asn_DEF_Unbounded, &asn_DEF_Both,
		&asn_DEF_Far, &asn_DEF_Members, &asn_DEF_Inner};
	size_t i;
	int k;

	for(i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
		for(k = 0; k < 200; k++) {
			void *value = 0;
			char err[200];
			size_t len = sizeof(err);
			assert(asn_random_fill(types[i], &value, 64) == 0);
			assert(value);
			assert(asn_check_constraints(types[i], value, err, &len)
			       == 0);
			ASN_STRUCT_FREE(*types[i], value);
		}
	}

	return 0;
}
