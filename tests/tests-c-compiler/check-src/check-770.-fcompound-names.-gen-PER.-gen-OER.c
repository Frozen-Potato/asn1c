#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <A.h>
#include <B.h>
#include <C.h>
#include <E.h>
#include <G.h>
#include <H.h>
#include <I.h>
#include <J.h>
#include <K.h>
#include <N.h>
#include <O.h>
#include <P.h>
#include <Q.h>
#include <V.h>
#include <W.h>
#include <Y.h>
#include <Z.h>
#include <AA.h>
#include <AC.h>
#include <AB.h>
#include <AQ.h>
#include <XA.h>
#include <XB.h>
#include <XC.h>
#include <XD.h>
#include <XE.h>
#include <XF.h>
#include <XG.h>
#include <XH.h>
#include <XI.h>
#include <XJ.h>
#include <XK.h>
#include <XL.h>
#include <XM.h>
#include <XN.h>
#include <XO.h>
#include <XP.h>
#include <XQ.h>
#include <XR.h>
#include <XT.h>
#include <XO2.h>
#include <XLI.h>
#include <XLC.h>
#include <XLQ.h>

/*
 * BER/DER decode the given bytes and encode them again: the DER form of the
 * value must be `der` (the input itself when `der` is NULL).
 */
static void
check(asn_TYPE_descriptor_t *td, const uint8_t *in, size_t in_size,
      const uint8_t *der, size_t der_size) {
	void *st = 0;
	uint8_t buf[128];
	asn_dec_rval_t dr;
	asn_enc_rval_t er;

	if(!der) {
		der = in;
		der_size = in_size;
	}
	fprintf(stderr, "%s\n", td->name);
	dr = ber_decode(0, td, &st, in, in_size);
	assert(dr.code == RC_OK);
	assert(dr.consumed == in_size);
	er = der_encode_to_buffer(td, st, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)der_size);
	assert(memcmp(buf, der, der_size) == 0);
	/* The length computed without output is the same */
	er = der_encode(td, st, 0, 0);
	assert(er.encoded == (ssize_t)der_size);
	ASN_STRUCT_FREE(*td, st);
}

/* These bytes are not an encoding of the type */
static void
refuse(asn_TYPE_descriptor_t *td, const uint8_t *in, size_t in_size) {
	void *st = 0;
	asn_dec_rval_t dr = ber_decode(0, td, &st, in, in_size);
	assert(dr.code == RC_FAIL);
	ASN_STRUCT_FREE(*td, st);
}

#define CHECK(T, ...) do {					\
		static const uint8_t v_[] = { __VA_ARGS__ };	\
		check(&asn_DEF_##T, v_, sizeof(v_), 0, 0);	\
	} while(0)
#define REFUSE(T, ...) do {					\
		static const uint8_t v_[] = { __VA_ARGS__ };	\
		refuse(&asn_DEF_##T, v_, sizeof(v_));		\
	} while(0)

int
main(int ac, char **av) {
	(void)ac;	/* Unused argument */
	(void)av;	/* Unused argument */

	/* IMPLICIT replaces the tag (X.690 8.14.3); SET OF in DER order */
	CHECK(A, 0x31, 7, 0x45, 1, 1, 0x45, 2, 1, 0x2c);
	/* EXPLICIT: a constructed encoding around the whole one (8.14.2) */
	CHECK(B, 0x30, 5, 0xa5, 3, 2, 1, 1);
	/* The default of this module is EXPLICIT; tag numbers of 31 and up */
	CHECK(C, 0x31, 13, 0xbf, 0x28, 3, 2, 1, 1,
		0xbf, 0x28, 4, 2, 2, 1, 0x2c);
	/* A tag on a CHOICE is always EXPLICIT (X.680 31.2.7) */
	CHECK(E, 0x30, 10, 0xa2, 3, 2, 1, 1, 0xa2, 3, 1, 1, 0xff);
	CHECK(G, 0x30, 5, 0xa4, 3, 2, 1, 1);
	CHECK(H, 0x31, 10, 0xa6, 8, 0x31, 6, 0x87, 1, 1, 0x87, 1, 2);
	CHECK(I, 0x30, 3, 0x88, 1, 1);
	CHECK(J, 0x30, 5, 0xa9, 3, 0x0a, 1, 1);
	CHECK(K, 0x30, 3, 0x8a, 1, 'a');
	CHECK(N, 0x30, 5, 0xa5, 3, 2, 1, 1);
	CHECK(P, 0x30, 7, 0xae, 5, 0xa5, 3, 2, 1, 1);
	CHECK(Q, 0x30, 5, 0xaf, 3, 2, 1, 1);
	CHECK(V, 0x30, 2, 0x92, 0);
	CHECK(W, 0x30, 5, 0xb7, 3, 2, 1, 1);
	CHECK(Y, 0x30, 5, 0xb5, 3, 2, 1, 1);
	CHECK(Z, 0x31, 7, 0x7f, 0x8f, 0x50, 3, 2, 1, 1);
	CHECK(O, 0x30, 10, 2, 1, 1, 0x30, 5, 0xbb, 3, 2, 1, 5);
	/* IMPLICIT in an AUTOMATIC TAGS module (X.680 31.2.7) */
	CHECK(AA, 0x30, 3, 0x80, 1, 1);
	CHECK(AB, 0x31, 3, 0x85, 1, 1);
	CHECK(AC, 0x31, 5, 0xa1, 3, 0x80, 1, 1);
	CHECK(AQ, 0x30, 5, 0xa0, 3, 0x82, 1, 1);

	/* IMPLICIT TAGS module: the same, the tag replaces the one of the type */
	CHECK(XA, 0x30, 3, 0x80, 1, 1);
	CHECK(XB, 0x31, 3, 0x85, 1, 1);
	CHECK(XC, 0x30, 3, 0x82, 1, 0xff);
	CHECK(XD, 0x30, 3, 0x83, 1, 'a');
	CHECK(XE, 0x30, 2, 0x84, 0);
	CHECK(XF, 0x30, 5, 0x86, 3, 0x80, 0, 1);
	CHECK(XG, 0x30, 3, 0x87, 1, 0x2a);
	CHECK(XH, 0x30, 4, 0x88, 2, 7, 0x80);
	CHECK(XI, 0x30, 3, 0x89, 1, 1);
	CHECK(XJ, 0x30, 3, 0x8a, 1, 1);
	CHECK(XK, 0x30, 5, 0xab, 3, 2, 1, 1);
	/* CHOICE, ANY and an open type stay EXPLICIT */
	CHECK(XL, 0x30, 5, 0xac, 3, 2, 1, 1);
	CHECK(XM, 0x30, 5, 0xad, 3, 2, 1, 1);
	CHECK(XN, 0x30, 5, 0xae, 3, 2, 1, 1);
	CHECK(XO, 0x30, 3, 0x8f, 1, 1);
	CHECK(XP, 0x31, 5, 0xb0, 3, 0x91, 1, 1);
	CHECK(XQ, 0x30, 5, 0x30, 3, 0x82, 1, 1);
	CHECK(XR, 0x30, 5, 0xb2, 3, 2, 1, 1);
	CHECK(XT, 0x30, 5, 0xb3, 3, 2, 1, 1);
	CHECK(XO2, 0x30, 10, 2, 1, 1, 0x30, 5, 0xbb, 3, 2, 1, 5);

	/* [0] T, T a parameter: EXPLICIT whatever the actual parameter is */
	CHECK(XLI, 0x30, 5, 0xa0, 3, 2, 1, 1);
	CHECK(XLC, 0x30, 5, 0xa0, 3, 2, 1, 1);
	CHECK(XLQ, 0x30, 7, 0xa0, 5, 0x30, 3, 2, 1, 1);
	REFUSE(XLI, 0x30, 3, 0x80, 1, 1);

	/* The EXPLICIT form is not the encoding of these types any more */
	REFUSE(XA, 0x30, 5, 0xa0, 3, 2, 1, 1);
	REFUSE(AA, 0x30, 5, 0xa0, 3, 2, 1, 1);

	/* Indefinite lengths */
	{
		static const uint8_t in[] = { 0x30, 0x80, 0xa5, 0x80, 2, 1, 1,
			0, 0, 0, 0 };
		static const uint8_t der[] = { 0x30, 5, 0xa5, 3, 2, 1, 1 };
		check(&asn_DEF_B, in, sizeof(in), der, sizeof(der));
	}

	/* Without the tag, or with another one */
	REFUSE(A, 0x31, 3, 2, 1, 1);
	REFUSE(A, 0x31, 3, 0x65, 1, 1);
	REFUSE(B, 0x30, 3, 2, 1, 1);
	REFUSE(B, 0x30, 5, 0x30, 3, 2, 1, 1);
	REFUSE(O, 0x30, 8, 2, 1, 1, 0x30, 3, 2, 1, 5);

	return 0;
}
