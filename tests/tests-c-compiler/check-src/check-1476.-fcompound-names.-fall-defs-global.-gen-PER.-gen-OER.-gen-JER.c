#undef NDEBUG
#include <assert.h>
#include <M1476B_Ta.h>
#include <M1476C_Ta.h>

#include "../check-src/rt-1470.h"

/* The class, its chain and the set are in one module, the two users (of one
 * type name) in two others: one definition of the written type, the same
 * names in every file. */
int
main(void) {
	assert(rt_values(&asn_DEF_M1476B_Ta, 300) > 100);
	assert(rt_values(&asn_DEF_M1476C_Ta, 300) > 100);
	return 0;
}
