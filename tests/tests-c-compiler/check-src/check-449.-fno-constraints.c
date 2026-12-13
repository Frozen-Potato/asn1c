/*
 * With -fno-constraints the inner constraints of X.680 51.8 (unions, EXCEPT,
 * nested, DEFAULT components) are not generated and random filling does not
 * redraw. See 449-inner-phase3-no-constraints-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <U.h>
#include <X.h>
#include <D.h>
#include <Nest.h>
#include <L.h>
#include <H.h>

int
main(void) {
	void *p = NULL;

	assert(asn_DEF_U.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_X.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_D.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_Nest.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_L.encoding_constraints.general_constraints == 0);
	assert(asn_DEF_H.elements[0].encoding_constraints.general_constraints == 0);
	assert(asn_DEF_U.encoding_constraints.inner_constraints == 0);
	assert(asn_DEF_X.encoding_constraints.inner_constraints == 0);
	assert(asn_DEF_D.encoding_constraints.inner_constraints == 0);
	assert(asn_DEF_Nest.encoding_constraints.inner_constraints == 0);
	assert(asn_DEF_L.encoding_constraints.inner_constraints == 0);
	assert(asn_DEF_H.elements[0].encoding_constraints.inner_constraints == 0);

	/* a value is filled whatever it is */
	assert(asn_random_fill(&asn_DEF_U, &p, 100) == 0);
	ASN_STRUCT_FREE(asn_DEF_U, p);
	printf("check-449 done\n");
	return 0;
}
