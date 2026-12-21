#undef NDEBUG
#include <assert.h>
#include <S8.h>
#include "../check-src/rt-1470.h"

int
main(void) {
	assert(rt_values(&asn_DEF_S8, 300) > 100);
	return 0;
}
