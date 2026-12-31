#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Top982.h>
#include <Both982.h>

#include "../check-src/round-trip-940.h"

int
main(void) {
/* The element is named after the type (X.681 14.12), whatever the actual
 * parameters: not after the name made unique for C */
#define ALT(id, v) check(&asn_DEF_Top982, "<Top982><id>" id "</id><val>" v "</val></Top982>")
	ALT("1", "<SEQUENCE><p><true/></p><q><false/></q></SEQUENCE>");
	ALT("2", "<SEQUENCE><p>3</p><q>-4</q></SEQUENCE>");
	ALT("3", "<SEQUENCE><p><false/></p><q><true/></q></SEQUENCE>");
	ALT("4", "<SEQUENCE><p>01</p><q>0203</q></SEQUENCE>");
	ALT("5", "<SEQUENCE><w><p><true/></p><q><true/></q></w></SEQUENCE>");
	ALT("6", "<SEQUENCE><w><p>1</p><q>2</q></w></SEQUENCE>");
	ALT("8", "<SEQUENCE><p><p>5</p><q>6</q></p><q><p>7</p><q>8</q></q></SEQUENCE>");
	check(&asn_DEF_Both982,
		"<Both982><a><id>1</id><val><SEQUENCE><p>9</p><q>10</q></SEQUENCE></val></a></Both982>");
	check(&asn_DEF_Both982,
		"<Both982><a><id>2</id><val><SEQUENCE><p><true/></p><q><false/></q></SEQUENCE></val></a></Both982>");
	return 0;
}
