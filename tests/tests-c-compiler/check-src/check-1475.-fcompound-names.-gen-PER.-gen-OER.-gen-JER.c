#undef NDEBUG
#include <assert.h>
#include <T2S.h>
#include <T3S.h>
#include <T4S.h>
#include <T5S.h>
#include <SamS.h>
#include <T2C.h>
#include <T3C.h>
#include <T4C.h>
#include <T5C.h>
#include <SamC.h>

#include "../check-src/rt-1470.h"

/* A SEQUENCE or CHOICE written in a class, reached through a chain of
 * fields, used by two members of one type and by the table of its set */
#define T(name) assert(rt_values(&asn_DEF_##name, 300) > 100)

int
main(void) {
	T(T2S); T(T3S); T(T4S); T(T5S); T(SamS);
	T(T2C); T(T3C); T(T4C); T(T5C); T(SamC);
	return 0;
}
