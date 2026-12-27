/*
 * A REAL whose single values are base 10 and base 2 values: 1.5 of
 * (1.5 | z) is the base 10 value (X.680 21.8) and is written in base 10 by
 * DER, PER and OER (X.690 8.5.4, 11.3.2), z in base 2 as before. The octets
 * are made by hand. In JER the base 10 value is the object of X.697 23.1.5.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <MixA.h>
#include <MixActual.h>
#include <MixAlias.h>
#include <MixField.h>
#include <MixInner.h>
#include <MixList.h>
#include <MixMembers.h>
#include <MixOf.h>
#include <MixOpen.h>
#include <MixSame.h>
#include <MixSerial.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *jer;	/* the value given */
	const char *der;
	const char *per;	/* also OER, of a REAL alone */
	const char *jer_out;
} rows[] = {
	{ &asn_DEF_MixA, "1.5", "09070331352e452d31", "070331352e452d31", "{\"base10Value\":1.5}" },
	{ &asn_DEF_MixA, "0.625", "090380fd05", "0380fd05", "0.625" },
	{ &asn_DEF_MixAlias, "1.5", "09070331352e452d31", "070331352e452d31", "{\"base10Value\":1.5}" },
	{ &asn_DEF_MixAlias, "0.625", "090380fd05", "0380fd05", "0.625" },
	{ &asn_DEF_MixSerial, "1.5", "09070331352e452d31", "070331352e452d31", "{\"base10Value\":1.5}" },
	{ &asn_DEF_MixSerial, "0.625", "090380fd05", "0380fd05", "0.625" },
	{ &asn_DEF_MixList, "1.5", "09070331352e452d31", "070331352e452d31", "{\"base10Value\":1.5}" },
	{ &asn_DEF_MixList, "0.1", "090603312e452d31", "0603312e452d31", "{\"base10Value\":0.1}" },
	{ &asn_DEF_MixList, "-2.5", "0908032d32352e452d31", "08032d32352e452d31", "{\"base10Value\":-2.5}" },
	{ &asn_DEF_MixList, "-0.625", "0903c0fd05", "03c0fd05", "-0.625" },
	{ &asn_DEF_MixList, "0", "0900", "00", "0.0" },
	{ &asn_DEF_MixList, "\"INF\"", "090140", "0140", "\"INF\"" },
	{ &asn_DEF_MixSame, "1.5", "090380ff03", "0380ff03", "1.5" },
	{ &asn_DEF_MixMembers, "{\"a\":1.5,\"b\":0.625,\"c\":1.5}", "301780070331352e452d31810380fd0582070331352e452d31", 0, 0 },
	{ &asn_DEF_MixMembers, "{\"a\":0.625,\"b\":1.5,\"c\":0.625,\"d\":0.625}", "3018800380fd0581070331352e452d31820380fd05830380fd05", 0, 0 },
	{ &asn_DEF_MixMembers, "{\"a\":1.5,\"b\":1.5,\"c\":1.5,\"d\":1.5}", "301b80070331352e452d3181070331352e452d3182070331352e452d31", 0, 0 },
	{ &asn_DEF_MixOf, "[1.5,0.625]", "300e09070331352e452d31090380fd05", 0, 0 },
	{ &asn_DEF_MixActual, "{\"v\":1.5}", "300980070331352e452d31", 0, 0 },
	{ &asn_DEF_MixActual, "{\"v\":0.625}", "3005800380fd05", 0, 0 },
	{ &asn_DEF_MixInner, "{\"w\":{\"r\":1.5,\"s\":1.5}}", "3010a00e80070331352e452d31810380ff03", 0, 0 },
	{ &asn_DEF_MixOpen, "{\"id\":1,\"v\":1.5}", "300e800101a10909070331352e452d31", 0, 0 },
	{ &asn_DEF_MixOpen, "{\"id\":2,\"v\":1.5}", "300e800102a10909070331352e452d31", 0, 0 },
	{ &asn_DEF_MixOpen, "{\"id\":2,\"v\":0.625}", "300a800102a105090380fd05", 0, 0 },
	{ &asn_DEF_MixField, "{\"r\":1.5}", "300980070331352e452d31", 0, 0 },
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
octets(const asn_TYPE_descriptor_t *td, const void *st,
	   enum asn_transfer_syntax syntax, const char *hex) {
	unsigned char want[128], got[128];
	size_t n = from_hex(hex, want);
	asn_enc_rval_t er =
		asn_encode_to_buffer(0, syntax, td, st, got, sizeof(got));
	void *back = 0;
	asn_dec_rval_t rv;
	assert(er.encoded == (ssize_t)n && !memcmp(got, want, n));
	rv = asn_decode(0, syntax, td, &back, got, n);
	assert(rv.code == RC_OK && rv.consumed == n);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, back);
}

int
main() {
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const asn_TYPE_descriptor_t *td = rows[i].td;
		void *st = 0;
		asn_dec_rval_t rv;
		printf("%s %s\n", td->name, rows[i].jer);
		rv = asn_decode(0, ATS_JER_MINIFIED, td, &st, rows[i].jer,
						strlen(rows[i].jer));
		assert(rv.code == RC_OK);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		octets(td, st, ATS_DER, rows[i].der);
		if(rows[i].per) {
			octets(td, st, ATS_ALIGNED_CANONICAL_PER, rows[i].per);
			octets(td, st, ATS_UNALIGNED_CANONICAL_PER, rows[i].per);
			octets(td, st, ATS_CANONICAL_OER, rows[i].per);
		}
		if(rows[i].jer_out) {
			char got[128];
			asn_enc_rval_t er = asn_encode_to_buffer(
				0, ATS_JER_MINIFIED, td, st, got, sizeof(got));
			assert(er.encoded == (ssize_t)strlen(rows[i].jer_out)
				   && !memcmp(got, rows[i].jer_out, er.encoded));
		}
		ASN_STRUCT_FREE(*td, st);
	}
	/* 1.5 received in base 2 is taken as before and written in base 10 */
	{
		static const unsigned char base2[] = { 0x09, 0x03, 0x80, 0xff, 0x03 };
		void *st = 0;
		asn_dec_rval_t rv = ber_decode(0, &asn_DEF_MixA, &st, base2,
									   sizeof(base2));
		assert(rv.code == RC_OK);
		octets(&asn_DEF_MixA, st, ATS_DER, "09070331352e452d31");
		ASN_STRUCT_FREE(asn_DEF_MixA, st);
	}
	/*
	 * So is the base 2 form for the DEFAULT 1.5 of d: it counts as the
	 * default value, which DER omits (X.690 11.5).
	 */
	{
		unsigned char in[64];
		size_t n = from_hex("301c80070331352e452d31810380fd0582070331352e452d31830380ff03", in);
		void *st = 0;
		asn_dec_rval_t rv =
			ber_decode(0, &asn_DEF_MixMembers, &st, in, n);
		assert(rv.code == RC_OK && rv.consumed == n);
		octets(&asn_DEF_MixMembers, st, ATS_DER,
			   "301780070331352e452d31810380fd0582070331352e452d31");
		ASN_STRUCT_FREE(asn_DEF_MixMembers, st);
	}
	return 0;
}
