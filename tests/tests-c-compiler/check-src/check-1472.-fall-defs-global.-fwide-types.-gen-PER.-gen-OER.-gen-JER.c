#undef NDEBUG
#include <assert.h>
#include <Use.h>

#include "../check-src/rt-1470.h"

int
main(void) {
	assert(rt_values(&asn_DEF_Use, 300) > 100);
	return 0;
}
