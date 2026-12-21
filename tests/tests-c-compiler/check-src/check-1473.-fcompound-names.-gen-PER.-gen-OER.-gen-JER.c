#undef NDEBUG
#include <assert.h>
#include <H.h>
#include <G.h>

#include "../check-src/rt-1470.h"

/* Instance fields with DEFAULT and OPTIONAL, in object sets and tables */
int
main(void) {
	H_t h;
	Pr_P0_t *p;
	Sel_P0_t *s;

	memset(&h, 0, sizeof(h));
	p = &h.v;
	s = &h.s;
	(void)p;
	(void)s;
	assert(rt_values(&asn_DEF_H, 300) > 100);
	assert(rt_values(&asn_DEF_G, 300) > 100);
	return 0;
}
