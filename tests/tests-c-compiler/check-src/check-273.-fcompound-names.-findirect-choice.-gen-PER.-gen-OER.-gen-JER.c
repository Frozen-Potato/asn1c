/*
 * A component relation constraint whose identifier is reached through the
 * CHOICE alternative that holds the open type ("@a.id", valid by X.682 10.14,
 * see 273-at-choice-alt-OK.asn1). The decoders of the CHOICE record the
 * alternative before they decode it: the selector of the open type reads the
 * CHOICE through the _asn_outer chain (X.682 10.10). The values are read from
 * JSON (the identifier 2 selects INTEGER 77, 1 selects BOOLEAN true), written
 * and read again in every codec, and compared by their JSON text and their
 * second encoding. An identifier that does not select the type of the value
 * is refused in XER, JER and by the constraint check.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <ChSub.h>
#include <ChDirect.h>
#include <ChExt.h>
#include <ChSet.h>
#include <ChDeep.h>
#include <ChNest.h>
#include <SeqCh.h>
#include <ChList.h>
#include <ChInList.h>
#include <ChLate.h>
#include <ChLateSet.h>
#include <ChLateExt.h>
#include <ChLateAdd.h>

struct ops {
	const char *name;
	asn_TYPE_descriptor_t *td;
	const char *j1;	/* id 1, BOOLEAN true */
	const char *j2;	/* id 2, INTEGER 77 */
	const char *bad;	/* id 1 with INTEGER 77 */
};

#define ROW(T, A, B, C) { #T, &asn_DEF_##T, A, B, C }
static const struct ops all_ops[] = {
	ROW(ChSub, "{\"a\":{\"id\":1,\"s\":{\"v\":true}}}",
	    "{\"a\":{\"id\":2,\"s\":{\"v\":77}}}",
	    "{\"a\":{\"id\":1,\"s\":{\"v\":77}}}"),
	ROW(ChDirect, "{\"a\":{\"id\":1,\"v\":true}}",
	    "{\"a\":{\"id\":2,\"v\":77}}", "{\"a\":{\"id\":1,\"v\":77}}"),
	ROW(ChExt, "{\"a\":{\"id\":1,\"s\":{\"v\":true}}}",
	    "{\"a\":{\"id\":2,\"s\":{\"v\":77}}}",
	    "{\"a\":{\"id\":1,\"s\":{\"v\":77}}}"),
	ROW(ChSet, "{\"a\":{\"id\":1,\"s\":{\"v\":true}}}",
	    "{\"a\":{\"id\":2,\"s\":{\"v\":77}}}",
	    "{\"a\":{\"id\":1,\"s\":{\"v\":77}}}"),
	ROW(ChDeep, "{\"a\":{\"id\":1,\"m\":{\"s\":{\"v\":true}}}}",
	    "{\"a\":{\"id\":2,\"m\":{\"s\":{\"v\":77}}}}",
	    "{\"a\":{\"id\":1,\"m\":{\"s\":{\"v\":77}}}}"),
	ROW(ChNest, "{\"x\":{\"a\":{\"id\":1,\"s\":{\"v\":true}}}}",
	    "{\"x\":{\"a\":{\"id\":2,\"s\":{\"v\":77}}}}",
	    "{\"x\":{\"a\":{\"id\":1,\"s\":{\"v\":77}}}}"),
	ROW(SeqCh, "{\"n\":true,\"c\":{\"a\":{\"id\":1,\"s\":{\"v\":true}}}}",
	    "{\"n\":true,\"c\":{\"a\":{\"id\":2,\"s\":{\"v\":77}}}}",
	    "{\"n\":true,\"c\":{\"a\":{\"id\":1,\"s\":{\"v\":77}}}}"),
	ROW(ChList,
	    "[{\"a\":{\"id\":1,\"s\":{\"v\":true}}},{\"b\":null}]",
	    "[{\"b\":null},{\"a\":{\"id\":2,\"s\":{\"v\":77}}},"
	    "{\"a\":{\"id\":1,\"s\":{\"v\":true}}}]",
	    "[{\"a\":{\"id\":2,\"s\":{\"v\":true}}}]"),
	ROW(ChInList, "{\"a\":{\"id\":1,\"l\":[{\"v\":true},{\"v\":false}]}}",
	    "{\"a\":{\"id\":2,\"l\":[{\"v\":77},{\"v\":5}]}}",
	    "{\"a\":{\"id\":1,\"l\":[{\"v\":true},{\"v\":5}]}}"),
	ROW(ChLate, "{\"a\":{\"s\":{\"v\":true},\"id\":1}}",
	    "{\"a\":{\"s\":{\"v\":77},\"id\":2}}",
	    "{\"a\":{\"s\":{\"v\":77},\"id\":1}}"),
	ROW(ChLateSet, "{\"a\":{\"s\":{\"v\":true},\"id\":1}}",
	    "{\"a\":{\"s\":{\"v\":77},\"id\":2}}",
	    "{\"a\":{\"s\":{\"v\":77},\"id\":1}}"),
	ROW(ChLateExt, "{\"a\":{\"s\":{\"v\":true},\"id\":1}}",
	    "{\"a\":{\"s\":{\"v\":77},\"id\":2}}",
	    "{\"a\":{\"s\":{\"v\":77},\"id\":1}}"),
	ROW(ChLateAdd, "{\"a\":{\"b\":true,\"s\":{\"v\":true},\"id\":1}}",
	    "{\"a\":{\"b\":true,\"s\":{\"v\":77},\"id\":2}}",
	    "{\"a\":{\"b\":true,\"s\":{\"v\":77},\"id\":1}}"),
};
#define NOPS (sizeof(all_ops) / sizeof(all_ops[0]))

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BER, ATS_BASIC_XER, ATS_JER, ATS_JER_MINIFIED
};
#define NALL (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

static void *
from_json(const struct ops *o, const char *json) {
	void *st = 0;
	asn_dec_rval_t rv =
	    asn_decode(0, ATS_JER, o->td, &st, json, strlen(json));
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*o->td, st);
		return 0;
	}
	return st;
}

static int
check_ok(const struct ops *o, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(o->td, st, err, &errlen) == 0;
}

static void
roundtrip(const struct ops *o, const char *json) {
	size_t s;
	void *st = from_json(o, json);
	asn_encode_to_new_buffer_result_t ref;
	if(!st) {
		fprintf(stderr, "%s: JSON decoder failed: %s\n", o->name, json);
		assert(0);
	}
	assert(check_ok(o, st));
	ref = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, o->td, st);
	assert(ref.buffer && ref.result.encoded > 0);
	for(s = 0; s < NALL; s++) {
		asn_encode_to_new_buffer_result_t er, e2, e3;
		void *back = 0;
		asn_dec_rval_t rv;
		er = asn_encode_to_new_buffer(0, all_syntaxes[s], o->td, st);
		if(!er.buffer || er.result.encoded <= 0) {
			fprintf(stderr, "%s: encoder failed (syntax %d): %s\n", o->name,
			        (int)all_syntaxes[s], json);
			assert(0);
		}
		rv = asn_decode(0, all_syntaxes[s], o->td, &back, er.buffer,
		                er.result.encoded);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: decoder failed (syntax %d): %s\n", o->name,
			        (int)all_syntaxes[s], json);
			assert(0);
		}
		assert(check_ok(o, back));
		e2 = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, o->td, back);
		assert(e2.buffer && e2.result.encoded == ref.result.encoded
		       && memcmp(e2.buffer, ref.buffer, (size_t)ref.result.encoded)
		              == 0);
		e3 = asn_encode_to_new_buffer(0, all_syntaxes[s], o->td, back);
		assert(e3.buffer && e3.result.encoded == er.result.encoded
		       && memcmp(e3.buffer, er.buffer, (size_t)er.result.encoded)
		              == 0);
		free(e2.buffer);
		free(e3.buffer);
		free(er.buffer);
		ASN_STRUCT_FREE(*o->td, back);
	}
	free(ref.buffer);
	ASN_STRUCT_FREE(*o->td, st);
}

/* the identifier selects BOOLEAN, the value is INTEGER 77 */
static void
refused(const struct ops *o) {
	void *st = from_json(o, o->bad);
	void *back = 0;
	asn_encode_to_new_buffer_result_t er;
	char *p, *q;
	asn_dec_rval_t rv;
	size_t len;

	assert(!st);

	/* The XER of the valid value with the identifier 2 changed to 1 */
	st = from_json(o, o->j2);
	assert(st);
	er = asn_encode_to_new_buffer(0, ATS_BASIC_XER, o->td, st);
	assert(er.buffer);
	len = (size_t)er.result.encoded;
	p = (char *)er.buffer;
	q = strstr(p, "<id>2</id>");
	assert(q);
	q[4] = '1';
	rv = asn_decode(0, ATS_BASIC_XER, o->td, &back, p, len);
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*o->td, back);
	free(er.buffer);
	ASN_STRUCT_FREE(*o->td, st);
}

int
main(void) {
	size_t i;
	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		roundtrip(o, o->j1);
		roundtrip(o, o->j2);
		refused(o);
	}
	printf("Ok\n");
	return 0;
}
