#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Top941.h>
#include <Nested941.h>
#include <Import941.h>

#include "../check-src/round-trip-940.h"

int
main(void) {
#define PAIR "<p><true/></p><q><false/></q>"
	check(&asn_DEF_Top941, "<Top941><id>1</id><val><Pair941>" PAIR
		"</Pair941></val></Top941>");
	check(&asn_DEF_Top941, "<Top941><id>2</id><val><Pair941>" PAIR
		"</Pair941></val></Top941>");
	check(&asn_DEF_Top941, "<Top941><id>3</id><val><Bound941><x>6</x>"
		"</Bound941></val></Top941>");
	check(&asn_DEF_Nested941, "<Nested941><id>4</id><val><Pair941>"
		"<p>" PAIR "</p><q>" PAIR "</q></Pair941></val></Nested941>");
	check(&asn_DEF_Import941, "<Import941><id>5</id><val><Pair941>" PAIR
		"</Pair941></val></Import941>");
	return 0;
}
