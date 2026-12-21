#undef NDEBUG
#include <assert.h>
#include <T2.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <T10.h>
#include <T11.h>
#include <T12.h>

#include "../check-src/rt-1470.h"

/* With -fall-defs-global a type written in a class and used as a member of
 * one type and as the element of a list in another has one definition of
 * each descriptor in the whole tree (the link of this test would fail with a
 * multiple definition), and every type round-trips through every codec. */
#define T(name) assert(rt_values(&asn_DEF_##name, 300) > 100)

int
main(void) {
	T(T2); T(T5); T(T6); T(T7); T(T8); T(T9); T(T10); T(T11); T(T12);
	return 0;
}
