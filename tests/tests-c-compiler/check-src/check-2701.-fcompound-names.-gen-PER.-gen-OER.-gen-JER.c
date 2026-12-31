/*
 * Constraints of the types of the rows of a further object set
 * (2701-further-set-row-constraints-OK.asn1, X.682 10.19, 10.21).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <D4.h>
#include <asn_random_fill.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER };

/* Whether the value passes; if so, also after each encoding */
static void
expect(int id, const char *v, int want) {
	const asn_TYPE_descriptor_t *td = &asn_DEF_T;
	char xer[256];
	void *st = 0;
	size_t i;
	int got;

	snprintf(xer, sizeof(xer), "<T><a>%d</a><v>%s</v></T>", id, v);
	assert(asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer)).code
	       == RC_OK);
	got = asn_check_constraints(td, st, 0, 0) == 0;
	if(got != want) fprintf(stderr, "%s: want %d\n", xer, want);
	assert(got == want);
	for(i = 0; want && i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
		unsigned char buf[512];
		void *back = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], td,
						st, buf, sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		assert(asn_decode(0, syntaxes[i], td, &back, buf, er.encoded)
			       .code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		assert(asn_check_constraints(td, back, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main() {
	int i, id[10] = { 0 };

	expect(1, "<E><x/></E>", 1);
	expect(1, "<E><y/></E>", 1);
	expect(1, "<E><z/></E>", 0);
	expect(2, "<BOOLEAN><true/></BOOLEAN>", 1);
	expect(3, "<Q><x>5</x></Q>", 1);
	expect(3, "<Q><x>6</x></Q>", 0);
	expect(3, "<Q><x>5</x><y><true/></y></Q>", 0);
	expect(4, "<L><INTEGER>1</INTEGER></L>", 1);
	expect(4, "<L/>", 0);
	expect(5, "<H><a>5</a></H>", 1);
	expect(5, "<H><a>6</a></H>", 0);
	/* a full specification: b is absent (X.680 51.8.7) */
	expect(5, "<H><b><true/></b></H>", 0);
	expect(6, "<Q><x>9</x><y><true/></y></Q>", 1);
	expect(6, "<Q><x>9</x></Q>", 0);
	expect(7, "<Q><x>5</x></Q>", 1);
	expect(7, "<Q><x>6</x></Q>", 0);
	expect(8, "<Q><x>3</x></Q>", 1);
	expect(8, "<Q><x>2</x></Q>", 0);
	expect(8, "<Q><x>6</x></Q>", 0);
	expect(9, "<L/>", 1);

	for(i = 0; i < 2000; i++) {
		T_t *st = 0;
		assert(asn_random_fill(&asn_DEF_T, (void **)&st, 100) == 0);
		assert(asn_check_constraints(&asn_DEF_T, st, 0, 0) == 0);
		assert(st->a >= 1 && st->a <= 9);
		id[st->a]++;
		ASN_STRUCT_FREE(asn_DEF_T, st);
	}
	/* four levels, no value of the innermost passes: the fill must end */
	for(i = 0; i < 20; i++) {
		void *st = 0;
		(void)asn_random_fill(&asn_DEF_D4, &st, 100);
		ASN_STRUCT_FREE(asn_DEF_D4, st);
	}
	/* rows whose values random filling finds */
	assert(id[1] && id[3] && id[4] && id[5] && id[6]);
	return 0;
}
