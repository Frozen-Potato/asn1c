#undef NDEBUG
#include <assert.h>
#include <U1.h>
#include <U2.h>
#include <U3.h>
#include <U4.h>
#include <U5.h>
#include <V4.h>
#include <T1.h>

#include "../check-src/rt-1470.h"

/* Instances of parameterized types that use each other around a cycle of
 * files compile in any order of the headers (each type is included first by
 * its own file here) and every type round-trips through every codec. */
#define T(name) assert(rt_values(&asn_DEF_##name, 300) > 50)

int
main(void) {
	T(U1); T(U2); T(U3); T(U4); T(U5); T(V4); T(T1);
	return 0;
}
