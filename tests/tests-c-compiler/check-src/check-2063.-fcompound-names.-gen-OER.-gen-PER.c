/*
 * DER, UPER, APER, OER and XER of types which COMPONENTS OF copies from a
 * module with other defaults (KNOWN-ISSUES rows 685, 686 and 687). The
 * octets are made by hand from X.690, X.691 and X.696.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <S686.h>
#include <S685r.h>
#include <S685.h>
#include <S685z.h>
#include <S687.h>
#include <S687b.h>
#include <S687c.h>
#include <SET687.h>
#include <G687.h>

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER
};

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *xer;
	const char *hex[4];
} cases[] = {
	/* m is not tagged automatically: 02, not 80 */
	{ &asn_DEF_S686, "<S686><x><m>7</m></x></S686>",
		{ "3005a003020107", "07", "07", "07" } },
	/* s is extensible, S685r is not */
	{ &asn_DEF_S685r, "<S685r><s><m>7</m></s></S685r>",
		{ "3005a003800107", "0380", "0007", "0007" } },
	/* S685 is extensible, the CHOICE is not */
	{ &asn_DEF_S685, "<S685><c><o><true/></o></c></S685>",
		{ "3007a005a1030101ff", "60", "60", "0081ff" } },
	/* The "..." written in z stays */
	{ &asn_DEF_S685z, "<S685z><z><m>7</m></z></S685z>",
		{ "3005a003020107", "01c0", "0007", "000007" } },
	/* b is [0] */
	{ &asn_DEF_S687, "<S687><a></a><b>7</b></S687>",
		{ "30058500800107", "07", "07", "07" } },
	{ &asn_DEF_S687b, "<S687b><a></a><b>7</b></S687b>",
		{ "30058500800107", "07", "07", "07" } },
	{ &asn_DEF_S687c, "<S687c><a></a><c><true/></c><b>7</b></S687c>",
		{ "300885008001ff810107", "8380", "8007", "ff07" } },
	{ &asn_DEF_SET687, "<SET687><a></a><b>7</b></SET687>",
		{ "31058001078500", "07", "07", "07" } },
	{ &asn_DEF_G687, "<G687><a></a><b>7</b></G687>",
		{ "30058500800107", 0, 0, 0 } }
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

static int failures;

int
main() {
	setvbuf(stdout, 0, _IONBF, 0);
	size_t i, j;

	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		const asn_TYPE_descriptor_t *td = cases[i].td;
		void *st = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &st,
			cases[i].xer, strlen(cases[i].xer));
		if(rv.code != RC_OK) {
			printf("%s: XER not decoded\n", td->name);
			failures++;
			ASN_STRUCT_FREE(*td, st);
			continue;
		}
		for(j = 0; j < 4; j++) {
			unsigned char want[64], got[64];
			asn_enc_rval_t er;
			size_t n, k;
			void *back = 0;
			if(!cases[i].hex[j]) continue;
			n = from_hex(cases[i].hex[j], want);
			er = asn_encode_to_buffer(0, syntax[j], td, st, got, sizeof(got));
			if(er.encoded != (ssize_t)n || memcmp(got, want, n)) {
				printf("%s: syntax %zu: got ", td->name, j);
				for(k = 0; er.encoded > 0 && k < (size_t)er.encoded; k++)
					printf("%02x", got[k]);
				printf(", want %s\n", cases[i].hex[j]);
				failures++;
			}
			rv = asn_decode(0, syntax[j], td, &back, want, n);
			if(rv.code != RC_OK || rv.consumed != n
			   || td->op->compare_struct(td, st, back)) {
				printf("%s: syntax %zu: %s not decoded (%d)\n", td->name, j,
					cases[i].hex[j], (int)rv.code);
				failures++;
			}
			ASN_STRUCT_FREE(*td, back);
		}
		ASN_STRUCT_FREE(*td, st);
	}

	assert(failures == 0);
	return 0;
}
