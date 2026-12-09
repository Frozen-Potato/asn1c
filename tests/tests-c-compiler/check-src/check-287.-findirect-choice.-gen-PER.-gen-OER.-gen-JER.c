/*
 * Components of different SEQUENCE, SET and CHOICE types with the same name
 * and a constrained REAL or BOOLEAN type (f REAL (0..9), g BOOLEAN (TRUE),
 * h CL.&free (0..9), k CL.&r with the constraint of the class field; see
 * 287-same-member-names-real-boolean-OK.asn1) are compiled without
 * -fcompound-names, as those of INTEGER type are (the constraint code
 * asked for the C names of the component, which are global names, and
 * the same name in two types was a clash). The constraints are checked.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <X1.h>
#include <X2.h>
#include <X3.h>

static const enum asn_transfer_syntax syns[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_JER, ATS_UNALIGNED_BASIC_PER,
	ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER
};
#define	NSYN	(sizeof(syns) / sizeof(syns[0]))

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	if(!td->encoding_constraints.general_constraints)
		return 0;
	return asn_check_constraints(td, st, errbuf, &errlen);
}

/* the document is decoded, and is valid or not; a valid value round trips */
static void
doc(const asn_TYPE_descriptor_t *td, const char *body, int valid) {
	char text[512];
	void *st = 0;
	asn_dec_rval_t rv;
	size_t i;

	snprintf(text, sizeof(text), "<%s>%s</%s>", td->name, body, td->name);
	rv = asn_decode(0, ATS_BASIC_XER, td, &st, text, strlen(text));
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: cannot decode\n", text);
		abort();
	}
	if(!td->encoding_constraints.general_constraints) {
		ASN_STRUCT_FREE(*td, st);
		return;
	}
	if(!!(check(td, st) == 0) != valid) {
		fprintf(stderr, "%s: valid should be %d\n", text, valid);
		abort();
	}
	for(i = 0; valid && i < NSYN; i++) {
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syns[i], td, st);
		void *back = 0;
		assert(r.buffer && r.result.encoded >= 0);
		rv = asn_decode(0, syns[i], td, &back, r.buffer,
				(size_t)r.result.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		assert(check(td, back) == 0);
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
	ASN_STRUCT_FREE(*td, st);
}

#define	ALL(f, g, n, h, k, m, p) \
	"<f>" f "</f><g><" g "/></g><n>" n "</n><h>" h "</h><k>" k "</k>" \
	"<m><" m "/></m><p>" p "</p>"

int
main(void) {
	const asn_TYPE_descriptor_t *types[] = { &asn_DEF_X1, &asn_DEF_X3 };
	size_t i;

	for(i = 0; i < 2; i++) {
		const asn_TYPE_descriptor_t *td = types[i];
		doc(td, ALL("5", "true", "5", "1", "2", "true", "3"), 1);
		doc(td, ALL("12", "true", "5", "1", "2", "true", "3"), 0);
		doc(td, ALL("5", "false", "5", "1", "2", "true", "3"), 0);
		doc(td, ALL("5", "true", "12", "1", "2", "true", "3"), 0);
		doc(td, ALL("5", "true", "5", "12", "2", "true", "3"), 0);
		doc(td, ALL("5", "true", "5", "1", "20", "true", "3"), 0);
		doc(td, ALL("5", "true", "5", "1", "2", "false", "3"), 0);
		doc(td, ALL("5", "true", "5", "1", "2", "true", "13"), 0);
	}
	doc(&asn_DEF_X2, "<f>5</f>", 1);
	doc(&asn_DEF_X2, "<f>12</f>", 0);
	doc(&asn_DEF_X2, "<g><true/></g>", 1);
	doc(&asn_DEF_X2, "<g><false/></g>", 0);
	doc(&asn_DEF_X2, "<n>5</n>", 1);
	doc(&asn_DEF_X2, "<n>12</n>", 0);
	doc(&asn_DEF_X2, "<h>1</h>", 1);
	doc(&asn_DEF_X2, "<h>12</h>", 0);
	doc(&asn_DEF_X2, "<k>2</k>", 1);
	doc(&asn_DEF_X2, "<k>20</k>", 0);
	doc(&asn_DEF_X2, "<m><true/></m>", 1);
	doc(&asn_DEF_X2, "<m><false/></m>", 0);
	doc(&asn_DEF_X2, "<p>3</p>", 1);
	doc(&asn_DEF_X2, "<p>13</p>", 0);

	printf("OK\n");
	return 0;
}
