/*
 * The macro of a value takes no other name away (KNOWN-ISSUES rows 703 and
 * 704): every name below is used in this one file. The headers which have the
 * macros come first: the order in which the clashes did not compile.
 */
#undef NDEBUG
#include <assert.h>
#include <Num.h>
#include <Enu.h>
#include <Oth.h>
#include <Oth-y.h>
#include <Val.h>
#include <Val-x.h>
#include <Mac.h>
#include <Mac-l.h>

/* the same number: the macro keeps its name */
#ifndef	Num_c
#error	"Num_c is not the macro of the value"
#endif
#ifndef	Enu_u
#error	"Enu_u is not the macro of the value"
#endif
#ifdef	Num_a
#error	"Num_a is the named number"
#endif

static int
which(e_Num v) {
	switch(v) {
	case Num_a: return 1;
	case Num_c: return 3;
	}
	return 0;
}

int
main(void) {
	struct Val_x tagged;
	Val_x_t named;

	assert(Num_a == 1);
	assert(Num_a_ == 128);
	assert(Num_c == 3);
	assert(which(Num_a) == 1);
	assert(which(Num_c) == 3);

	assert(Enu_s == 0);
	assert(Enu_s_ == 2);	/* the value s is u */
	assert(Enu_t_ == 1);	/* the enumerator t */
	assert(Enu_t__ == 0);	/* the value t is s */
	assert(Enu_u == 2);

	assert(Oth_y_z == 0);	/* the enumerator of Oth-y */
	assert(Oth_y_z_ == 0);	/* the value of Oth */

	tagged.m = Val_x_;
	named.m = Val_x_t_;
	assert(tagged.m == 1);
	assert(named.m == 2);
	assert(Val_x_free_ == 3);

	assert(Mac_l_m == 4);	/* the value m of Mac-l, the first */
	assert(Mac_l_m_ == 6);

	return 0;
}
