/*
 * With -fno-constraints WITH COMPONENTS and WITH COMPONENT (X.680 51.8) are
 * not checked and the generated code builds. See
 * 431-inner-no-constraints-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SA.h>
#include <LA.h>
#include <H.h>

int
main(void) {
	/* nothing is generated for the constraints: the slots are empty */
	assert(asn_DEF_SA.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_LA.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_H.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_H.elements[0].encoding_constraints.general_constraints == 0);
	assert(asn_DEF_H.elements[1].encoding_constraints.general_constraints == 0);
	assert(asn_DEF_H.elements[1].type->encoding_constraints.general_constraints
	       == 0);
	printf("check-431 done\n");
	return 0;
}
