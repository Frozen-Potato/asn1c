/*
 * The objects and object sets which the body of a parameterized object set
 * names are those of its module, also where the using module has others of
 * those names (2716-imported-body-object-OK.asn1, X.680 14.4).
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

int
main() {
	assert(passes("<PDU><a>1</a><v><INTEGER>3</INTEGER></v></PDU>"));
	assert(passes("<PDU><a>7</a><v><BOOLEAN><true/></BOOLEAN></v></PDU>"));
	assert(passes("<PDU><a>8</a><v><NULL></NULL></v></PDU>"));
	assert(!passes("<PDU><a>5</a><v><BOOLEAN><true/></BOOLEAN></v></PDU>"));
	assert(!passes("<PDU><a>6</a><v><BOOLEAN><true/></BOOLEAN></v></PDU>"));
	printf("Finished 2716\n");
	return 0;
}
