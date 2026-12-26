/*
 * One value set given to two parameterized types: the two specializations
 * have names of their own (refused before with "Name clashes").
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <W.h>
#include <X.h>

/* The canonical XML of the value read from `in` is `want`; reading that, and
 * the basic XML, gives the same DER */
static void
xml(const asn_TYPE_descriptor_t *td, const char *in, const char *want) {
	const enum asn_transfer_syntax syn[] = { ATS_CANONICAL_XER, ATS_BASIC_XER, ATS_DER };
	unsigned char out[3][1024], again[1024];
	ssize_t len[3];
	void *p = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &p, in, strlen(in));
	int i;

	if(rv.code != RC_OK) fprintf(stderr, "%s: cannot read %s\n", td->name, in);
	assert(rv.code == RC_OK);
	for(i = 0; i < 3; i++) {
		asn_enc_rval_t er = asn_encode_to_buffer(0, syn[i], td, p, out[i], sizeof(out[i]));
		assert(er.encoded > 0 && (size_t)er.encoded < sizeof(out[i]));
		len[i] = er.encoded;
	}
	if((size_t)len[0] != strlen(want) || memcmp(out[0], want, len[0])) {
		fprintf(stderr, "%s: %.*s, not %s\n", td->name, (int)len[0], out[0], want);
		assert(!"XML");
	}
	ASN_STRUCT_FREE(*td, p);
	for(i = 0; i < 2; i++) {
		asn_enc_rval_t er;
		p = 0;
		rv = asn_decode(0, ATS_BASIC_XER, td, &p, out[i], len[i]);
		assert(rv.code == RC_OK);
		er = asn_encode_to_buffer(0, ATS_DER, td, p, again, sizeof(again));
		assert(er.encoded == len[2] && !memcmp(again, out[2], len[2]));
		ASN_STRUCT_FREE(*td, p);
	}
}

int
main() {
	xml(&asn_DEF_W, "<W><Shp><r>1</r></Shp></W>",
		"<W><Shp><r>1</r></Shp></W>");
	xml(&asn_DEF_X, "<X><Shp><r>1</r></Shp></X>",
		"<X><Shp><r>1</r></Shp></X>");
	return 0;
}
