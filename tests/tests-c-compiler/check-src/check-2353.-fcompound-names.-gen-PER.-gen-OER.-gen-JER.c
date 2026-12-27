/*
 * A type written in an object set and a component of a type which uses the
 * set had static functions of one name, and the C did not compile
 * (KNOWN-ISSUES row 644). The octets are made by hand from X.690, X.691 and
 * X.696. StatTwo, with INSTANCE OF in the set, differs in DER only, by the tag
 * [UNIVERSAL 8] of that type (X.681 Annex C).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <StatOne.h>
#include <StatTwo.h>
#include <StatThree.h>
#include <StatLong.h>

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

/*
 * a and the type written in the object have components of one name with
 * other constraints (the ids 1.3.0 and 1.3.7, n of 0..5 and 0..10): each
 * checks its own. `id_a` and `id_in` are put in after decoding, as a
 * decoder takes no id which is not of the set.
 */
static void
limit(unsigned id_a, unsigned n_a, unsigned id_in, unsigned n_in, int ok) {
	char hex[128];
	unsigned char der[64];
	StatThree_t *st = 0;
	asn_dec_rval_t rv;
	size_t n;
	sprintf(hex, "3024300c06022b00a0030101ff8101%02x"
				 "301406022b02a00e300c06022b07a0030101ff8101%02x", n_a, n_in);
	n = from_hex(hex, der);
	rv = ber_decode(0, &asn_DEF_StatThree, (void **)&st, der, n);
	assert(rv.code == RC_OK && rv.consumed == n);
	st->a.type_id.buf[st->a.type_id.size - 1] = id_a;
	st->b.value.choice
		.SEQUENCE_type_id_STATCL_id_StatOther_value_0_STATCL_Type_StatOther_type_id_n_1_INTEGER_0_10_
		.type_id.buf[1] = id_in;
	printf("%u %u %u %u\n", id_a, n_a, id_in, n_in);
	assert((asn_check_constraints(&asn_DEF_StatThree, st, 0, 0) == 0) == ok);
	ASN_STRUCT_FREE(asn_DEF_StatThree, st);
}

/*
 * The components of StatLong and of the type written in its object set have
 * names of 422 characters which differ in the last one: each of the four
 * checks its own range.
 */
static void
long_names(unsigned a1, unsigned a2, unsigned b1, unsigned b2, int ok) {
	char hex[160];
	unsigned char der[80];
	StatLong_t *st = 0;
	asn_dec_rval_t rv;
	size_t n;
	sprintf(hex, "3021300f06022b00a0030101ff8101%02x8201%02x"
				 "300e06022b02a00830068001%02x8101%02x", a1, a2, b1, b2);
	n = from_hex(hex, der);
	rv = ber_decode(0, &asn_DEF_StatLong, (void **)&st, der, n);
	assert(rv.code == RC_OK && rv.consumed == n);
	printf("%u %u %u %u\n", a1, a2, b1, b2);
	assert((asn_check_constraints(&asn_DEF_StatLong, st, 0, 0) == 0) == ok);
	ASN_STRUCT_FREE(asn_DEF_StatLong, st);
}

int
main() {
	static const struct {
		enum asn_transfer_syntax syntax;
		const char *hex, *instance; /* of StatTwo, if it differs */
	} forms[] = {
		{ ATS_DER, "301e300906022b00a0030101ff"
				   "301106022b02a00b300906022b00a0030101ff",
		  "301e300906022b00a0030101ff"
				   "301106022b02a00b280906022b00a0030101ff" },
		{ ATS_ALIGNED_CANONICAL_PER, "022b000180022b0205022b000180", 0 },
		{ ATS_UNALIGNED_CANONICAL_PER, "022b000180022b0205022b000180", 0 },
		{ ATS_CANONICAL_OER, "022b0001ff022b0205022b0001ff", 0 },
		{ ATS_JER_MINIFIED, "{\"a\":{\"type-id\":\"1.3.0\",\"value\":true},"
			"\"b\":{\"type-id\":\"1.3.2\",\"value\":"
			"{\"type-id\":\"1.3.0\",\"value\":true}}}", 0 },
	};
	const asn_TYPE_descriptor_t *tds[] = { &asn_DEF_StatOne,
										   &asn_DEF_StatTwo };
	size_t t, s;
	for(t = 0; t < 2; t++) {
		for(s = 0; s < sizeof(forms) / sizeof(forms[0]); s++) {
			unsigned char want[160], got[160];
			const char *hex = t && forms[s].instance ? forms[s].instance
														: forms[s].hex;
			size_t n;
			void *st = 0;
			asn_dec_rval_t rv;
			asn_enc_rval_t er;
			/* JER is given as its text */
			if(forms[s].syntax == ATS_JER_MINIFIED) {
				n = strlen(hex);
				memcpy(want, hex, n);
			} else {
				n = from_hex(hex, want);
			}
			printf("%s %d\n", tds[t]->name, (int)forms[s].syntax);
			rv = asn_decode(0, forms[s].syntax, tds[t], &st, want, n);
			assert(rv.code == RC_OK && rv.consumed == n);
			assert(asn_check_constraints(tds[t], st, 0, 0) == 0);
			er = asn_encode_to_buffer(0, forms[s].syntax, tds[t], st, got,
									  sizeof(got));
			assert(er.encoded == (ssize_t)n && !memcmp(got, want, n));
			ASN_STRUCT_FREE(*tds[t], st);
		}
	}
	limit(0, 5, 7, 10, 1);
	limit(7, 5, 7, 10, 0);	/* the id of the type in the object */
	limit(0, 5, 0, 10, 0);	/* the id of a */
	limit(0, 6, 7, 10, 0);
	limit(0, 5, 7, 11, 0);
	long_names(5, 6, 10, 10, 1);
	long_names(6, 6, 10, 10, 0);
	long_names(5, 7, 10, 10, 0);
	long_names(5, 6, 11, 10, 0);
	long_names(5, 6, 10, 11, 0);
	return 0;
}
