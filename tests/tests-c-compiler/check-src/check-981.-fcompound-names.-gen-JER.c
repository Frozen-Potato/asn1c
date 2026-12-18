#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Int981.h>
#include <Enm981.h>
#include <Chn981.h>
#include <Dir981.h>

#include "../check-src/round-trip-940.h"

int
main(void) {
#define KEY(T, id, v) check(&asn_DEF_##T, "<" #T "><id>" id "</id><val>" v "</val></" #T ">")
	KEY(Int981, "2", "<BOOLEAN><true/></BOOLEAN>");
	KEY(Int981, "1", "<INTEGER>7</INTEGER>");
	KEY(Enm981, "<blue/>", "<BOOLEAN><true/></BOOLEAN>");
	KEY(Enm981, "<green/>", "<INTEGER>7</INTEGER>");
	KEY(Enm981, "<red/>", "<OCTET_STRING>0102</OCTET_STRING>");
	KEY(Chn981, "<green/>", "<BOOLEAN><true/></BOOLEAN>");
	KEY(Dir981, "<two/>", "<BOOLEAN><false/></BOOLEAN>");
	KEY(Dir981, "<one/>", "<INTEGER>7</INTEGER>");
	return 0;
}
