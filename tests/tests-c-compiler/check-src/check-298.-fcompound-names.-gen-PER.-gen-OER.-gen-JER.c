/*
 * Canonical XER of an extension addition group that is absent, whose
 * components are all DEFAULT or OPTIONAL and some of them are stored inline
 * (see 298-group-cxer-inline-default-OK.asn1): the group of their defaults is
 * written, as when the group is present with its components at their
 * defaults (X.693 9.5, 9.6.3; X.680 25.12). Nothing was written for the
 * group. Basic XER, DER and PER are unchanged.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Gi.h>
#include <Gp.h>
#include <Gs.h>

static char *
enc(const asn_TYPE_descriptor_t *td, const void *st,
    enum asn_transfer_syntax syn, size_t *len) {
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	char *s;
	assert(r.buffer && r.result.encoded > 0);
	s = malloc((size_t)r.result.encoded + 1);
	assert(s);
	memcpy(s, r.buffer, (size_t)r.result.encoded);
	s[r.result.encoded] = 0;
	*len = (size_t)r.result.encoded;
	free(r.buffer);
	return s;
}

static void
want(const asn_TYPE_descriptor_t *td, const void *st,
     enum asn_transfer_syntax syn, const char *expected) {
	size_t len;
	char *s = enc(td, st, syn, &len);
	if(strcmp(s, expected) != 0) {
		fprintf(stderr, "%s: got %s want %s\n", td->name, s, expected);
		abort();
	}
	free(s);
}

int
main(void) {
	Gi_t gi, gi2;
	Gp_t gp, gp2;
	Gs_t gs, gs2;
	char *s1, *s2;
	size_t l1, l2;
	asn_int_t seven = 7;

	/* inline BOOLEAN DEFAULT FALSE, INTEGER DEFAULT 7 */
	memset(&gi, 0, sizeof(gi));
	gi.a = 5;
	want(&asn_DEF_Gi, &gi, ATS_CANONICAL_XER,
	     "<Gi><a>5</a><b><false/></b><i>7</i></Gi>");
	/* the group present with its defaults is the same value */
	memset(&gi2, 0, sizeof(gi2));
	gi2.a = 5;
	gi2.ext1 = calloc(1, sizeof(*gi2.ext1));
	gi2.ext1->b = 0;
	gi2.ext1->i = calloc(1, sizeof(*gi2.ext1->i));
	*gi2.ext1->i = seven;
	s1 = enc(&asn_DEF_Gi, &gi, ATS_CANONICAL_XER, &l1);
	s2 = enc(&asn_DEF_Gi, &gi2, ATS_CANONICAL_XER, &l2);
	assert(strcmp(s1, s2) == 0);
	free(s1); free(s2);
	assert(asn_DEF_Gi.op->compare_struct(&asn_DEF_Gi, &gi, &gi2) == 0);
	/* the other encodings leave the absent group out */
	want(&asn_DEF_Gi, &gi, ATS_DER, "\x30\x03\x80\x01\x05");
	want(&asn_DEF_Gi, &gi, ATS_BASIC_XER, "<Gi>\n    <a>5</a>\n</Gi>\n");

	/* pointer components, an OPTIONAL one left out */
	memset(&gp, 0, sizeof(gp));
	gp.a = 5;
	want(&asn_DEF_Gp, &gp, ATS_CANONICAL_XER,
	     "<Gp><a>5</a><b><true/></b><s>hi</s></Gp>");
	memset(&gp2, 0, sizeof(gp2));
	gp2.a = 5;
	gp2.ext1 = calloc(1, sizeof(*gp2.ext1));
	s1 = enc(&asn_DEF_Gp, &gp, ATS_CANONICAL_XER, &l1);
	s2 = enc(&asn_DEF_Gp, &gp2, ATS_CANONICAL_XER, &l2);
	assert(strcmp(s1, s2) == 0);
	free(s1); free(s2);

	/* a SET with such a group (the order of a SET is by tag) */
	memset(&gs, 0, sizeof(gs));
	gs.a = 5;
	memset(&gs2, 0, sizeof(gs2));
	gs2.a = 5;
	gs2.ext1 = calloc(1, sizeof(*gs2.ext1));
	gs2.ext1->i = calloc(1, sizeof(*gs2.ext1->i));
	*gs2.ext1->i = seven;
	s1 = enc(&asn_DEF_Gs, &gs, ATS_CANONICAL_XER, &l1);
	s2 = enc(&asn_DEF_Gs, &gs2, ATS_CANONICAL_XER, &l2);
	if(strcmp(s1, s2) != 0) {
		fprintf(stderr, "Gs: absent %s, defaults %s\n", s1, s2);
		abort();
	}
	assert(strstr(s1, "<b><false/></b>") && strstr(s1, "<i>7</i>"));
	free(s1); free(s2);
	want(&asn_DEF_Gs, &gs, ATS_BASIC_XER, "<Gs>\n    <a>5</a>\n</Gs>\n");

	ASN_STRUCT_RESET(asn_DEF_Gi, &gi);
	ASN_STRUCT_RESET(asn_DEF_Gi, &gi2);
	ASN_STRUCT_RESET(asn_DEF_Gp, &gp);
	ASN_STRUCT_RESET(asn_DEF_Gp, &gp2);
	ASN_STRUCT_RESET(asn_DEF_Gs, &gs);
	ASN_STRUCT_RESET(asn_DEF_Gs, &gs2);
	printf("OK\n");
	return 0;
}
