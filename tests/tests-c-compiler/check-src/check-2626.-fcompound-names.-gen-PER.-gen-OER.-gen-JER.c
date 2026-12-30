/*
 * The values of a value set field are checked for the selected rows alone
 * (see 2626-selected-value-sets-OK.asn1, X.682 10.19, 10.20).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <OneStrInt.h>
#include <TwoOidStr.h>
#include <Rel2EnuOct.h>
#include <OneOctInt.h>
#include <TwoBooStr.h>
#include <Rel2StrStr.h>
#include <TwoIntOid.h>
#include <Rel2IntSeq.h>
#include <OneIntLst.h>
#include <TwoIntRea.h>
#include <Rel2StrSeq.h>
#include <TwoOidLst.h>

static void
check(const asn_TYPE_descriptor_t *td, const char *xer, int want) {
	void *st = 0;
	char doc[300];
	asn_dec_rval_t rv;
	snprintf(doc, sizeof(doc), "<%s>%s</%s>", td->xml_tag, xer,
		 td->xml_tag);
	rv = xer_decode(0, td, &st, doc, strlen(doc));
	assert(rv.code == RC_OK);
	if(!asn_check_constraints(td, st, 0, 0) != want) {
		fprintf(stderr, "%s: must %sbe accepted\n", doc,
			want ? "" : "not ");
		abort();
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
fills(const asn_TYPE_descriptor_t *td) {
	int i;
	for(i = 0; i < 40; i++) {
		void *st = 0;
		assert(!asn_random_fill(td, &st, 64));
		assert(!asn_check_constraints(td, st, 0, 0));
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main() {
	check(&asn_DEF_OneStrInt, "<a>k</a><b>1</b><v>1</v>", 1);
	check(&asn_DEF_OneStrInt, "<a>k</a><b>1</b><v>2</v>", 0);
	check(&asn_DEF_OneStrInt, "<a>m</a><b>2</b><v>2</v>", 1);
	check(&asn_DEF_OneStrInt, "<a>k</a><b>1</b><v>9</v>", 0);
	check(&asn_DEF_TwoOidStr, "<a>1.3.1</a><b>1</b><v>a</v>", 1);
	check(&asn_DEF_TwoOidStr, "<a>1.3.1</a><b>1</b><v>b</v>", 0);
	check(&asn_DEF_TwoOidStr, "<a>1.3.2</a><b>2</b><v>b</v>", 1);
	check(&asn_DEF_TwoOidStr, "<a>1.3.1</a><b>1</b><v>zz</v>", 0);
	check(&asn_DEF_Rel2EnuOct, "<a><p/></a><b>1</b><v>01</v>", 1);
	check(&asn_DEF_Rel2EnuOct, "<a><p/></a><b>1</b><v>02</v>", 0);
	check(&asn_DEF_Rel2EnuOct, "<a><q/></a><b>2</b><v>02</v>", 1);
	check(&asn_DEF_Rel2EnuOct, "<a><p/></a><b>1</b><v>09</v>", 0);
	check(&asn_DEF_OneOctInt, "<a>0A</a><b>1</b><v>1</v>", 1);
	check(&asn_DEF_OneOctInt, "<a>0A</a><b>1</b><v>2</v>", 0);
	check(&asn_DEF_OneOctInt, "<a>0B</a><b>2</b><v>2</v>", 1);
	check(&asn_DEF_OneOctInt, "<a>0A</a><b>1</b><v>9</v>", 0);
	check(&asn_DEF_TwoBooStr, "<a><true/></a><b>1</b><v>a</v>", 1);
	check(&asn_DEF_TwoBooStr, "<a><true/></a><b>1</b><v>b</v>", 0);
	check(&asn_DEF_TwoBooStr, "<a><false/></a><b>2</b><v>b</v>", 1);
	check(&asn_DEF_TwoBooStr, "<a><true/></a><b>1</b><v>zz</v>", 0);
	check(&asn_DEF_Rel2StrStr, "<a>k</a><b>1</b><v>a</v>", 1);
	check(&asn_DEF_Rel2StrStr, "<a>k</a><b>1</b><v>b</v>", 0);
	check(&asn_DEF_Rel2StrStr, "<a>m</a><b>2</b><v>b</v>", 1);
	check(&asn_DEF_Rel2StrStr, "<a>k</a><b>1</b><v>zz</v>", 0);
	check(&asn_DEF_TwoIntOid, "<a>1</a><b>1</b><v>1.2.1</v>", 1);
	check(&asn_DEF_TwoIntOid, "<a>1</a><b>1</b><v>1.2.2</v>", 0);
	check(&asn_DEF_TwoIntOid, "<a>2</a><b>2</b><v>1.2.2</v>", 1);
	check(&asn_DEF_TwoIntOid, "<a>1</a><b>1</b><v>1.2.9</v>", 0);
	check(&asn_DEF_Rel2IntSeq, "<a>1</a><b>1</b><v><x>1</x></v>", 1);
	check(&asn_DEF_Rel2IntSeq, "<a>1</a><b>1</b><v><x>2</x></v>", 0);
	check(&asn_DEF_Rel2IntSeq, "<a>2</a><b>2</b><v><x>2</x></v>", 1);
	check(&asn_DEF_Rel2IntSeq, "<a>1</a><b>1</b><v><x>9</x></v>", 0);
	check(&asn_DEF_OneIntLst, "<a>1</a><b>1</b><v><INTEGER>1</INTEGER></v>", 1);
	check(&asn_DEF_OneIntLst, "<a>1</a><b>1</b><v><INTEGER>2</INTEGER></v>", 0);
	check(&asn_DEF_OneIntLst, "<a>2</a><b>2</b><v><INTEGER>2</INTEGER></v>", 1);
	check(&asn_DEF_OneIntLst, "<a>1</a><b>1</b><v><INTEGER>9</INTEGER></v>", 0);
	check(&asn_DEF_TwoIntRea, "<a>1</a><b>1</b><v>1</v>", 1);
	check(&asn_DEF_TwoIntRea, "<a>1</a><b>1</b><v>2</v>", 0);
	check(&asn_DEF_TwoIntRea, "<a>2</a><b>2</b><v>2</v>", 1);
	check(&asn_DEF_TwoIntRea, "<a>1</a><b>1</b><v>9</v>", 0);
	check(&asn_DEF_Rel2StrSeq, "<a>k</a><b>1</b><v><x>1</x></v>", 1);
	check(&asn_DEF_Rel2StrSeq, "<a>k</a><b>1</b><v><x>2</x></v>", 0);
	check(&asn_DEF_Rel2StrSeq, "<a>m</a><b>2</b><v><x>2</x></v>", 1);
	check(&asn_DEF_Rel2StrSeq, "<a>k</a><b>1</b><v><x>9</x></v>", 0);
	check(&asn_DEF_TwoOidLst, "<a>1.3.1</a><b>1</b><v><INTEGER>1</INTEGER></v>", 1);
	check(&asn_DEF_TwoOidLst, "<a>1.3.1</a><b>1</b><v><INTEGER>2</INTEGER></v>", 0);
	check(&asn_DEF_TwoOidLst, "<a>1.3.2</a><b>2</b><v><INTEGER>2</INTEGER></v>", 1);
	check(&asn_DEF_TwoOidLst, "<a>1.3.1</a><b>1</b><v><INTEGER>9</INTEGER></v>", 0);

	fills(&asn_DEF_OneStrInt);
	fills(&asn_DEF_TwoOidStr);
	fills(&asn_DEF_Rel2EnuOct);
	fills(&asn_DEF_OneOctInt);
	fills(&asn_DEF_TwoBooStr);
	fills(&asn_DEF_Rel2StrStr);
	fills(&asn_DEF_TwoIntOid);
	fills(&asn_DEF_Rel2IntSeq);
	fills(&asn_DEF_OneIntLst);
	fills(&asn_DEF_TwoIntRea);
	fills(&asn_DEF_Rel2StrSeq);
	fills(&asn_DEF_TwoOidLst);

	return 0;
}
