/*
 * X.682 10.19, 10.20; X.681 12.5, 12.9: a value field of the class itself is
 * that of the selected object, whatever its linked object sets are.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <TU.h>
#include <TX.h>
#include <TN.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *jer;
	int valid;
} values[] = {
	{ &asn_DEF_TU, "{\"id\":1,\"w\":10}", 1 },
	{ &asn_DEF_TU, "{\"id\":1,\"w\":20}", 0 },
	{ &asn_DEF_TU, "{\"id\":1,\"w\":21}", 0 },
	{ &asn_DEF_TU, "{\"id\":1,\"w\":99}", 0 },
	{ &asn_DEF_TU, "{\"id\":1,\"v\":1}", 1 },
	{ &asn_DEF_TU, "{\"id\":1,\"v\":5}", 1 },
	{ &asn_DEF_TU, "{\"id\":1,\"v\":6}", 0 },
	{ &asn_DEF_TU, "{\"id\":1,\"v\":9}", 0 },
	{ &asn_DEF_TU, "{\"id\":1,\"v\":99}", 0 },
	{ &asn_DEF_TU, "{\"id\":2,\"w\":10}", 0 },
	{ &asn_DEF_TU, "{\"id\":2,\"w\":20}", 1 },
	{ &asn_DEF_TU, "{\"id\":2,\"w\":21}", 0 },
	{ &asn_DEF_TU, "{\"id\":2,\"w\":99}", 0 },
	{ &asn_DEF_TU, "{\"id\":2,\"v\":1}", 0 },
	{ &asn_DEF_TU, "{\"id\":2,\"v\":5}", 0 },
	{ &asn_DEF_TU, "{\"id\":2,\"v\":6}", 1 },
	{ &asn_DEF_TU, "{\"id\":2,\"v\":9}", 1 },
	{ &asn_DEF_TU, "{\"id\":2,\"v\":99}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"w\":10}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"w\":20}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"w\":21}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"w\":99}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"v\":1}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"v\":5}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"v\":6}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"v\":9}", 0 },
	{ &asn_DEF_TU, "{\"id\":3,\"v\":99}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"w\":10}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"w\":20}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"w\":21}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"w\":99}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"v\":1}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"v\":5}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"v\":6}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"v\":9}", 0 },
	{ &asn_DEF_TU, "{\"id\":4,\"v\":99}", 0 },
	{ &asn_DEF_TX, "{\"id\":1,\"w\":10}", 1 },
	{ &asn_DEF_TX, "{\"id\":1,\"w\":20}", 0 },
	{ &asn_DEF_TX, "{\"id\":1,\"w\":21}", 0 },
	{ &asn_DEF_TX, "{\"id\":1,\"w\":99}", 0 },
	{ &asn_DEF_TX, "{\"id\":1,\"v\":1}", 1 },
	{ &asn_DEF_TX, "{\"id\":1,\"v\":5}", 1 },
	{ &asn_DEF_TX, "{\"id\":1,\"v\":6}", 0 },
	{ &asn_DEF_TX, "{\"id\":1,\"v\":9}", 0 },
	{ &asn_DEF_TX, "{\"id\":1,\"v\":99}", 0 },
	{ &asn_DEF_TX, "{\"id\":2,\"w\":10}", 0 },
	{ &asn_DEF_TX, "{\"id\":2,\"w\":20}", 1 },
	{ &asn_DEF_TX, "{\"id\":2,\"w\":21}", 0 },
	{ &asn_DEF_TX, "{\"id\":2,\"w\":99}", 0 },
	{ &asn_DEF_TX, "{\"id\":2,\"v\":1}", 0 },
	{ &asn_DEF_TX, "{\"id\":2,\"v\":5}", 0 },
	{ &asn_DEF_TX, "{\"id\":2,\"v\":6}", 1 },
	{ &asn_DEF_TX, "{\"id\":2,\"v\":9}", 1 },
	{ &asn_DEF_TX, "{\"id\":2,\"v\":99}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"w\":10}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"w\":20}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"w\":21}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"w\":99}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"v\":1}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"v\":5}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"v\":6}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"v\":9}", 0 },
	{ &asn_DEF_TX, "{\"id\":3,\"v\":99}", 0 },
	{ &asn_DEF_TX, "{\"id\":4,\"w\":10}", 1 },
	{ &asn_DEF_TX, "{\"id\":4,\"w\":20}", 1 },
	{ &asn_DEF_TX, "{\"id\":4,\"w\":21}", 1 },
	{ &asn_DEF_TX, "{\"id\":4,\"w\":99}", 1 },
	{ &asn_DEF_TX, "{\"id\":4,\"v\":1}", 1 },
	{ &asn_DEF_TX, "{\"id\":4,\"v\":5}", 1 },
	{ &asn_DEF_TX, "{\"id\":4,\"v\":6}", 1 },
	{ &asn_DEF_TX, "{\"id\":4,\"v\":9}", 1 },
	{ &asn_DEF_TX, "{\"id\":4,\"v\":99}", 1 },
	{ &asn_DEF_TN, "{\"id\":1,\"w\":10}", 1 },
	{ &asn_DEF_TN, "{\"id\":1,\"w\":20}", 0 },
	{ &asn_DEF_TN, "{\"id\":1,\"w\":21}", 0 },
	{ &asn_DEF_TN, "{\"id\":1,\"w\":99}", 0 },
	{ &asn_DEF_TN, "{\"id\":1,\"v\":1}", 1 },
	{ &asn_DEF_TN, "{\"id\":1,\"v\":5}", 1 },
	{ &asn_DEF_TN, "{\"id\":1,\"v\":6}", 0 },
	{ &asn_DEF_TN, "{\"id\":1,\"v\":9}", 0 },
	{ &asn_DEF_TN, "{\"id\":1,\"v\":99}", 0 },
	{ &asn_DEF_TN, "{\"id\":2,\"w\":10}", 0 },
	{ &asn_DEF_TN, "{\"id\":2,\"w\":20}", 1 },
	{ &asn_DEF_TN, "{\"id\":2,\"w\":21}", 1 },
	{ &asn_DEF_TN, "{\"id\":2,\"w\":99}", 0 },
	{ &asn_DEF_TN, "{\"id\":2,\"v\":1}", 0 },
	{ &asn_DEF_TN, "{\"id\":2,\"v\":5}", 0 },
	{ &asn_DEF_TN, "{\"id\":2,\"v\":6}", 1 },
	{ &asn_DEF_TN, "{\"id\":2,\"v\":9}", 1 },
	{ &asn_DEF_TN, "{\"id\":2,\"v\":99}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"w\":10}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"w\":20}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"w\":21}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"w\":99}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"v\":1}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"v\":5}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"v\":6}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"v\":9}", 0 },
	{ &asn_DEF_TN, "{\"id\":3,\"v\":99}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"w\":10}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"w\":20}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"w\":21}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"w\":99}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"v\":1}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"v\":5}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"v\":6}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"v\":9}", 0 },
	{ &asn_DEF_TN, "{\"id\":4,\"v\":99}", 0 },
	{ &asn_DEF_TU, "{\"id\":1,\"c\":1}", 1 },
	{ &asn_DEF_TU, "{\"id\":1,\"c\":3}", 0 },
	{ &asn_DEF_TU, "{\"id\":2,\"c\":3}", 1 },
	{ &asn_DEF_TU, "{\"id\":2,\"c\":99}", 1 },
	{ &asn_DEF_TU, "{\"id\":3,\"c\":99}", 1 },
	{ &asn_DEF_TU, "{\"id\":4,\"c\":1}", 0 },
};

int
main(void) {
	size_t i;
	int failed = 0;

	for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
		const asn_TYPE_descriptor_t *td = values[i].td;
		void *st = 0;
		char err[256];
		size_t len = sizeof(err);
		asn_dec_rval_t rv = asn_decode(0, ATS_JER, td, &st,
			values[i].jer, strlen(values[i].jer));
		int valid = rv.code == RC_OK
			    && !asn_check_constraints(td, st, err, &len);
		if(valid != values[i].valid) {
			fprintf(stderr, "%s %s: %s\n", td->name, values[i].jer,
				valid ? "accepted" : "refused");
			failed = 1;
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(!failed);
	return 0;
}
