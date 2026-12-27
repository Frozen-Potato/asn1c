/*
 * The id of an open type is read through components with names longer than
 * any fixed buffer: both ids of the set are decoded in every encoding.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <SelCut.h>
#include <SelPath.h>
#include <SelSibling.h>
#include <SelList.h>

static void
check(const asn_TYPE_descriptor_t *td, const char *hex) {
	static const enum asn_transfer_syntax syntax[] = {
		ATS_ALIGNED_CANONICAL_PER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_JER_MINIFIED, ATS_DER };
	unsigned char der[64];
	/* the names are in JER */
	static unsigned char got[8192], again[8192];
	size_t n = 0, s;
	void *st = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	for(; *hex; hex += 2) {
		unsigned x;
		assert(sscanf(hex, "%2x", &x) == 1);
		der[n++] = (unsigned char)x;
	}
	rv = asn_decode(0, ATS_DER, td, &st, der, n);
	assert(rv.code == RC_OK && rv.consumed == n);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	for(s = 0; s < sizeof(syntax) / sizeof(syntax[0]); s++) {
		void *back = 0;
		er = asn_encode_to_buffer(0, syntax[s], td, st, got, sizeof(got));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(got));
		rv = asn_decode(0, syntax[s], td, &back, got, er.encoded);
		assert(rv.code == RC_OK && rv.consumed == (size_t)er.encoded);
		er = asn_encode_to_buffer(0, ATS_DER, td, back, again, sizeof(again));
		assert(er.encoded == (ssize_t)n && !memcmp(again, der, n));
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main() {
	/* the second component's id selects the type, not the first one's */
	check(&asn_DEF_SelCut, "300fa003800101a103800102a203020105");
	check(&asn_DEF_SelCut, "300fa003800102a103800101a2030101ff");
	check(&asn_DEF_SelPath, "300aa003800101a1030101ff");
	check(&asn_DEF_SelPath, "300aa003800102a103020105");
	check(&asn_DEF_SelSibling, "3008800101a1030101ff");
	check(&asn_DEF_SelSibling, "3008800102a103020105");
	check(&asn_DEF_SelList, "30143008800101a1030101ff3008800102a103020105");
	return 0;
}
