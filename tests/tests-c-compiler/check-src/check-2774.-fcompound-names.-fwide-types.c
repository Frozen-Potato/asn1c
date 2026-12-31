/*
 * X.680 50, 51: asn_random_fill() gives INTEGER values which the constraint
 * permits, also where PER does not see the constraint.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <Hole.h>
#include <Outer.h>
#include <NotZero.h>
#include <Wide.h>
#include <Above.h>
#include <Ends.h>
#include <Positive.h>
#include <Top.h>
#include <Bottom.h>
#include <Members.h>
#include <Param.h>

static void
fill(const asn_TYPE_descriptor_t *td) {
	int i, filled = 0;
	for(i = 0; i < 2000; i++) {
		void *st = 0;
		if(asn_random_fill(td, &st, 1000) == 0) {
			filled++;
			if(asn_check_constraints(td, st, 0, 0)) {
				asn_fprint(stderr, td, st);
				assert(!"refused value");
			}
		}
		ASN_STRUCT_FREE(*td, st);
	}
	if(filled < 1900) {
		fprintf(stderr, "%s: %d filled\n", td->name, filled);
		assert(!"not filled");
	}
}

int
main(int ac, char **av) {
	(void)ac;
	(void)av;

	fill(&asn_DEF_Hole);
	fill(&asn_DEF_Outer);
	fill(&asn_DEF_NotZero);
	fill(&asn_DEF_Wide);
	fill(&asn_DEF_Above);
	fill(&asn_DEF_Ends);
	fill(&asn_DEF_Positive);
	fill(&asn_DEF_Top);
	fill(&asn_DEF_Bottom);
	fill(&asn_DEF_Members);
	fill(&asn_DEF_Param);

	return 0;
}
