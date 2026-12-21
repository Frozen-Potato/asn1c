/*
 * Row 543: an instance of a type that only constrains its type parameter
 * (MinMax { Type, INTEGER : low } ::= Type (low..MAX)) is declared, defined
 * and used under one name, also with -fcompound-names.
 */
#undef NDEBUG
#include <assert.h>
#include <ThreePlus.h>
#include <Four.h>
#include <Three2.h>
#include <Named.h>
#include <Wide.h>
#include <Nested.h>
#include <RealMM.h>
#include <Oct.h>
#include <Ia5.h>
#include <Bits.h>
#include <Tagged.h>
#include <Expl.h>
#include <Hold.h>
#include <Many.h>

#include "../check-src/rt-1470.h"

static void
one(asn_TYPE_descriptor_t *td, const char *xml, int ok) {
	void *v = NULL;
	asn_dec_rval_t rv = asn_decode(NULL, ATS_BASIC_XER, td, &v, xml, strlen(xml));
	if(rv.code != RC_OK) fprintf(stderr, "cannot decode: %s\n", xml);
	assert(rv.code == RC_OK);
	assert((asn_check_constraints(td, v, NULL, NULL) == 0) == ok);
	ASN_STRUCT_FREE(*td, v);
}

int
main(void) {
	ThreePlus_t t3;
	Four_t t4;

	memset(&t3, 0, sizeof(t3)); memset(&t4, 0, sizeof(t4));
	one(&asn_DEF_ThreePlus, "<ThreePlus>3</ThreePlus>", 1);
	one(&asn_DEF_ThreePlus, "<ThreePlus>2</ThreePlus>", 0);
	one(&asn_DEF_Four, "<Four>4</Four>", 1);
	one(&asn_DEF_Four, "<Four>3</Four>", 0);
	one(&asn_DEF_Three2, "<Three2>3</Three2>", 1);
	one(&asn_DEF_Named, "<Named>9</Named>", 1);
	one(&asn_DEF_Oct, "<Oct>0102</Oct>", 1);
	one(&asn_DEF_Oct, "<Oct>010203040506</Oct>", 0);
	one(&asn_DEF_Ia5, "<Ia5>abc</Ia5>", 1);

	assert(rt_values(&asn_DEF_ThreePlus, 50) > 10);
	assert(rt_values(&asn_DEF_Four, 50) > 10);
	assert(rt_values(&asn_DEF_Three2, 50) > 10);
	assert(rt_values(&asn_DEF_Wide, 50) > 10);
	assert(rt_values(&asn_DEF_Nested, 50) > 10);
	assert(rt_values(&asn_DEF_RealMM, 200) > 10);	/* REAL random fill ignores the constraint */
	assert(rt_values(&asn_DEF_Oct, 50) > 10);
	assert(rt_values(&asn_DEF_Ia5, 50) > 10);
	assert(rt_values(&asn_DEF_Bits, 50) > 10);
	assert(rt_values(&asn_DEF_Tagged, 50) > 10);
	assert(rt_values(&asn_DEF_Expl, 50) > 10);
	assert(rt_values(&asn_DEF_Hold, 100) > 20);
	assert(rt_values(&asn_DEF_Many, 100) > 20);
	return 0;
}
