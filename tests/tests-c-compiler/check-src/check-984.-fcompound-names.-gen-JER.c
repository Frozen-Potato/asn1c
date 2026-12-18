#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <T984.h>

/* The fields of T984, each with the value of the default and of the second
 * object, and one that is of neither */
enum { NF = 10 };
static const char *const name[NF] = { "i", "r", "e", "c", "b", "s", "o", "re", "q", "n" };
static const char *const dflt[NF] = { "4", "4", "<two/>", "<green/>", "<true/>", "hi", "1.2.3",
	"1.5", "<a>5</a>", "<a>6</a>" };
static const char *const other[NF] = { "7", "8", "<three/>", "<blue/>", "<true/>", "yo", "1.2.4",
	"2.5", "<a>9</a>", "<a>10</a>" };
static const char *const bad[NF] = { "5", "5", "<one/>", "<red/>", "<false/>", "no", "1.2.5",
	"3.5", "<a>1</a>", "<a>2</a>" };

/* sel[k]: 0 default, 1 the setting of the second object, 2 neither */
static int
valid(const int *sel) {
	char xer[2048] = "<T984>";
	void *st = NULL;
	asn_dec_rval_t rv;
	int k, rc;
	for(k = 0; k < NF; k++) {
		const char *v = sel[k] == 0 ? dflt[k] : sel[k] == 1 ? other[k] : bad[k];
		size_t l = strlen(xer);
		snprintf(xer + l, sizeof(xer) - l, "<%s>%s</%s>", name[k], v, name[k]);
	}
	strcat(xer, "</T984>");
	rv = asn_decode(NULL, ATS_CANONICAL_XER, &asn_DEF_T984, &st, xer, strlen(xer));
	assert(rv.code == RC_OK);
	rc = asn_check_constraints(&asn_DEF_T984, st, NULL, NULL);
	ASN_STRUCT_FREE(asn_DEF_T984, st);
	return rc == 0;
}

int
main(void) {
	int sel[NF], k;
	/* the first object omits every field: the defaults are its values */
	memset(sel, 0, sizeof(sel));
	assert(valid(sel));
	for(k = 0; k < NF; k++) sel[k] = 1;
	assert(valid(sel));
	/* a value of neither object is refused, in each field */
	for(k = 0; k < NF; k++) {
		memset(sel, 0, sizeof(sel));
		sel[k] = 2;
		fprintf(stderr, "field %s\n", name[k]);
		assert(!valid(sel));
	}
	return 0;
}
