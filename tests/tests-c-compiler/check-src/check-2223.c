/*
 * asn_constant.h before every other header, and again after them
 * (KNOWN-ISSUES rows 793, 794).
 */
#undef NDEBUG
#include <asn_constant.h>
#include <Consts.h>
#include <asn_constant.h>
#include <errno.h>
#include <stdio.h>
#include <assert.h>

/* a parameter of the name of a constant */
static int
twice(int n) {
	return 2 * n;
}

int
main(void) {
	Consts_t c;

	c.m = m;	/* a member keeps its name */
	c.other = maxThings;
	assert(c.m == 5);
	assert(c.other == 10);
	assert(size == 9);
	assert(n == -2147483647 - 1);
	assert(i == 5000000000LL);
	assert(twice(1) == 2);
	assert(int_ == 7);
	assert(errno_ == 3);
	assert(stdin_ == 4);
	assert(new_ == 6);
	assert(ber_decode_ == 8);

	errno = 0;
	assert(stdin != NULL);

	return 0;
}
