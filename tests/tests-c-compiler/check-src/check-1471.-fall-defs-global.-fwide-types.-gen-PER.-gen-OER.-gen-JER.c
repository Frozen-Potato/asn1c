#undef NDEBUG
#include <assert.h>
#include <T.h>
#include <U.h>
#include <Rem.h>

#include "../check-src/rt-1470.h"

int
main(void) {
	T_t t;
	Pair_P0_t *same;

	memset(&t, 0, sizeof(t));
	same = &t.id;
	same = &t.pp;
	(void)same;
	assert(rt_values(&asn_DEF_T, 200) > 100);
	assert(rt_values(&asn_DEF_U, 200) > 100);
	assert(rt_values(&asn_DEF_Rem, 200) > 100);
	return 0;
}
