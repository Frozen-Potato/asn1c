/*
 * A value set type used as a type has a C type of its own, and is encoded
 * as the type written with a subtype constraint (X.680 16.8).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <BySet.h>
#include <ByType.h>
#include <Vs.h>
#include <Narrow.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
	ATS_BASIC_OER, ATS_JER_MINIFIED};
/* (not XER: the elements of a list are named after their type) */

static size_t
encode(const asn_TYPE_descriptor_t *td, const void *sptr,
       enum asn_transfer_syntax ats, unsigned char *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, sptr, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return er.encoded;
}

static int
check(const asn_TYPE_descriptor_t *td, const void *sptr) {
	char err[200];
	size_t len = sizeof(err);
	return asn_check_constraints(td, sptr, err, &len);
}

int
main() {
	unsigned char a[2048], b[2048];
	asn_int_t one = 1, three = 3;
	size_t i;
	int k, filled;

	assert(check(&asn_DEF_Vs, &one) == 0);
	assert(check(&asn_DEF_Vs, &three) != 0);
	assert(check(&asn_DEF_Narrow, &one) == 0);
	assert(check(&asn_DEF_Narrow, &three) != 0);

	for(k = 0, filled = 0; k < 200; k++) {
		void *value = 0;
		if(asn_random_fill(&asn_DEF_BySet, &value, 64) != 0) continue;
		filled++;
		assert(value);
		assert(check(&asn_DEF_BySet, value) == 0);
		for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
			void *other = 0;
			size_t n, m;
			asn_dec_rval_t rv;
			enum asn_transfer_syntax ats = syntaxes[i];

			n = encode(&asn_DEF_BySet, value, ats, a, sizeof(a));
			rv = asn_decode(0, ats, &asn_DEF_ByType, &other, a, n);
			assert(rv.code == RC_OK);
			assert(check(&asn_DEF_ByType, other) == 0);
			m = encode(&asn_DEF_ByType, other, ats, b, sizeof(b));
			assert(n == m);
			assert(memcmp(a, b, n) == 0);
			ASN_STRUCT_FREE(asn_DEF_ByType, other);
		}
		ASN_STRUCT_FREE(asn_DEF_BySet, value);
	}
	assert(filled > 100);

	return 0;
}
