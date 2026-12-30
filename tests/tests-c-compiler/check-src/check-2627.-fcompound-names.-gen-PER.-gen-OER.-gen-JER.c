/*
 * A table constraint on a reference to a value set field type (Tn ::= Top ({S}),
 * see 2627-table-value-set-named-OK.asn1) refuses a value which no object of
 * the set permits (X.682 10.6 c). Of an extensible set every value passes
 * (X.681 12.9).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <A.h>
#include <Ni.h>
#include <Ns.h>
#include <Nq.h>
#include <No.h>
#include <Ai.h>
#include <Aq.h>
#include <Ri.h>
#include <Xi.h>
#include <Nv.h>
#include <Nw.h>
#include <Av.h>
#include <Rn.h>
#include <W.h>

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
main(void) {
	check(&asn_DEF_Ni, "1", 1);
	check(&asn_DEF_Ni, "7", 1);
	check(&asn_DEF_Ni, "3", 0);
	check(&asn_DEF_Ai, "2", 1);
	check(&asn_DEF_Ai, "10", 0);
	check(&asn_DEF_Ri, "1", 1);
	check(&asn_DEF_Ri, "2", 0);
	check(&asn_DEF_Xi, "3", 1);
	check(&asn_DEF_Ns, "ab", 1);
	check(&asn_DEF_Ns, "xyz", 1);
	check(&asn_DEF_Ns, "cd", 0);
	check(&asn_DEF_Nq, "<m>3</m>", 1);
	check(&asn_DEF_Nq, "<m>4</m>", 0);
	check(&asn_DEF_Aq, "<m>1</m>", 1);
	check(&asn_DEF_Aq, "<m>4</m>", 0);
	check(&asn_DEF_No, "02", 1);
	check(&asn_DEF_No, "03", 0);

	check(&asn_DEF_A, "<i>2</i><l/>", 1);
	check(&asn_DEF_A, "<i>3</i><l/>", 0);
	check(&asn_DEF_A, "<s>cd</s><l/>", 0);
	check(&asn_DEF_A, "<q><m>4</m></q><l/>", 0);
	check(&asn_DEF_A, "<o>03</o><l/>", 0);
	check(&asn_DEF_A, "<l><Ti>5</Ti><Ti>1</Ti></l>", 1);
	check(&asn_DEF_A, "<l><Ti>3</Ti></l>", 0);
	check(&asn_DEF_A, "<l/><c><x>ab</x></c>", 1);
	check(&asn_DEF_A, "<l/><c><x>cd</x></c>", 0);
	check(&asn_DEF_A, "<l/><r>2</r>", 0);
	check(&asn_DEF_A, "<l/><e>3</e>", 1);

	fills(&asn_DEF_Ni);
	fills(&asn_DEF_Ns);
	fills(&asn_DEF_Nq);
	fills(&asn_DEF_No);
	fills(&asn_DEF_Ai);
	fills(&asn_DEF_Aq);
	fills(&asn_DEF_A);

	/* value fields: the value of a row is drawn */
	check(&asn_DEF_Nv, "700", 1);
	check(&asn_DEF_Nv, "701", 0);
	check(&asn_DEF_Nw, "030405", 1);
	check(&asn_DEF_Nw, "06", 0);
	fills(&asn_DEF_Nv);
	fills(&asn_DEF_Nw);
	fills(&asn_DEF_Av);
	fills(&asn_DEF_W);
	fills(&asn_DEF_Rn);
	return 0;
}
