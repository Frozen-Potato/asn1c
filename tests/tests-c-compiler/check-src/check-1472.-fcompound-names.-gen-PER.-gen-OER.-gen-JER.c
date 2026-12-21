#undef NDEBUG
#include <assert.h>
#include <Use.h>

#include "../check-src/rt-1470.h"

/* The class and the template are in another module than the user, and the
 * actual parameters are types of the class module. */
int
main(void) {
	Use_t u;
	Pair_P0_t *a;
	Pair_P1_t *b;

	memset(&u, 0, sizeof(u));
	a = &u.a;
	b = &u.b;
	(void)a;
	(void)b;
	assert(rt_values(&asn_DEF_Use, 300) > 100);
	return 0;
}
