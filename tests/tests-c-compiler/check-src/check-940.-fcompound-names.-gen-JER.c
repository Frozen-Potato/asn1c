#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Top940.h>
#include <Set940.h>
#include <Choice940.h>
#include <Deep940.h>
#include <Exp940.h>
#include <Imp940.h>

#include "../check-src/round-trip-940.h"

/* Check both the outer instance and the one created while fixing
 * its wrapper. An untagged pair would round-trip with the wrong tags. */
static void
check_tags(const asn_TYPE_descriptor_t *td, int wrappers) {
	int i;
	for(i = 0; i < 2; i++) {
		assert(td->elements[0].tag == (ASN_TAG_CLASS_CONTEXT | (0 << 2)));
		assert(td->elements[1].tag == (ASN_TAG_CLASS_CONTEXT | (1 << 2)));
		if(i == 0) {
			td = td->elements[1].type;
			while(wrappers > 0) {
				td = td->elements[0].type;
				wrappers--;
			}
		}
	}
}

int
main(void) {
	check_tags(&asn_DEF_Top940, 1);
	check_tags(&asn_DEF_Set940, 1);
	check_tags(&asn_DEF_Choice940, 1);
	check_tags(&asn_DEF_Deep940, 2);
	check_tags(&asn_DEF_Exp940, 1);
	check_tags(&asn_DEF_Imp940, 1);
	check(&asn_DEF_Top940, "<Top940><q><w><q>7</q></w></q></Top940>");
	check(&asn_DEF_Set940, "<Set940><q><w><q>8</q></w></q></Set940>");
	check(&asn_DEF_Choice940,
		"<Choice940><p><w><q>9</q></w></p></Choice940>");
	check(&asn_DEF_Deep940,
		"<Deep940><q><x><w><q>2</q><r><true/></r></w></x>"
		"</q><r><true/></r></Deep940>");
	check(&asn_DEF_Exp940,
		"<Exp940><q><w><q><true/></q></w></q></Exp940>");
	check(&asn_DEF_Imp940, "<Imp940><q><w><q></q></w></q></Imp940>");
	return 0;
}
