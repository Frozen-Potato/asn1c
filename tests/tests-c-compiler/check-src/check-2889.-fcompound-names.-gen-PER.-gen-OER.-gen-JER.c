/*
 * X.682 10.6 a, 10.20: constraints of a type of a further object set which is
 * written again with the components of the type of the first set.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <TA.h>
#include <TB.h>
#include <asn_random_fill.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *jer;
	int valid;
} values[] = {
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":3}}", 1 },
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":9}}", 0 },
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":0,\"b\":[\"00\"]}}", 1 },
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":0,\"b\":[]}}", 0 },
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":0,\"b\":[\"0000\"]}}", 0 },
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":0,\"c\":{\"d\":15}}}", 1 },
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":0,\"c\":{\"d\":1}}}", 0 },
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":0,\"c\":{\"e\":\"abc\"}}}", 1 },
	{ &asn_DEF_TA, "{\"id\":1,\"v\":{\"a\":0,\"c\":{\"e\":\"z\"}}}", 0 },
	{ &asn_DEF_TA, "{\"id\":2,\"v\":\"x\"}", 0 },
	{ &asn_DEF_TA, "{\"id\":2,\"v\":\"y\"}", 0 },
	{ &asn_DEF_TA, "{\"id\":2,\"v\":\"z\"}", 0 },
	{ &asn_DEF_TA, "{\"id\":3,\"v\":[{\"a\":5}]}", 1 },
	{ &asn_DEF_TA, "{\"id\":3,\"v\":[{\"a\":6}]}", 0 },
	{ &asn_DEF_TA, "{\"id\":3,\"v\":[{\"a\":1},{\"a\":1}]}", 0 },
	{ &asn_DEF_TA, "{\"id\":4,\"v\":\"x\"}", 1 },
	{ &asn_DEF_TA, "{\"id\":5,\"v\":{\"a\":5}}", 1 },
	{ &asn_DEF_TA, "{\"id\":5,\"v\":{\"a\":6}}", 0 },
	{ &asn_DEF_TA, "{\"id\":6,\"v\":{\"a\":true,\"n\":9}}", 1 },
	{ &asn_DEF_TA, "{\"id\":6,\"v\":{\"a\":true,\"n\":10}}", 0 },
	{ &asn_DEF_TA, "{\"id\":7,\"v\":{\"a\":100}}", 0 },
	{ &asn_DEF_TB, "{\"id\":1,\"v\":{\"a\":7,\"o\":\"020101\",\"t\":\"aa\",\"k\":1}}", 1 },
	{ &asn_DEF_TB, "{\"id\":1,\"v\":{\"a\":8,\"o\":\"020101\",\"t\":\"aa\",\"k\":1}}", 0 },
	{ &asn_DEF_TB, "{\"id\":1,\"v\":{\"a\":7,\"o\":\"04\",\"t\":\"aa\",\"k\":1}}", 1 },
	{ &asn_DEF_TB, "{\"id\":1,\"v\":{\"a\":7,\"o\":\"020101\",\"t\":\"aaa\",\"k\":1}}", 1 },
	{ &asn_DEF_TB, "{\"id\":1,\"v\":{\"a\":7,\"o\":\"020101\",\"t\":\"aa\",\"k\":3}}", 0 },
	{ &asn_DEF_TB, "{\"id\":1,\"v\":{\"a\":7,\"o\":\"020101\",\"t\":\"a\",\"k\":2,\"bits\":{\"value\":\"80\",\"length\":1}}}", 1 },
	{ &asn_DEF_TB, "{\"id\":1,\"v\":{\"a\":7,\"o\":\"020101\",\"t\":\"a\",\"k\":2,\"bits\":{\"value\":\"E0\",\"length\":3}}}", 0 },
	{ &asn_DEF_TB, "{\"id\":1,\"v\":{\"a\":7,\"o\":\"020101\",\"t\":\"aa\",\"k\":1,\"d\":9}}", 0 },
	{ &asn_DEF_TB, "{\"id\":2,\"v\":{\"n\":9}}", 1 },
	{ &asn_DEF_TB, "{\"id\":2,\"v\":{\"n\":10}}", 0 },
	{ &asn_DEF_TB, "{\"id\":2,\"v\":{\"n\":1,\"kids\":[{\"n\":100}]}}", 1 },
	{ &asn_DEF_TB, "{\"id\":3,\"v\":{\"a\":1}}", 1 },
	{ &asn_DEF_TB, "{\"id\":3,\"v\":{\"a\":1,\"b\":true}}", 0 },
	{ &asn_DEF_TB, "{\"id\":4,\"v\":{\"a\":5}}", 1 },
	{ &asn_DEF_TB, "{\"id\":4,\"v\":{\"a\":6}}", 0 },
	{ &asn_DEF_TB, "{\"id\":4,\"v\":{\"b\":true}}", 1 },
	{ &asn_DEF_TB, "{\"id\":4,\"v\":{\"b\":false}}", 0 },
	{ &asn_DEF_TB, "{\"id\":5,\"v\":[1,3]}", 1 },
	{ &asn_DEF_TB, "{\"id\":5,\"v\":[2]}", 0 },
	{ &asn_DEF_TB, "{\"id\":5,\"v\":[1,3,5]}", 0 },
	{ &asn_DEF_TB, "{\"id\":5,\"v\":[]}", 0 },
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
	/* random filling draws values which the checks permit */
	for(i = 0; i < 400; i++) {
		const asn_TYPE_descriptor_t *td =
			i & 1 ? &asn_DEF_TB : &asn_DEF_TA;
		void *st = 0;
		if(asn_random_fill(td, &st, 2000) == ARFILL_OK)
			assert(!asn_check_constraints(td, st, 0, 0));
		ASN_STRUCT_FREE(*td, st);
	}
	return 0;
}
