/*
 * CANONICAL-XER writes the root components of a SET in tag order and then the
 * extension additions in the order they are defined in (X.693 9.6.1, 9.6.2).
 * See 1713-set-cxer-order-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>

int
main() {
	const char *in = "<T><c>3</c><a>2</a><b>1</b></T>";
	const char *want = "<T><b>1</b><a>2</a><c>3</c></T>";
	T_t *st = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	char buf[128];

	rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_T, (void **)&st, in,
			strlen(in));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, &asn_DEF_T, st, buf,
				  sizeof(buf));
	assert(er.encoded > 0 && (size_t)er.encoded < sizeof(buf));
	buf[er.encoded] = '\0';
	printf("%s\n", buf);
	assert(strcmp(buf, want) == 0);
	ASN_STRUCT_FREE(asn_DEF_T, st);
	return 0;
}
