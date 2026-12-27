/*
 * Several open types over one object set with types written in place were
 * refused as a name clash without -fcompound-names (KNOWN-ISSUES row 702).
 * Both headers are included here. The octets are made by hand from X.690,
 * X.691, X.693, X.696 and X.697.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <ShAltTwo.h>
#include <ShAltOne.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *der, *per, *oer, *xer, *jer;
} cases[] = {
	{ &asn_DEF_ShAltTwo,
	  "3017800101a1083006800105810101a2083006800106810100",
	  "01010301058003010600", "01010301050103010600",
	  "<ShAltTwo><id>1</id><a><SEQUENCE><d>5</d><g><y/></g></SEQUENCE></a>"
	  "<b><SEQUENCE><d>6</d><g><x/></g></SEQUENCE></b></ShAltTwo>",
	  "{\"id\":1,\"a\":{\"d\":5,\"g\":\"y\"},\"b\":{\"d\":6,\"g\":\"x\"}}" },
	{ &asn_DEF_ShAltTwo,
	  "300d800102a1038001ffa203800100",
	  "010201800100", "01020280ff028000",
	  "<ShAltTwo><id>2</id><a><CHOICE><r><true/></r></CHOICE></a>"
	  "<b><CHOICE><r><false/></r></CHOICE></b></ShAltTwo>",
	  "{\"id\":2,\"a\":{\"r\":true},\"b\":{\"r\":false}}" },
	{ &asn_DEF_ShAltOne,
	  "300d800101a1083006800105810101",
	  "010103010580", "010103010501",
	  "<ShAltOne><id>1</id><c><SEQUENCE><d>5</d><g><y/></g></SEQUENCE></c>"
	  "</ShAltOne>",
	  "{\"id\":1,\"c\":{\"d\":5,\"g\":\"y\"}}" },
};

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
	size_t c, s;
	for(c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
		const struct { enum asn_transfer_syntax syntax; const char *text; }
			forms[] = { { ATS_DER, cases[c].der },
						{ ATS_ALIGNED_CANONICAL_PER, cases[c].per },
						{ ATS_UNALIGNED_CANONICAL_PER, cases[c].per },
						{ ATS_CANONICAL_OER, cases[c].oer },
						{ ATS_CANONICAL_XER, cases[c].xer },
						{ ATS_JER_MINIFIED, cases[c].jer } };
		for(s = 0; s < sizeof(forms) / sizeof(forms[0]); s++) {
			unsigned char want[256], got[256];
			size_t n;
			void *st = 0;
			asn_dec_rval_t rv;
			asn_enc_rval_t er;
			if(s < 4) {
				n = from_hex(forms[s].text, want);
			} else {
				n = strlen(forms[s].text);
				memcpy(want, forms[s].text, n);
			}
			printf("%s %d %s\n", cases[c].td->name, (int)forms[s].syntax,
				   forms[s].text);
			rv = asn_decode(0, forms[s].syntax, cases[c].td, &st, want, n);
			assert(rv.code == RC_OK && rv.consumed == n);
			assert(asn_check_constraints(cases[c].td, st, 0, 0) == 0);
			er = asn_encode_to_buffer(0, forms[s].syntax, cases[c].td, st,
									  got, sizeof(got));
			assert(er.encoded == (ssize_t)n && !memcmp(got, want, n));
			ASN_STRUCT_FREE(*cases[c].td, st);
		}
	}
	return 0;
}
