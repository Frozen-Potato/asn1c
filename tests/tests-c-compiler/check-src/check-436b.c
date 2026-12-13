/*
 * A base 2 bound in a type held as a native double: when the double next to
 * the bound is not the bound (2^53 + 1 is not a double), the doubles on each
 * side are told apart exactly; a single value that no double is has no
 * value. See 436b-real-base2-bound-native-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Lo.h>
#include <Lo2.h>
#include <Hi.h>
#include <Hi2.h>
#include <One.h>
#include <Two.h>

#define	P53	9007199254740992.0	/* 2^53 */

#define	OK(td, v)	({ double d_ = (v); asn_check_constraints(&asn_DEF_##td, &d_, 0, 0) == 0; })

int
main(void) {
	/* 2^53 + 1: the doubles 2^53 and 2^53 + 2 lie on each side */
	assert(!OK(Lo, P53));
	assert(OK(Lo, P53 + 2.0));
	assert(!OK(Lo2, P53));
	assert(OK(Lo2, P53 + 2.0));
	assert(OK(Hi, P53));
	assert(!OK(Hi, P53 + 2.0));
	assert(OK(Hi2, P53));
	assert(!OK(Hi2, P53 + 2.0));
	assert(!OK(One, P53));
	assert(!OK(One, P53 + 2.0));
	assert(OK(Two, 32.0));
	assert(!OK(Two, 33.0));
	return 0;
}
