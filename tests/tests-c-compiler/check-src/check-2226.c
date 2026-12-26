#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Named.h>
#include <Unsigned.h>
#include <Longer.h>
#include <Short.h>

int
main(void) {
	int64_t i = Named_above;
	uint64_t u = Unsigned_top;

	assert(i == 6000000000LL);
	assert(Named_below == -6000000000LL);
	assert(Named_small == 7);
	assert(u == 18446744073709551615ULL);
	assert(!strcmp(Longer_most, "99999999999999999999"));
	assert(!strcmp(Longer_least, "-99999999999999999999"));
	assert(Short_ten == 10);

	return 0;
}
