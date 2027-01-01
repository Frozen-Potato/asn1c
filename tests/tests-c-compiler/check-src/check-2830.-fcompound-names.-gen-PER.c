/*
 * DEFAULT "Type : Value" of types whose header is not named as their
 * descriptor is (TIME_type.h, RELATIVE-OID.h): the code must compile.
 */
#undef	NDEBUG
#include <stdio.h>
#include <assert.h>

#include <U.h>

int
main(void) {
	assert(asn_DEF_U.elements_count > 0);
	return 0;
}
