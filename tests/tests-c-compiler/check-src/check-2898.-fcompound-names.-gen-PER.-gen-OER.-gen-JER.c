/*
 * X.691 21, X.696 18.2: in a SET an untagged CHOICE is ordered by the
 * smallest tag of its root alternatives; X.691 23.3 for the index of the
 * alternatives of a CHOICE.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <S2.h>
#include <S4.h>
#include <S5.h>
#include <C.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *jer;
	const char *oer, *uper, *aper;
} values[] = {
	{ &asn_DEF_S2, "{\"c\":{\"p\":255},\"z\":0}",
	  "0085ff", "007f80", "0000ff" },
	{ &asn_DEF_S2, "{\"c\":{\"q\":true},\"z\":1}",
	  "018001ff", "01800180", "01800180" },
	{ &asn_DEF_S4, "{\"c\":{\"r\":true},\"z\":false}",
	  "c00085ff", "c8", "c8" },
	{ &asn_DEF_S4, "{\"c\":{\"d\":{\"q\":true}}}",
	  "40808001ff", "70003000", "70000180" },
	{ &asn_DEF_S4, "{\"z\":true}",
	  "80ff", "a0", "a0" },
	{ &asn_DEF_S5, "{\"y\":true,\"a\":false,\"c\":{\"p\":true}}",
	  "8083ffff0207800100", "b0101000", "b0100100" },
	{ &asn_DEF_S5, "{\"y\":true,\"c\":{\"q\":false}}",
	  "008a00ff", "50", "50" },
	{ &asn_DEF_C, "{\"z\":true}",
	  "82ff", "40", "40" },
	{ &asn_DEF_C, "{\"d\":{\"p\":true}}",
	  "8585ff", "a0", "a0" },
};

int
main(void) {
	static const enum asn_transfer_syntax syntax[] = {
		ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER };
	size_t i, s;
	int failed = 0;

	for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
		const asn_TYPE_descriptor_t *td = values[i].td;
		const char *want[3];
		void *st = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_JER, td, &st,
			values[i].jer, strlen(values[i].jer));

		assert(rv.code == RC_OK);
		want[0] = values[i].oer;
		want[1] = values[i].uper;
		want[2] = values[i].aper;
		for(s = 0; s < 3; s++) {
			unsigned char buf[64];
			char hex[129] = "";
			void *dec = 0;
			ssize_t k;
			asn_enc_rval_t er = asn_encode_to_buffer(0, syntax[s],
				td, st, buf, sizeof(buf));

			assert(er.encoded > 0 && er.encoded <= 64);
			for(k = 0; k < er.encoded; k++)
				snprintf(hex + 2 * k, 3, "%02x", buf[k]);
			rv = asn_decode(0, syntax[s], td, &dec, buf,
				er.encoded);
			if(strcmp(hex, want[s]) || rv.code != RC_OK
			   || td->op->compare_struct(td, st, dec)) {
				fprintf(stderr, "%s %s %d: %s, decode %d\n",
					td->name, values[i].jer, (int)s, hex,
					rv.code);
				failed = 1;
			}
			ASN_STRUCT_FREE(*td, dec);
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(!failed);
	return 0;
}
