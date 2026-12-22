/*
 * Object types whose C names are over 400 characters: the object set table
 * names the member's descriptor in full, and the constraint functions have the
 * names that the descriptor refers to (KNOWN-ISSUES row 595).
 * See 1663-object-set-long-name-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Long.h>

int
main(void) {
	static const enum asn_transfer_syntax syntaxes[] = {
		ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_XER };
	static const char *values[] = {
		"<Long><id>1</id><v><INTEGER>4294967295</INTEGER></v></Long>",
		"<Long><id>2</id><v><REAL>1.5E0</REAL></v></Long>" };
	size_t i, k;

	for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
		Long_t *s = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_CANONICAL_XER,
			&asn_DEF_Long, (void **)&s, values[i], strlen(values[i]));
		assert(rv.code == RC_OK);
		for(k = 0; k < sizeof(syntaxes) / sizeof(syntaxes[0]); k++) {
			unsigned char buf[256], xer[256];
			Long_t *d = 0;
			asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[k],
				&asn_DEF_Long, s, buf, sizeof(buf));
			assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
			rv = asn_decode(0, syntaxes[k], &asn_DEF_Long,
				(void **)&d, buf, er.encoded);
			assert(rv.code == RC_OK);
			er = asn_encode_to_buffer(0, ATS_CANONICAL_XER,
				&asn_DEF_Long, d, xer, sizeof(xer));
			assert(er.encoded == (ssize_t)strlen(values[i]));
			assert(!memcmp(xer, values[i], er.encoded));
			ASN_STRUCT_FREE(asn_DEF_Long, d);
		}
		ASN_STRUCT_FREE(asn_DEF_Long, s);
	}

	return 0;
}
