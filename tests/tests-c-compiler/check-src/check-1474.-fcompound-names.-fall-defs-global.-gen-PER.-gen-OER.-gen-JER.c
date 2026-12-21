#undef NDEBUG
#include <assert.h>
#include <T2E.h>
#include <T3E.h>
#include <T4E.h>
#include <T5E.h>
#include <SamE.h>
#include <T2I.h>
#include <T3I.h>
#include <T4I.h>
#include <T5I.h>
#include <SamI.h>
#include <T2B.h>
#include <T3B.h>
#include <T4B.h>
#include <T5B.h>
#include <SamB.h>

#include "../check-src/rt-1470.h"

/* With -fall-defs-global a type written in a class (ENUMERATED, INTEGER with
 * named numbers, BIT STRING with named bits) and reached through a chain of
 * fields has one definition and one name, for the member and the table of
 * the object set, whatever the number of members and types that use it. */
#define T(name) assert(rt_values(&asn_DEF_##name, 300) > 100)

int
main(void) {
	T(T2E); T(T3E); T(T4E); T(T5E); T(SamE);
	T(T2I); T(T3I); T(T4I); T(T5I); T(SamI);
	T(T2B); T(T3B); T(T4B); T(T5B); T(SamB);
	return 0;
}
