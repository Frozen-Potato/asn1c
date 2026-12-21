#undef NDEBUG
#include <assert.h>
#include <S2.h>
#include "../check-src/rt-1470.h"

int
main(void) {
	assert(rt_values(&asn_DEF_S2, 300) > 100);
	return 0;
}
