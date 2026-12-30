/*
 * A defined type which is a value set field with a simple table constraint
 * (Td ::= CL.&Vals ({S}), see 2620-table-value-set-type-OK.asn1) refuses a
 * value which no object of the set permits (X.682 10.6 c). Of an extensible
 * set every value passes (X.681 12.9).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <A.h>
#include <Tu.h>
#include <Tux.h>
#include <Tn.h>
#include <Tnx.h>
#include <Tb.h>
#include <To.h>
#include <Tq.h>
#include <Tl.h>
#include <Talias.h>
#include <Ttag.h>
#include <Tsize.h>
#include <Ti.h>

/* decode the XER document and check the constraints */
static void
check(const asn_TYPE_descriptor_t *td, const char *xer, int want) {
	void *st = 0;
	char doc[200];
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

/* every value random filling makes is permitted and can be encoded */
static void
fills(const asn_TYPE_descriptor_t *td) {
	int i, made = 0;
	for(i = 0; i < 50; i++) {
		void *st = 0;
		asn_encode_to_new_buffer_result_t r;
		if(asn_random_fill(td, &st, 64)) {
			ASN_STRUCT_FREE(*td, st);
			continue;
		}
		assert(!asn_check_constraints(td, st, 0, 0));
		r = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER, td,
					     st);
		assert(r.buffer);
		free(r.buffer);
		ASN_STRUCT_FREE(*td, st);
		made++;
	}
	assert(made == 50);
}

int
main() {
	/* closed sets, UNIQUE or not */
	check(&asn_DEF_Tu, "01", 1);
	check(&asn_DEF_Tu, "03", 1);
	check(&asn_DEF_Tu, "09", 0);
	check(&asn_DEF_Tn, "02", 1);
	check(&asn_DEF_Tn, "09", 0);
	/* extensible sets, UNIQUE or not */
	check(&asn_DEF_Tux, "09", 1);
	check(&asn_DEF_Tnx, "09", 1);

	check(&asn_DEF_Tb, "10", 1);
	check(&asn_DEF_Tb, "11", 0);
	check(&asn_DEF_To, "1.2.4", 1);
	check(&asn_DEF_To, "1.2.5", 0);
	check(&asn_DEF_Tq, "<a>2</a>", 1);
	check(&asn_DEF_Tq, "<a>9</a>", 0);
	check(&asn_DEF_Tl, "<INTEGER>3</INTEGER><INTEGER>4</INTEGER>", 1);
	check(&asn_DEF_Tl, "<INTEGER>9</INTEGER>", 0);

	check(&asn_DEF_Talias, "01", 1);
	check(&asn_DEF_Talias, "09", 0);
	check(&asn_DEF_Ttag, "01", 1);
	check(&asn_DEF_Ttag, "09", 0);
	check(&asn_DEF_Tsize, "01", 1);
	check(&asn_DEF_Tsize, "09", 0);
	check(&asn_DEF_Ti, "07", 1);
	check(&asn_DEF_Ti, "01", 0);

	check(&asn_DEF_A, "<m>01</m><l/>", 1);
	check(&asn_DEF_A, "<m>09</m><l/>", 0);
	check(&asn_DEF_A, "<s>09</s><l/>", 0);
	check(&asn_DEF_A, "<l><Tq><a>9</a></Tq></l>", 0);
	check(&asn_DEF_A, "<l/><c><x>09</x></c>", 0);
	check(&asn_DEF_A, "<l/><i>01</i>", 0);

	fills(&asn_DEF_Tu);
	fills(&asn_DEF_Tn);
	fills(&asn_DEF_Tb);
	fills(&asn_DEF_To);
	fills(&asn_DEF_Tq);
	fills(&asn_DEF_Tl);
	fills(&asn_DEF_Talias);
	fills(&asn_DEF_Ttag);
	fills(&asn_DEF_Ti);

	return 0;
}
