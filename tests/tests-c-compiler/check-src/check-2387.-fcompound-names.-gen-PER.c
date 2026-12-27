/*
 * The values taken from objects which are instances of a parameterized
 * object. See 2387-instances-in-object-texts-OK.asn1.
 */
#undef	NDEBUG
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <A2.h>
#include <B.h>
#include <B2.h>
#include <D.h>

static int
valid(const asn_TYPE_descriptor_t *td, asn_int_t value) {
	return asn_check_constraints(td, &value, 0, 0) == 0;
}

int
main(void) {
	assert(valid(&asn_DEF_A, 1) && valid(&asn_DEF_A, 5));
	assert(!valid(&asn_DEF_A, 9) && !valid(&asn_DEF_A, 100));
	assert(valid(&asn_DEF_A2, 1) && valid(&asn_DEF_A2, 5));
	assert(valid(&asn_DEF_B, 2) && valid(&asn_DEF_B, 9));
	assert(!valid(&asn_DEF_B, 4));
	assert(valid(&asn_DEF_B2, 3) && valid(&asn_DEF_B2, 100));
	assert(!valid(&asn_DEF_B2, 9));

	/* "c [0]" is explicit, as written in the module of po */
	assert(asn_DEF_D.elements[0].tag_mode == +1);

	return 0;
}
