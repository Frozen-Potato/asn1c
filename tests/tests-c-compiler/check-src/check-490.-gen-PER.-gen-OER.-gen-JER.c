/*
 * Single-value constraints on character string types (X.680 51.2),
 * unions/EXCEPT with SIZE and FROM, extensible ("abc", ...), and
 * WITH COMPONENTS. See 490-string-singleval-OK.asn1.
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
#include <U1.h>
#include <B1.h>
#include <Univ1.h>
#include <V1.h>
#include <N1.h>
#include <P1.h>
#include <SExt.h>
#include <SMix1.h>
#include <SMix2.h>
#include <SMix3.h>
#include <RecC.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
check_roundtrip(const asn_TYPE_descriptor_t *td, const void *src,
		enum asn_transfer_syntax syn) {
	uint8_t buf[1024];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	void *dec = NULL;

	er = asn_encode_to_buffer(0, syn, td, src, buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, syn, td, &dec, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(dec != NULL);
	assert(td->op->compare_struct(td, src, dec) == 0);
	ASN_STRUCT_FREE(*td, dec);
}

static void
check_all_codecs(const asn_TYPE_descriptor_t *td, const void *src) {
	check_roundtrip(td, src, ATS_DER);
	check_roundtrip(td, src, ATS_CANONICAL_OER);
	check_roundtrip(td, src, ATS_UNALIGNED_CANONICAL_PER);
	check_roundtrip(td, src, ATS_ALIGNED_CANONICAL_PER);
	check_roundtrip(td, src, ATS_CANONICAL_XER);
	check_roundtrip(td, src, ATS_JER);
}

int
main(void) {
	OCTET_STRING_t s;
	RecC_t rec;
	uint8_t bmp_ok[] = { 0x00, 0x68, 0x00, 0xe9 };
	uint8_t bmp_bad[] = { 0x00, 0x68, 0x00, 0x65 };
	uint8_t univ_ok[] = { 0x00, 0x00, 0x00, 0x68, 0x00, 0x00, 0x00, 0xe9 };
	uint8_t univ_bad[] = { 0x00, 0x00, 0x00, 0x68, 0x00, 0x00, 0x00, 0x65 };
	const char *u8_ok = "h\xc3\xa9llo";

	/* S1: IA5String ("abc") */
	s.buf = (uint8_t *)"abc"; s.size = 3;
	assert(chk(&asn_DEF_S1, &s) == 0);
	check_all_codecs(&asn_DEF_S1, &s);
	s.buf = (uint8_t *)"ab"; s.size = 2;
	assert(chk(&asn_DEF_S1, &s) != 0);
	s.buf = (uint8_t *)"def"; s.size = 3;
	assert(chk(&asn_DEF_S1, &s) != 0);

	/* S2: IA5String ("abc" | "de") */
	s.buf = (uint8_t *)"abc"; s.size = 3;
	assert(chk(&asn_DEF_S2, &s) == 0);
	s.buf = (uint8_t *)"de"; s.size = 2;
	assert(chk(&asn_DEF_S2, &s) == 0);
	s.buf = (uint8_t *)"xy"; s.size = 2;
	assert(chk(&asn_DEF_S2, &s) != 0);

	/* S3: IA5String (vIA5) where vIA5 ::= "xyz" */
	s.buf = (uint8_t *)"xyz"; s.size = 3;
	assert(chk(&asn_DEF_S3, &s) == 0);
	s.buf = (uint8_t *)"abc"; s.size = 3;
	assert(chk(&asn_DEF_S3, &s) != 0);

	/* U1: UTF8String ("héllo") */
	s.buf = (uint8_t *)u8_ok; s.size = strlen(u8_ok);
	assert(chk(&asn_DEF_U1, &s) == 0);
	check_all_codecs(&asn_DEF_U1, &s);
	s.buf = (uint8_t *)"hello"; s.size = 5;
	assert(chk(&asn_DEF_U1, &s) != 0);

	/* B1: BMPString ("hé") */
	s.buf = bmp_ok; s.size = sizeof(bmp_ok);
	assert(chk(&asn_DEF_B1, &s) == 0);
	check_all_codecs(&asn_DEF_B1, &s);
	s.buf = bmp_bad; s.size = sizeof(bmp_bad);
	assert(chk(&asn_DEF_B1, &s) != 0);

	/* Univ1: UniversalString ("hé") */
	s.buf = univ_ok; s.size = sizeof(univ_ok);
	assert(chk(&asn_DEF_Univ1, &s) == 0);
	check_all_codecs(&asn_DEF_Univ1, &s);
	s.buf = univ_bad; s.size = sizeof(univ_bad);
	assert(chk(&asn_DEF_Univ1, &s) != 0);

	/* VisibleString, NumericString, PrintableString */
	s.buf = (uint8_t *)"v1"; s.size = 2;
	assert(chk(&asn_DEF_V1, &s) == 0);
	s.buf = (uint8_t *)"v2"; s.size = 2;
	assert(chk(&asn_DEF_V1, &s) != 0);

	s.buf = (uint8_t *)"123"; s.size = 3;
	assert(chk(&asn_DEF_N1, &s) == 0);
	s.buf = (uint8_t *)"456"; s.size = 3;
	assert(chk(&asn_DEF_N1, &s) != 0);

	s.buf = (uint8_t *)"ABC"; s.size = 3;
	assert(chk(&asn_DEF_P1, &s) == 0);
	s.buf = (uint8_t *)"DEF"; s.size = 3;
	assert(chk(&asn_DEF_P1, &s) != 0);

	/* SExt: IA5String ("abc", ...) -> root only (X.680 50.2 NOTE 6) */
	s.buf = (uint8_t *)"abc"; s.size = 3;
	assert(chk(&asn_DEF_SExt, &s) == 0);
	s.buf = (uint8_t *)"xyz"; s.size = 3;
	assert(chk(&asn_DEF_SExt, &s) != 0);

	/* SMix1: IA5String ("abc" | SIZE (5)) */
	s.buf = (uint8_t *)"abc"; s.size = 3;
	assert(chk(&asn_DEF_SMix1, &s) == 0);
	s.buf = (uint8_t *)"12345"; s.size = 5;
	assert(chk(&asn_DEF_SMix1, &s) == 0);
	s.buf = (uint8_t *)"1234"; s.size = 4;
	assert(chk(&asn_DEF_SMix1, &s) != 0);

	/* SMix2: IA5String (SIZE (2..4) EXCEPT "bad") */
	s.buf = (uint8_t *)"ok"; s.size = 2;
	assert(chk(&asn_DEF_SMix2, &s) == 0);
	s.buf = (uint8_t *)"bad"; s.size = 3;
	assert(chk(&asn_DEF_SMix2, &s) != 0);

	/* SMix3: IA5String (FROM ("a".."z") EXCEPT "bad") */
	s.buf = (uint8_t *)"good"; s.size = 4;
	assert(chk(&asn_DEF_SMix3, &s) == 0);
	s.buf = (uint8_t *)"bad"; s.size = 3;
	assert(chk(&asn_DEF_SMix3, &s) != 0);
	s.buf = (uint8_t *)"BAD"; s.size = 3;
	assert(chk(&asn_DEF_SMix3, &s) != 0);

	/* RecC: Rec (WITH COMPONENTS { a ("ok") }) */
	memset(&rec, 0, sizeof(rec));
	rec.a.buf = (uint8_t *)"ok"; rec.a.size = 2;
	rec.b = 42;
	assert(chk(&asn_DEF_RecC, &rec) == 0);
	check_all_codecs(&asn_DEF_RecC, &rec);
	rec.a.buf = (uint8_t *)"no"; rec.a.size = 2;
	assert(chk(&asn_DEF_RecC, &rec) != 0);

	return 0;
}
