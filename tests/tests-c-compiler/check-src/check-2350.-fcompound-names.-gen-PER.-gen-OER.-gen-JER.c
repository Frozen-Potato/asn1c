/*
 * A component relation on a component of a defined type of a type field which
 * has a table constraint, Val ::= CL.&Type ({S}), `v Val ({S}{@id})`
 * (KNOWN-ISSUES row 836): both hold (X.680 49.1, X.682 10.21) and the
 * relation selects the type. The octets are made by hand from X.690, X.691 and
 * X.696, the same as for CL.&Type ({S}{@id}) written in place.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <DRelOne.h>
#include <DRelTag.h>
#include <DRelList.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *der, *aper, *uper, *oer, *jer; /* jer: the text */
} cases[] = {
	{ &asn_DEF_DRelOne, "3008800102a103160178", "800102020178",
	  "80810100f800",
	  "800102020178",
	  "{\"id\":2,\"v\":\"x\"}" },
	{ &asn_DEF_DRelOne, "3003800102", "000102", 0,
	  "000102",
	  "{\"id\":2}" },
	{ &asn_DEF_DRelTag, "3008a5030101ff020101", "01800101", "01800101",
	  "01ff0101",
	  "{\"v\":true,\"id\":1}" },
	{ &asn_DEF_DRelList, "300b800101a1060101ff010100",
	  "01010201800100", "01010201800100",
	  "0101010201ff0100",
	  "{\"id\":1,\"l\":[true,false]}" },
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

static void
same(const asn_TYPE_descriptor_t *td, const void *st,
	 enum asn_transfer_syntax syntax, const char *hex) {
	unsigned char want[64], got[64];
	size_t n = from_hex(hex, want), i;
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, st, got,
											 sizeof(got));
	printf("%s %d: ", td->name, (int)syntax);
	for(i = 0; er.encoded > 0 && i < (size_t)er.encoded; i++)
		printf("%02x", got[i]);
	printf(" want %s\n", hex);
	assert(er.encoded == (ssize_t)n);
	assert(memcmp(got, want, n) == 0);
}

/* X.697 41: an open type value is the encoding of the value it holds */
static void
jer(const asn_TYPE_descriptor_t *td, const void *st, const char *want,
	const char *der) {
	char got[128];
	void *back = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_JER_MINIFIED, td, st, got,
											 sizeof(got));
	assert(er.encoded == (ssize_t)strlen(want));
	assert(!memcmp(got, want, strlen(want)));
	rv = asn_decode(0, ATS_JER_MINIFIED, td, &back, want, strlen(want));
	assert(rv.code == RC_OK);
	same(td, back, ATS_DER, der);
	ASN_STRUCT_FREE(*td, back);
}

int
main() {
	size_t c, s;
	for(c = 0; c < sizeof(cases) / sizeof(cases[0]); c++) {
		const asn_TYPE_descriptor_t *td = cases[c].td;
		const struct { enum asn_transfer_syntax syntax; const char *hex; }
			forms[] = { { ATS_DER, cases[c].der },
						{ ATS_ALIGNED_CANONICAL_PER, cases[c].aper },
						{ ATS_UNALIGNED_CANONICAL_PER, cases[c].uper },
						{ ATS_CANONICAL_XER, 0 },
						{ ATS_CANONICAL_OER, cases[c].oer } };
		unsigned char der[64];
		size_t der_size = from_hex(cases[c].der, der);
		void *st = 0;
		asn_dec_rval_t rv = ber_decode(0, td, &st, der, der_size);
		assert(rv.code == RC_OK && rv.consumed == der_size);

		for(s = 0; s < sizeof(forms) / sizeof(forms[0]); s++) {
			unsigned char buf[256];
			void *back = 0;
			asn_enc_rval_t er;
			if(forms[s].hex) same(td, st, forms[s].syntax, forms[s].hex);
			/* decoded again, it is the same value */
			er = asn_encode_to_buffer(0, forms[s].syntax, td, st, buf,
									  sizeof(buf));
			assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
			rv = asn_decode(0, forms[s].syntax, td, &back, buf, er.encoded);
			assert(rv.code == RC_OK);
			same(td, back, ATS_DER, cases[c].der);
			ASN_STRUCT_FREE(*td, back);
		}
		jer(td, st, cases[c].jer, cases[c].der);
		ASN_STRUCT_FREE(*td, st);
	}
	return 0;
}
