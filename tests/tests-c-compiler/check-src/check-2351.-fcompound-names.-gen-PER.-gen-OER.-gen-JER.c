/*
 * A table constraint and then a component relation written in place,
 * `v CL.&Type ({S}) ({S}{@id})` (KNOWN-ISSUES row 836): the relation selects
 * the type. The octets are made by hand from X.690, X.691 and X.696.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <TwoCtOne.h>

static size_t
from_hex(const char *hex, unsigned char *out) {
	size_t n = 0;
	for(; *hex; hex += 2) {
		unsigned x;
		assert(sscanf(hex, "%2x", &x) == 1);
		out[n++] = (unsigned char)x;
	}
	return n;
}

int
main() {
	static const struct {
		const char *der, *per, *oer, *jer;
	} cases[] = {
		{ "3008800101a1030101ff", "01010180", "010101ff",
		  "{\"id\":1,\"v\":true}" },
		{ "3008800102a103020105", "0102020105", "0102020105",
		  "{\"id\":2,\"v\":5}" },
	};
	size_t c, s;
	for(c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
		const struct { enum asn_transfer_syntax syntax; const char *hex; }
			forms[] = { { ATS_DER, cases[c].der },
						{ ATS_ALIGNED_CANONICAL_PER, cases[c].per },
						{ ATS_UNALIGNED_CANONICAL_PER, cases[c].per },
						{ ATS_CANONICAL_OER, cases[c].oer } };
		for(s = 0; s < sizeof(forms) / sizeof(forms[0]); s++) {
			unsigned char want[32], got[32];
			size_t n = from_hex(forms[s].hex, want);
			void *st = 0;
			asn_dec_rval_t rv = asn_decode(0, forms[s].syntax,
										   &asn_DEF_TwoCtOne, &st, want, n);
			asn_enc_rval_t er;
			printf("%d %s\n", (int)forms[s].syntax, forms[s].hex);
			assert(rv.code == RC_OK && rv.consumed == n);
			er = asn_encode_to_buffer(0, forms[s].syntax, &asn_DEF_TwoCtOne,
									  st, got, sizeof(got));
			assert(er.encoded == (ssize_t)n && !memcmp(got, want, n));
			ASN_STRUCT_FREE(asn_DEF_TwoCtOne, st);
		}
		{
			char got[64];
			size_t n = strlen(cases[c].jer);
			void *st = 0;
			asn_dec_rval_t rv = asn_decode(0, ATS_JER_MINIFIED,
				&asn_DEF_TwoCtOne, &st, cases[c].jer, n);
			asn_enc_rval_t er;
			assert(rv.code == RC_OK);
			er = asn_encode_to_buffer(0, ATS_JER_MINIFIED, &asn_DEF_TwoCtOne,
									  st, got, sizeof(got));
			assert(er.encoded == (ssize_t)n && !memcmp(got, cases[c].jer, n));
			ASN_STRUCT_FREE(asn_DEF_TwoCtOne, st);
		}
	}
	return 0;
}
