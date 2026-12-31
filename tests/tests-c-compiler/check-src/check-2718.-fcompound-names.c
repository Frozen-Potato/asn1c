/*
 * The enumerators, named numbers and named bits in the settings of a
 * parameterized object or object set have the numbers of the types of the
 * class's module where another module uses it
 * (2718-imported-enum-settings-OK.asn1, X.680 20.3, 20.11).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <PDU.h>

/* Whether the XER text is read and passes the constraints */
static int
passes(const char *xml) {
	PDU_t *st = 0;
	asn_dec_rval_t dr = xer_decode(0, &asn_DEF_PDU, (void **)&st,
				xml, strlen(xml));
	int ok = dr.code == RC_OK
		&& asn_check_constraints(&asn_DEF_PDU, st, 0, 0) == 0;
	ASN_STRUCT_FREE(asn_DEF_PDU, st);
	return ok;
}

#define V(x)	"<PDU>" x "</PDU>"

int
main() {
	assert(passes(V("<a>1</a><e><red/></e><i><high/></i><t><off/></t>"
		"<n>55</n><b>00001</b><d><red/></d>")));
	assert(!passes(V("<a>1</a><e><green/></e>")));
	assert(!passes(V("<a>1</a><i><low/></i>")));
	assert(!passes(V("<a>1</a><t><on/></t>")));
	assert(!passes(V("<a>1</a><n>1</n>")));
	assert(!passes(V("<a>1</a><b>01</b>")));
	assert(!passes(V("<a>1</a><d><green/></d>")));
	assert(passes(V("<a>2</a><e><red/></e><i><low/></i><t><on/></t>"
		"<n>66</n><b>01</b>")));
	assert(!passes(V("<a>2</a><n>55</n>")));
	assert(passes(V("<a>3</a><e><blue/></e><n>17</n>")));
	assert(!passes(V("<a>3</a><e><green/></e>")));
	printf("Finished 2718\n");
	return 0;
}
