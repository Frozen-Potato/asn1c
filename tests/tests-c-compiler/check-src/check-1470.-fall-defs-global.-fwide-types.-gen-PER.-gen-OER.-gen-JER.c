#undef NDEBUG
#include <assert.h>
#include <Top.h>
#include <Chain.h>

#include "../check-src/rt-1470.h"

/* The same with -fall-defs-global and -fwide-types (INTEGER_t members) */
int
main(void) {
	Top_t t;
	Pair_P0_t *same;

	memset(&t, 0, sizeof(t));
	same = &t.v;
	same = &t.o;
	(void)same;
	assert(asn_DEF_Top.elements[1].type == asn_DEF_Top.elements[10].type);
	assert(rt_values(&asn_DEF_Top, 200) > 100);
	assert(rt_values(&asn_DEF_Chain, 200) > 100);
	return 0;
}
