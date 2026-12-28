/*
 * 2482: BOOLEAN and ENUMERATED value fields beside their key, with closed and
 * extensible object sets, the key UNIQUE or not (X.681 12.9, E.2; X.682
 * 10.19, 10.20).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Uc.h>
#include <Ux.h>
#include <Nc.h>
#include <Nx.h>

static int wrong;

static void
chk(const asn_TYPE_descriptor_t *td, int k, const char *v, const char *e,
	int valid) {
	char xml[300];
	void *st = 0;
	int got;

	snprintf(xml, sizeof(xml), "<%s><k>%d</k><v><%s/></v><e><%s/></e></%s>",
		td->xml_tag, k, v, e, td->xml_tag);
	assert(asn_decode(0, ATS_BASIC_XER, td, &st, xml, strlen(xml)).code
		== RC_OK);
	got = asn_check_constraints(td, st, 0, 0) == 0;
	if(got != valid) {
		printf("want %d: %s\n", valid, xml);
		wrong++;
	}
	ASN_STRUCT_FREE(*td, st);
}

/* valid: of a closed set, then of the extensible set with a key which is not
 * UNIQUE; the extensible set with a UNIQUE key checks the keys it has */
static void
row(int k, const char *v, const char *e, int closed, int known) {
	chk(&asn_DEF_Uc, k, v, e, closed);
	chk(&asn_DEF_Nc, k, v, e, closed);
	chk(&asn_DEF_Ux, k, v, e, known);
	chk(&asn_DEF_Nx, k, v, e, 1);
}

int
main(void) {
	row(1, "true", "a", 1, 1);
	row(2, "false", "b", 1, 1);
	row(1, "false", "a", 0, 0);
	row(1, "true", "b", 0, 0);
	row(2, "true", "b", 0, 0);
	row(3, "true", "a", 0, 1);
	assert(!wrong);
	return 0;
}
