/*
 * UPER and APER: a length of 0 or a fragment count outside 1..4 is RC_FAIL,
 * and a message which is only cut short is still RC_WMORE (X.691 11.3.6,
 * 11.6.2, 11.9.3; KNOWN-ISSUES row 723). The octets are made by hand.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <E.h>
#include <C.h>
#include <S.h>
#include <T.h>
#include <I.h>
#include <M.h>
#include <O.h>
#include <B.h>
#include <L.h>
#include <N.h>

static void
code_is(const asn_TYPE_descriptor_t *td, int aligned, const void *buf,
        size_t len, enum asn_dec_rval_code_e code) {
	void *p = 0;
	asn_dec_rval_t rv = asn_decode(0, aligned ? ATS_ALIGNED_BASIC_PER
		: ATS_UNALIGNED_BASIC_PER, td, &p, buf, len);
	if(rv.code != code) {
		fprintf(stderr, "%s %s %02x %02x..: code %d, not %d\n", td->name,
			aligned ? "APER" : "UPER", ((const uint8_t *)buf)[0],
			len > 1 ? ((const uint8_t *)buf)[1] : 0, rv.code, code);
		assert(!"code");
	}
	ASN_STRUCT_FREE(*td, p);
}

#define	BOTH(T, lit, code)	do {					\
		code_is(&asn_DEF_##T, 0, lit, sizeof(lit) - 1, code);	\
		code_is(&asn_DEF_##T, 1, lit, sizeof(lit) - 1, code);	\
	} while(0)

int
main(void) {
	/* extension index: 1, 1, then a length determinant */
	BOTH(E, "\xc0\x00", RC_FAIL);		/* 0 octets */
	BOTH(C, "\xc0\x00", RC_FAIL);
	code_is(&asn_DEF_E, 0, "\xc1\x00", 2, RC_FAIL);	/* 4 octets */
	code_is(&asn_DEF_C, 0, "\xc1\x00", 2, RC_FAIL);
	code_is(&asn_DEF_E, 1, "\xc0\x04", 2, RC_FAIL);
	code_is(&asn_DEF_C, 1, "\xc0\x04", 2, RC_FAIL);
	BOTH(E, "\xc0", RC_WMORE);
	BOTH(C, "\xc0", RC_WMORE);
	code_is(&asn_DEF_E, 0, "\xc0\x40", 2, RC_WMORE);	/* 1 octet, cut */
	code_is(&asn_DEF_E, 1, "\xc0\x01", 2, RC_WMORE);

	/* extension bitmap: 1, the root BOOLEAN, then 1 and a length of 0 */
	BOTH(S, "\xe0\x00", RC_FAIL);
	code_is(&asn_DEF_S, 0, "\xf8\x00", 2, RC_FAIL);	/* count 0 */
	code_is(&asn_DEF_S, 1, "\xe0\xc0", 2, RC_FAIL);
	BOTH(S, "\xe0", RC_WMORE);
	BOTH(T, "\xe0\x00", RC_FAIL);
	BOTH(T, "\xe0", RC_WMORE);

	/* open type of an unknown CHOICE alternative: count 0 and 5 */
	BOTH(C, "\x81\xc0", RC_FAIL);
	BOTH(C, "\x81\xc5", RC_FAIL);
	BOTH(C, "\x81\x01", RC_WMORE);
	/* of the known one */
	BOTH(C, "\x80\xc0", RC_FAIL);

	/* lengths of INTEGER, OCTET STRING, BIT STRING and SEQUENCE OF */
	BOTH(I, "\xc0\x00", RC_FAIL);
	BOTH(I, "\xc5\x00", RC_FAIL);
	BOTH(I, "\x00", RC_FAIL);
	BOTH(M, "\xff\x00", RC_FAIL);
	BOTH(O, "\xc0\x00", RC_FAIL);
	BOTH(B, "\xc5\x00", RC_FAIL);
	BOTH(L, "\xc0\x00", RC_FAIL);
	BOTH(N, "\xc0\x00", RC_FAIL);
	BOTH(I, "\x01", RC_WMORE);
	BOTH(I, "\x80", RC_WMORE);
	BOTH(O, "\xc1", RC_WMORE);
	BOTH(B, "\x08", RC_WMORE);
	BOTH(L, "\x02", RC_WMORE);
	BOTH(N, "\x80", RC_WMORE);

	/* and what is complete still decodes */
	BOTH(O, "\x00", RC_OK);
	BOTH(L, "\x00", RC_OK);
	BOTH(S, "\x40", RC_OK);
	BOTH(E, "\x80", RC_OK);	/* extension index 0: unknown, X.680 7.2 */

	return 0;
}
