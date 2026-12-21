#undef NDEBUG
#include <assert.h>
#include <T.h>
#include <U.h>
#include <Rem.h>

#include "../check-src/rt-1470.h"

/* Fields typed by an instance (also in the table constrained member, the
 * list element, a class of another module and a chain of fields) have the
 * type of the instance, as the ordinary member. */
int
main(void) {
	T_t t;
	U_t u;
	Pair_P0_t *same;
	Q_P0_t *q;
	Rem_t rem;

	memset(&t, 0, sizeof(t));
	memset(&u, 0, sizeof(u));
	memset(&rem, 0, sizeof(rem));
	same = &t.id;
	same = &t.pp;
	same = &u.a;
	same = &u.b;
	same = &t.pp;
	q = &t.b;
	q = rem.z;
	(void)same;
	(void)q;

	assert(rt_values(&asn_DEF_T, 200) > 100);
	assert(rt_values(&asn_DEF_U, 200) > 100);
	assert(rt_values(&asn_DEF_Rem, 200) > 100);
	return 0;
}
