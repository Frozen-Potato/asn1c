#undef NDEBUG
#include <assert.h>
#include <U.h>
#include <P2.h>
#include <P3.h>

#include "../check-src/rt-1470.h"

/* A cycle of instances of parameterized types across three modules: each of
 * the headers is the first one included in its own file, and the types
 * round-trip through every codec. */
#define T(name) assert(rt_values(&asn_DEF_##name, 300) > 50)

int
main(void) {
	T(U); T(P2_P0); T(P3_P0);
	return 0;
}
