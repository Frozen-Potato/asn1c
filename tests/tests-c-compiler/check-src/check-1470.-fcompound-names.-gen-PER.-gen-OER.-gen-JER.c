#undef NDEBUG
#include <assert.h>
#include <Top.h>
#include <Chain.h>

#include "../check-src/rt-1470.h"

/* A member typed by CL.&v, whose field is Pair{INTEGER}, has the type of
 * the instance, as the member typed by Pair{INTEGER} itself. */
int
main(void) {
	Top_t t;
	Pair_P0_t *same;
	Pair_P1_t *other;
	asn_int_t n;

	memset(&t, 0, sizeof(t));
	t.v.p = 5;
	t.v.q = 1;
	same = &t.v;
	same = &t.o;
	other = &t.w;
	(void)other;
	t.o = t.v;
	n = same->p;
	assert(n == 5);

	assert(asn_DEF_Top.elements[1].type == asn_DEF_Top.elements[10].type);
	assert(asn_DEF_Top.elements[1].type != asn_DEF_Top.elements[2].type);

	assert(rt_values(&asn_DEF_Top, 200) > 100);
	assert(rt_values(&asn_DEF_Chain, 200) > 100);
	return 0;
}
