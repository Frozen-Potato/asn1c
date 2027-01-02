/*
 * X.682 10.19, 10.20; X.681 12.9: a closed object set with extensible linked
 * sets and a relation which names no UNIQUE field.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <First.h>
#include <Further.h>
#include <Two.h>
#include <Fields.h>
#include <Deep.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *jer;
	int valid;
} values[] = {
	{ &asn_DEF_First, "{\"id\":1,\"v\":5}", 1 },
	{ &asn_DEF_First, "{\"id\":1,\"v\":true}", 1 },
	{ &asn_DEF_First, "{\"id\":1,\"v\":\"A\"}", 0 },
	{ &asn_DEF_First, "{\"id\":2,\"v\":\"A\"}", 1 },
	{ &asn_DEF_Further, "{\"id\":1,\"v\":\"A\"}", 1 },
	{ &asn_DEF_Further, "{\"id\":1,\"v\":5}", 0 },
	{ &asn_DEF_Further, "{\"id\":1,\"v\":true}", 0 },
	{ &asn_DEF_Further, "{\"id\":2,\"v\":5}", 1 },
	{ &asn_DEF_Further, "{\"id\":2,\"v\":\"A\"}", 1 },
	{ &asn_DEF_Two, "{\"id\":1,\"ver\":1,\"v\":\"A\"}", 1 },
	{ &asn_DEF_Two, "{\"id\":1,\"ver\":1,\"v\":5}", 0 },
	{ &asn_DEF_Two, "{\"id\":2,\"ver\":1,\"v\":5}", 1 },
	{ &asn_DEF_Two, "{\"id\":2,\"ver\":1,\"v\":true}", 1 },
	{ &asn_DEF_Fields, "{\"id\":1,\"w\":10}", 1 },
	{ &asn_DEF_Fields, "{\"id\":1,\"w\":20}", 0 },
	{ &asn_DEF_Fields, "{\"id\":2,\"w\":20}", 1 },
	{ &asn_DEF_Fields, "{\"id\":1,\"c\":1}", 1 },
	{ &asn_DEF_Fields, "{\"id\":1,\"c\":3}", 0 },
	{ &asn_DEF_Fields, "{\"id\":2,\"c\":3}", 1 },
	{ &asn_DEF_Fields, "{\"id\":2,\"c\":99}", 1 },
	{ &asn_DEF_Deep, "{\"id\":4,\"a\":1,\"w\":10}", 1 },
	{ &asn_DEF_Deep, "{\"id\":4,\"a\":9,\"w\":123}", 1 },
	{ &asn_DEF_Deep, "{\"id\":4,\"a\":9,\"x\":123}", 1 },
	{ &asn_DEF_Deep, "{\"id\":1,\"a\":2,\"w\":20}", 1 },
	{ &asn_DEF_Deep, "{\"id\":1,\"a\":2,\"w\":21}", 0 },
	{ &asn_DEF_Deep, "{\"id\":1,\"a\":9,\"w\":20}", 0 },
	{ &asn_DEF_Deep, "{\"id\":1,\"a\":2,\"x\":20}", 1 },
	{ &asn_DEF_Deep, "{\"id\":1,\"a\":2,\"x\":21}", 1 },
	{ &asn_DEF_Deep, "{\"id\":4,\"a\":2,\"w\":5}", 1 },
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
