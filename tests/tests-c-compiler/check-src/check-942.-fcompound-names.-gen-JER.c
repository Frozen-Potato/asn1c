#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Int942.h>
#include <Range942.h>
#include <Enum942.h>
#include <Text942.h>
#include <Oct942.h>
#include <Seq942.h>
#include <Far942.h>
#include <Chain942.h>

#include "../check-src/round-trip-940.h"

int
main(void) {
#define FIELD(T, id) check(&asn_DEF_##T, "<" #T "><id>" id "</id>" \
	"<val><BOOLEAN><true/></BOOLEAN></val></" #T ">")
	FIELD(Int942, "5");
	FIELD(Range942, "6");
	FIELD(Enum942, "<blue/>");
	FIELD(Text942, "hi");
	FIELD(Oct942, "AB");
	FIELD(Seq942, "<n>3</n>");
	FIELD(Far942, "8");
	FIELD(Chain942, "9");
	return 0;
}
