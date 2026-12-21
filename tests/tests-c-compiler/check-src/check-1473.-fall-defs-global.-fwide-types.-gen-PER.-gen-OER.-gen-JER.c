#undef NDEBUG
#include <assert.h>
#include <H.h>
#include <G.h>

#include "../check-src/rt-1470.h"

int
main(void) {
	assert(rt_values(&asn_DEF_H, 300) > 100);
	assert(rt_values(&asn_DEF_G, 300) > 100);
	return 0;
}
