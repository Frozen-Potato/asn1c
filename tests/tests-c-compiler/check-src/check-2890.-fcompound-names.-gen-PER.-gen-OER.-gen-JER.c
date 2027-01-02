/*
 * X.680 51.6: a type constraint beside a component relation which names a
 * subtype of the type of a row.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *jer;
	int valid;
} values[] = {
	{ &asn_DEF_T, "{\"id\":1,\"v\":{\"a\":0}}", 1 },
	{ &asn_DEF_T, "{\"id\":1,\"v\":{\"a\":3}}", 1 },
	{ &asn_DEF_T, "{\"id\":1,\"v\":{\"a\":5}}", 1 },
	{ &asn_DEF_T, "{\"id\":1,\"v\":{\"a\":6}}", 0 },
	{ &asn_DEF_T, "{\"id\":1,\"v\":{\"a\":9}}", 0 },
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
