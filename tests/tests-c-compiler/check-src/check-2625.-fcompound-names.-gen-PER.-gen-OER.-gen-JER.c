/*
 * Random filling of components whose field the objects of an extensible set
 * have not all makes values which the checks accept (see
 * 2625-absent-field-filled-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Ty.h>
#include <Va.h>
#include <Vs.h>
#include <Vr.h>
#include <Bo.h>
#include <St.h>
#include <Sz.h>
#include <Oc.h>
#include <En.h>
#include <Li.h>
#include <List.h>
#include <Ch.h>

static const asn_TYPE_descriptor_t *const types[] = {
	&asn_DEF_Ty,
	&asn_DEF_Va,
	&asn_DEF_Vs,
	&asn_DEF_Vr,
	&asn_DEF_Bo,
	&asn_DEF_St,
	&asn_DEF_Sz,
	&asn_DEF_Oc,
	&asn_DEF_En,
	&asn_DEF_Li,
	&asn_DEF_List,
	&asn_DEF_Ch,
};

int
main() {
	size_t i, k;
	for(k = 0; k < sizeof(types) / sizeof(types[0]); k++) {
		for(i = 0; i < 200; i++) {
			void *st = 0;
			char err[200];
			size_t len = sizeof(err);
			assert(!asn_random_fill(types[k], &st, 64));
			if(asn_check_constraints(types[k], st, err, &len)) {
				fprintf(stderr, "%s: %s\n", types[k]->name,
					err);
				abort();
			}
			ASN_STRUCT_FREE(*types[k], st);
		}
	}
	return 0;
}
