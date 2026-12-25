/*
 * DER, UPER, APER, OER and XER of types which COMPONENTS OF copies with the
 * "..." and the extension additions written inside them (KNOWN-ISSUES row
 * 717), with a value of the root and one of an addition. The octets are made
 * by hand from X.690, X.691 and X.696.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <SE.h>
#include <SC.h>
#include <SS.h>
#include <ST.h>
#include <SD.h>
#include <SX.h>
#include <SP.h>
#include <SR.h>

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER
};

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *xer;
	const char *hex[4];
} cases[] = {
	{ &asn_DEF_SE, "<SE><e><a/></e></SE>",
		{ "3003800100", "00", "00", "00" } },
	{ &asn_DEF_SE, "<SE><e><b/></e></SE>",
		{ "3003800101", "80", "80", "01" } },
	{ &asn_DEF_SC, "<SC><c><x></x></c></SC>",
		{ "3004a0028000", "00", "00", "80" } },
	{ &asn_DEF_SC, "<SC><c><y><true/></y></c></SC>",
		{ "3005a0038101ff", "800180", "800180", "8101ff" } },
	{ &asn_DEF_SS, "<SS><s><m>7</m></s></SS>",
		{ "3005a003800107", "0380", "0007", "0007" } },
	{ &asn_DEF_SS, "<SS><s><m>7</m><n><true/></n></s></SS>",
		{ "3008a0068001078101ff", "838080c000", "8007010180",
		  "800702078001ff" } },
	{ &asn_DEF_ST, "<ST><t><p>7</p><r><true/></r></t></ST>",
		{ "3008a0068001078101ff", "03c0", "000780", "0007ff" } },
	{ &asn_DEF_ST, "<ST><t><p>7</p><q><true/></q><r><true/></r></t></ST>",
		{ "300ba0098001078201ff8101ff", "83c0406000", "800780800180",
		  "8007ff02078001ff" } },
	{ &asn_DEF_SD,
		"<SD><d><l><SEQUENCE><m></m></SEQUENCE></l></d></SD>",
		{ "3008a006a00430028000", "0100", "0100", "010100" } },
	{ &asn_DEF_SD,
		"<SD><d><l><SEQUENCE><m></m><v>7</v></SEQUENCE></l></d></SD>",
		{ "300ba009a00730058000810107", "0180808380", "0180800107",
		  "0101800207800107" } },
	{ &asn_DEF_SX, "<SX><s><m>7</m></s></SX>",
		{ "3005a003020107", "0380", "0007", "0007" } },
	{ &asn_DEF_SX, "<SX><s><m>7</m><n><true/></n></s></SX>",
		{ "3008a0060201070101ff", "838080c000", "8007010180",
		  "800702078001ff" } },
	{ &asn_DEF_SR, "<SR><p><v><true/></v></p></SR>",
		{ "3007a005a0030101ff", "80", "80", "ff" } },
	/* Only the round trip */
	{ &asn_DEF_SP, "<SP><s><m></m><p><v><true/></v></p></s></SP>",
		{ 0, 0, 0, 0 } }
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
	size_t i, j;

	setvbuf(stdout, 0, _IONBF, 0);
	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		const asn_TYPE_descriptor_t *td = cases[i].td;
		void *st = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &st,
			cases[i].xer, strlen(cases[i].xer));
		if(rv.code != RC_OK) {
			printf("%s: XER not decoded: %s\n", td->name, cases[i].xer);
			failures++;
			ASN_STRUCT_FREE(*td, st);
			continue;
		}
		for(j = 0; j < 4; j++) {
			unsigned char want[64], got[64];
			asn_enc_rval_t er;
			size_t n, k;
			void *back = 0;
			er = asn_encode_to_buffer(0, syntax[j], td, st, got, sizeof(got));
			if(cases[i].hex[j]) {
				n = from_hex(cases[i].hex[j], want);
			} else {
				assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(got));
				n = (size_t)er.encoded;
				memcpy(want, got, n);
			}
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
