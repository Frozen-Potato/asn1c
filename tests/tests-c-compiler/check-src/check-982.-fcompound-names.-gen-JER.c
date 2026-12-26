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
	ALT("1", "<Pair982><p><true/></p><q><false/></q></Pair982>");
	ALT("2", "<Pair982><p>3</p><q>-4</q></Pair982>");
	ALT("3", "<Pair982><p><false/></p><q><true/></q></Pair982>");
	ALT("4", "<Pair982><p>01</p><q>0203</q></Pair982>");
	ALT("5", "<Wrap982><w><p><true/></p><q><true/></q></w></Wrap982>");
	ALT("6", "<Wrap982><w><p>1</p><q>2</q></w></Wrap982>");
	ALT("8", "<Pair982><p><p>5</p><q>6</q></p><q><p>7</p><q>8</q></q></Pair982>");
	check(&asn_DEF_Both982,
		"<Both982><a><id>1</id><val><Pair982><p>9</p><q>10</q></Pair982></val></a></Both982>");
	check(&asn_DEF_Both982,
		"<Both982><a><id>2</id><val><Pair982><p><true/></p><q><false/></q></Pair982></val></a></Both982>");
	return 0;
}
