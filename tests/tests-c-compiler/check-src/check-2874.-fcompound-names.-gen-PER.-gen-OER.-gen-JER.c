/*
 * X.682 10.6, 10.19 to 10.21: a further table constraint over an object set
 * with EXTERNAL and CHARACTER STRING values in other columns is checked.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Simple.h>
#include <Related.h>
#include <Extensible.h>
#include <Group.h>
#include <SimpleV.h>
#include <RelatedV.h>
#include <RelatedS.h>
#include <RelatedT.h>
#include <ExtensibleV.h>
#include <GroupV.h>
#include <GroupS.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *jer;
	int valid;
} values[] = {
	{ &asn_DEF_Simple, "{\"id\":1,\"v\":1,\"t\":5}", 1 },
	{ &asn_DEF_Simple, "{\"id\":1,\"v\":2,\"t\":5}", 0 },
	{ &asn_DEF_Simple, "{\"id\":2,\"v\":2,\"t\":true}", 1 },
	{ &asn_DEF_Simple, "{\"id\":2,\"v\":3,\"t\":true}", 0 },
	{ &asn_DEF_Simple, "{\"id\":3,\"v\":3,\"t\":5}", 1 },
	{ &asn_DEF_Simple, "{\"id\":3,\"v\":4,\"t\":5}", 0 },
	{ &asn_DEF_Simple, "{\"id\":4,\"v\":4,\"t\":true}", 1 },
	{ &asn_DEF_Simple, "{\"id\":4,\"v\":5,\"t\":true}", 0 },
	{ &asn_DEF_Simple, "{\"id\":5,\"v\":5,\"t\":5}", 0 },
	{ &asn_DEF_Simple, "{\"id\":6,\"v\":6,\"t\":5}", 1 },
	{ &asn_DEF_Simple, "{\"id\":6,\"v\":7,\"t\":5}", 0 },
	{ &asn_DEF_Simple, "{\"id\":7,\"v\":7,\"t\":true}", 1 },
	{ &asn_DEF_Simple, "{\"id\":7,\"v\":1,\"t\":true}", 0 },
	{ &asn_DEF_Related, "{\"id\":1,\"v\":1,\"s\":1,\"t\":5}", 1 },
	{ &asn_DEF_Related, "{\"id\":1,\"v\":2,\"s\":1,\"t\":5}", 0 },
	{ &asn_DEF_Related, "{\"id\":1,\"v\":1,\"s\":2,\"t\":5}", 1 },
	{ &asn_DEF_Related, "{\"id\":2,\"v\":2,\"s\":2,\"t\":true}", 1 },
	{ &asn_DEF_Related, "{\"id\":2,\"v\":3,\"s\":2,\"t\":true}", 0 },
	{ &asn_DEF_Related, "{\"id\":2,\"v\":2,\"s\":3,\"t\":true}", 0 },
	{ &asn_DEF_Related, "{\"id\":3,\"v\":3,\"s\":3,\"t\":5}", 1 },
	{ &asn_DEF_Related, "{\"id\":3,\"v\":4,\"s\":3,\"t\":5}", 0 },
	{ &asn_DEF_Related, "{\"id\":3,\"v\":3,\"s\":4,\"t\":5}", 1 },
	{ &asn_DEF_Related, "{\"id\":4,\"v\":4,\"s\":4,\"t\":true}", 1 },
	{ &asn_DEF_Related, "{\"id\":4,\"v\":5,\"s\":4,\"t\":true}", 0 },
	{ &asn_DEF_Related, "{\"id\":4,\"v\":4,\"s\":5,\"t\":true}", 0 },
	{ &asn_DEF_Related, "{\"id\":5,\"v\":5,\"s\":5,\"t\":5}", 0 },
	{ &asn_DEF_Related, "{\"id\":6,\"v\":6,\"s\":6,\"t\":5}", 1 },
	{ &asn_DEF_Related, "{\"id\":6,\"v\":7,\"s\":6,\"t\":5}", 0 },
	{ &asn_DEF_Related, "{\"id\":6,\"v\":6,\"s\":7,\"t\":5}", 1 },
	{ &asn_DEF_Related, "{\"id\":7,\"v\":7,\"s\":7,\"t\":true}", 1 },
	{ &asn_DEF_Related, "{\"id\":7,\"v\":1,\"s\":7,\"t\":true}", 0 },
	{ &asn_DEF_Related, "{\"id\":7,\"v\":7,\"s\":1,\"t\":true}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":1,\"v\":1,\"s\":1,\"t\":5}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":1,\"v\":2,\"s\":1,\"t\":5}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":1,\"v\":1,\"s\":2,\"t\":5}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":2,\"v\":2,\"s\":2,\"t\":true}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":2,\"v\":3,\"s\":2,\"t\":true}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":2,\"v\":2,\"s\":3,\"t\":true}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":3,\"v\":3,\"s\":3,\"t\":5}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":3,\"v\":4,\"s\":3,\"t\":5}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":3,\"v\":3,\"s\":4,\"t\":5}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":4,\"v\":4,\"s\":4,\"t\":true}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":4,\"v\":5,\"s\":4,\"t\":true}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":4,\"v\":4,\"s\":5,\"t\":true}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":5,\"v\":5,\"s\":5,\"t\":5}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":5,\"v\":6,\"s\":5,\"t\":5}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":5,\"v\":5,\"s\":6,\"t\":5}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":6,\"v\":6,\"s\":6,\"t\":5}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":6,\"v\":7,\"s\":6,\"t\":5}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":6,\"v\":6,\"s\":7,\"t\":5}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":7,\"v\":7,\"s\":7,\"t\":true}", 1 },
	{ &asn_DEF_Extensible, "{\"id\":7,\"v\":1,\"s\":7,\"t\":true}", 0 },
	{ &asn_DEF_Extensible, "{\"id\":7,\"v\":7,\"s\":1,\"t\":true}", 0 },
	{ &asn_DEF_Group, "{\"g\":7,\"v\":1,\"s\":1,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":7,\"v\":2,\"s\":1,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":7,\"v\":6,\"s\":1,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":7,\"v\":1,\"s\":2,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":7,\"v\":1,\"s\":6,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":7,\"v\":1,\"s\":7,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":7,\"v\":1,\"s\":1,\"t\":true}", 1 },
	{ &asn_DEF_Group, "{\"g\":8,\"v\":3,\"s\":3,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":8,\"v\":2,\"s\":3,\"t\":5}", 0 },
	{ &asn_DEF_Group, "{\"g\":8,\"v\":4,\"s\":3,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":8,\"v\":7,\"s\":3,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":8,\"v\":3,\"s\":2,\"t\":5}", 0 },
	{ &asn_DEF_Group, "{\"g\":8,\"v\":3,\"s\":4,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":8,\"v\":3,\"s\":7,\"t\":5}", 1 },
	{ &asn_DEF_Group, "{\"g\":8,\"v\":3,\"s\":3,\"t\":true}", 1 },
	{ &asn_DEF_Group, "{\"g\":9,\"v\":5,\"s\":5,\"t\":5}", 0 },
	{ &asn_DEF_SimpleV, "{\"id\":1,\"v\":1}", 1 },
	{ &asn_DEF_SimpleV, "{\"id\":1,\"v\":2}", 0 },
	{ &asn_DEF_SimpleV, "{\"id\":2,\"v\":2}", 1 },
	{ &asn_DEF_SimpleV, "{\"id\":2,\"v\":3}", 0 },
	{ &asn_DEF_SimpleV, "{\"id\":3,\"v\":3}", 1 },
	{ &asn_DEF_SimpleV, "{\"id\":3,\"v\":4}", 0 },
	{ &asn_DEF_SimpleV, "{\"id\":4,\"v\":4}", 1 },
	{ &asn_DEF_SimpleV, "{\"id\":4,\"v\":5}", 0 },
	{ &asn_DEF_SimpleV, "{\"id\":5,\"v\":5}", 0 },
	{ &asn_DEF_SimpleV, "{\"id\":6,\"v\":6}", 1 },
	{ &asn_DEF_SimpleV, "{\"id\":6,\"v\":7}", 0 },
	{ &asn_DEF_SimpleV, "{\"id\":7,\"v\":7}", 1 },
	{ &asn_DEF_SimpleV, "{\"id\":7,\"v\":1}", 0 },
	{ &asn_DEF_RelatedV, "{\"id\":1,\"v\":1}", 1 },
	{ &asn_DEF_RelatedV, "{\"id\":1,\"v\":2}", 0 },
	{ &asn_DEF_RelatedV, "{\"id\":2,\"v\":2}", 1 },
	{ &asn_DEF_RelatedV, "{\"id\":2,\"v\":3}", 0 },
	{ &asn_DEF_RelatedV, "{\"id\":3,\"v\":3}", 1 },
	{ &asn_DEF_RelatedV, "{\"id\":3,\"v\":4}", 0 },
	{ &asn_DEF_RelatedV, "{\"id\":4,\"v\":4}", 1 },
	{ &asn_DEF_RelatedV, "{\"id\":4,\"v\":5}", 0 },
	{ &asn_DEF_RelatedV, "{\"id\":5,\"v\":5}", 0 },
	{ &asn_DEF_RelatedV, "{\"id\":6,\"v\":6}", 1 },
	{ &asn_DEF_RelatedV, "{\"id\":6,\"v\":7}", 0 },
	{ &asn_DEF_RelatedV, "{\"id\":7,\"v\":7}", 1 },
	{ &asn_DEF_RelatedV, "{\"id\":7,\"v\":1}", 0 },
	{ &asn_DEF_RelatedS, "{\"id\":1,\"s\":1}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":1,\"s\":2}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":2,\"s\":2}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":2,\"s\":3}", 0 },
	{ &asn_DEF_RelatedS, "{\"id\":3,\"s\":3}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":3,\"s\":4}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":4,\"s\":4}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":4,\"s\":5}", 0 },
	{ &asn_DEF_RelatedS, "{\"id\":5,\"s\":5}", 0 },
	{ &asn_DEF_RelatedS, "{\"id\":6,\"s\":6}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":6,\"s\":7}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":7,\"s\":7}", 1 },
	{ &asn_DEF_RelatedS, "{\"id\":7,\"s\":1}", 0 },
	{ &asn_DEF_RelatedT, "{\"id\":1,\"t\":5}", 1 },
	{ &asn_DEF_RelatedT, "{\"id\":2,\"t\":true}", 1 },
	{ &asn_DEF_RelatedT, "{\"id\":3,\"t\":5}", 1 },
	{ &asn_DEF_RelatedT, "{\"id\":4,\"t\":true}", 1 },
	{ &asn_DEF_RelatedT, "{\"id\":5,\"t\":5}", 0 },
	{ &asn_DEF_RelatedT, "{\"id\":6,\"t\":5}", 1 },
	{ &asn_DEF_RelatedT, "{\"id\":7,\"t\":true}", 1 },
	{ &asn_DEF_ExtensibleV, "{\"id\":1,\"v\":1}", 1 },
	{ &asn_DEF_ExtensibleV, "{\"id\":1,\"v\":2}", 0 },
	{ &asn_DEF_ExtensibleV, "{\"id\":2,\"v\":2}", 1 },
	{ &asn_DEF_ExtensibleV, "{\"id\":2,\"v\":3}", 0 },
	{ &asn_DEF_ExtensibleV, "{\"id\":3,\"v\":3}", 1 },
	{ &asn_DEF_ExtensibleV, "{\"id\":3,\"v\":4}", 0 },
	{ &asn_DEF_ExtensibleV, "{\"id\":4,\"v\":4}", 1 },
	{ &asn_DEF_ExtensibleV, "{\"id\":4,\"v\":5}", 0 },
	{ &asn_DEF_ExtensibleV, "{\"id\":5,\"v\":5}", 1 },
	{ &asn_DEF_ExtensibleV, "{\"id\":5,\"v\":6}", 0 },
	{ &asn_DEF_ExtensibleV, "{\"id\":6,\"v\":6}", 1 },
	{ &asn_DEF_ExtensibleV, "{\"id\":6,\"v\":7}", 0 },
	{ &asn_DEF_ExtensibleV, "{\"id\":7,\"v\":7}", 1 },
	{ &asn_DEF_ExtensibleV, "{\"id\":7,\"v\":1}", 0 },
	{ &asn_DEF_GroupV, "{\"g\":7,\"v\":1}", 1 },
	{ &asn_DEF_GroupV, "{\"g\":7,\"v\":2}", 1 },
	{ &asn_DEF_GroupV, "{\"g\":7,\"v\":6}", 1 },
	{ &asn_DEF_GroupV, "{\"g\":8,\"v\":3}", 1 },
	{ &asn_DEF_GroupV, "{\"g\":8,\"v\":2}", 0 },
	{ &asn_DEF_GroupV, "{\"g\":8,\"v\":4}", 1 },
	{ &asn_DEF_GroupV, "{\"g\":8,\"v\":7}", 1 },
	{ &asn_DEF_GroupV, "{\"g\":9,\"v\":5}", 0 },
	{ &asn_DEF_GroupS, "{\"g\":7,\"s\":1}", 1 },
	{ &asn_DEF_GroupS, "{\"g\":7,\"s\":2}", 1 },
	{ &asn_DEF_GroupS, "{\"g\":7,\"s\":6}", 1 },
	{ &asn_DEF_GroupS, "{\"g\":7,\"s\":7}", 1 },
	{ &asn_DEF_GroupS, "{\"g\":8,\"s\":3}", 1 },
	{ &asn_DEF_GroupS, "{\"g\":8,\"s\":2}", 0 },
	{ &asn_DEF_GroupS, "{\"g\":8,\"s\":4}", 1 },
	{ &asn_DEF_GroupS, "{\"g\":8,\"s\":7}", 1 },
	{ &asn_DEF_GroupS, "{\"g\":9,\"s\":5}", 0 },
};

int
main(void) {
	size_t i;
	int failed = 0;

	for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
		const asn_TYPE_descriptor_t *td = values[i].td;
		void *st = 0;
		char err[256];
		size_t len = sizeof(err);
		asn_dec_rval_t rv = asn_decode(0, ATS_JER, td, &st,
			values[i].jer, strlen(values[i].jer));
		int valid = rv.code == RC_OK
			    && !asn_check_constraints(td, st, err, &len);
		if(valid != values[i].valid) {
			fprintf(stderr, "%s %s: %s\n", td->name, values[i].jer,
				valid ? "accepted" : "refused");
			failed = 1;
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(!failed);
	return 0;
}
