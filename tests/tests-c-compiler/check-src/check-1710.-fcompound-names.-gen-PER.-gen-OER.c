/*
 * SIZE bounds beyond the largest length there is, and INTEGER ranges at the
 * ends of the numbers asn1c holds (128 bits). The check function must not
 * compare a length or a value with a constant that does not fit (no value
 * passes a bound above the largest length from below, every value passes it
 * from above), and the values must encode and decode (PER refuses a length
 * below a lower bound).
 * See 1710-size-big-bound-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <S1.h>
#include <S2.h>
#include <S3.h>
#include <S4.h>
#include <S5.h>
#include <S6.h>
#include <S7.h>
#include <S8.h>
#include <E1.h>
#include <E2.h>
#include <E3.h>
#include <E4.h>

static const enum asn_transfer_syntax syntaxes[4] = {
	ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_BASIC_PER,
	ATS_ALIGNED_BASIC_PER };

/*
 * xer is a value of the type; ok: whether it meets the constraint; ncodecs:
 * 3 leaves out APER for a string whose lower bound is above 0 and upper bound
 * 64K or more (the APER decoder adds the lower bound to the length).
 */
static void
check(const asn_TYPE_descriptor_t *td, const char *xer, int ok, int ncodecs) {
	void *st = 0;
	asn_dec_rval_t rv;
	char errbuf[128];
	size_t errlen;
	int i;

	rv = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
	assert(rv.code == RC_OK);
	errlen = sizeof(errbuf);
	if((asn_check_constraints(td, st, errbuf, &errlen) == 0) != ok) {
		fprintf(stderr, "%s: %s: constraint check %s\n", td->name, xer,
			ok ? "failed" : "succeeded");
		assert(!"constraint");
	}

	for(i = 0; i < ncodecs; i++) {
		uint8_t buf[256];
		void *back = 0;
		asn_enc_rval_t er;

		er = asn_encode_to_buffer(0, syntaxes[i], td, st, buf,
					  sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		rv = asn_decode(0, syntaxes[i], td, &back, buf,
				(size_t)er.encoded);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: %s: syntax %d does not decode\n",
				td->name, xer, (int)syntaxes[i]);
			assert(!"decode");
		}
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, st);
}

/*
 * A length below a PER-visible "lb" of a SIZE without "..." has no PER
 * encoding (X.691 30.4, 17.4), whatever the size of "lb" and "ub"; DER and
 * OER write it.
 */
static void
refused_by_per(const asn_TYPE_descriptor_t *td, const char *xer) {
	void *st = 0;
	asn_dec_rval_t rv;
	int i;

	rv = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, st, 0, 0) != 0);
	for(i = 0; i < 4; i++) {
		uint8_t buf[256];
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], td,
					  st, buf, sizeof(buf));
		assert((er.encoded == -1) == (i >= 2));
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main() {
	check(&asn_DEF_S1, "<S1>abc</S1>", 1, 3);
	refused_by_per(&asn_DEF_S1, "<S1></S1>");
	check(&asn_DEF_S2, "<S2>41</S2>", 1, 4);
	check(&asn_DEF_S2, "<S2></S2>", 1, 4);
	check(&asn_DEF_S3, "<S3>41</S3>", 1, 4);
	refused_by_per(&asn_DEF_S4, "<S4>41</S4>");
	refused_by_per(&asn_DEF_S5, "<S5>41</S5>");
	check(&asn_DEF_S6, "<S6><true/><false/></S6>", 1, 4);
	check(&asn_DEF_S7, "<S7>41</S7>", 1, 3);
	check(&asn_DEF_S7, "<S7>414243</S7>", 0, 3);
	check(&asn_DEF_S7, "<S7>4142434445</S7>", 1, 3);
	refused_by_per(&asn_DEF_S8, "<S8>41</S8>");

	check(&asn_DEF_E1, "<E1>0</E1>", 1, 4);
	check(&asn_DEF_E1, "<E1>-9223372036854775808</E1>", 1, 4);
	check(&asn_DEF_E2, "<E2>9223372036854775807</E2>", 1, 4);
	check(&asn_DEF_E3, "<E3>6</E3>", 1, 4);
	check(&asn_DEF_E3, "<E3>5</E3>", 0, 4);
	check(&asn_DEF_E4, "<E4>-5</E4>", 1, 4);
	check(&asn_DEF_E4, "<E4>9223372036854775807</E4>", 1, 4);

	return 0;
}
