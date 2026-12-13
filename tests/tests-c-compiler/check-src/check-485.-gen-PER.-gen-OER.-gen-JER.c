/*
 * Verify FROM with EXCEPT of a single non-ASCII character (UTF8String,
 * BMPString, UniversalString, > U+FFFF, multi-character EXCEPT, and SIZE
 * intersection) in asn_check_constraints() and codec round-trips (X.680 51.7.3).
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Uutf8.h>
#include <Ubmp.h>
#include <Uuni.h>
#include <Uutf8Astral.h>
#include <UuniAstral.h>
#include <Umulti.h>
#include <Usize.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[256];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
roundtrip_all(const asn_TYPE_descriptor_t *td, const uint8_t *raw, size_t len) {
	static const enum asn_transfer_syntax syns[] = {
		ATS_DER,
		ATS_UNALIGNED_BASIC_PER,
		ATS_ALIGNED_BASIC_PER,
		ATS_BASIC_OER,
		ATS_BASIC_XER,
		ATS_JER
	};
	OCTET_STRING_t v;
	size_t i;

	v.buf = (uint8_t *)malloc(len + 1);
	assert(v.buf);
	memcpy(v.buf, raw, len);
	v.buf[len] = '\0';
	v.size = len;

	assert(chk(td, &v) == 0);

	for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
		uint8_t buf[256];
		asn_enc_rval_t er = asn_encode_to_buffer(0, syns[i], td, &v, buf, sizeof(buf));
		asn_dec_rval_t dr;
		OCTET_STRING_t *out = NULL;
		assert(er.encoded > 0);
		dr = asn_decode(0, syns[i], td, (void **)&out, buf, (size_t)er.encoded);
		assert(dr.code == RC_OK);
		assert(out != NULL);
		assert(out->size == len);
		assert(memcmp(out->buf, raw, len) == 0);
		ASN_STRUCT_FREE(*td, out);
	}

	free(v.buf);
}

int
main(void) {
	/* UTF-8 for "Ω" (U+03A9) is 0xCE 0xA9 */
	uint8_t u_omega[] = { 0xCE, 0xA9 };
	/* UTF-8 for "😀" (U+1F600) is 0xF0 0x9F 0x98 0x80 */
	uint8_t u_smile[] = { 0xF0, 0x9F, 0x98, 0x80 };
	/* UCS-2 / BMPString (2 bytes BE) for 'a' (0x0061) and U+03A9 (0x03A9) */
	uint8_t bmp_a[] = { 0x00, 0x61 };
	uint8_t bmp_omega[] = { 0x03, 0xA9 };
	/* UCS-4 / UniversalString (4 bytes BE) for 'a', U+03A9, U+1F600 */
	uint8_t uni_a[] = { 0x00, 0x00, 0x00, 0x61 };
	uint8_t uni_omega[] = { 0x00, 0x00, 0x03, 0xA9 };
	uint8_t uni_smile[] = { 0x00, 0x01, 0xF6, 0x00 };
	OCTET_STRING_t s;

	/* Uutf8: 'a' allowed, 'Ω' rejected */
	s.buf = (uint8_t *)"az"; s.size = 2;
	assert(chk(&asn_DEF_Uutf8, &s) == 0);
	s.buf = u_omega; s.size = sizeof(u_omega);
	assert(chk(&asn_DEF_Uutf8, &s) != 0);
	roundtrip_all(&asn_DEF_Uutf8, (const uint8_t *)"abc", 3);

	/* Ubmp: 'a' allowed, U+03A9 rejected */
	s.buf = bmp_omega; s.size = sizeof(bmp_omega);
	assert(chk(&asn_DEF_Ubmp, &s) != 0);
	roundtrip_all(&asn_DEF_Ubmp, bmp_a, sizeof(bmp_a));

	/* Uuni: 'a' allowed, U+03A9 rejected */
	s.buf = uni_omega; s.size = sizeof(uni_omega);
	assert(chk(&asn_DEF_Uuni, &s) != 0);
	roundtrip_all(&asn_DEF_Uuni, uni_a, sizeof(uni_a));

	/* Uutf8Astral & UuniAstral: U+1F600 rejected, 'a' allowed */
	s.buf = u_smile; s.size = sizeof(u_smile);
	assert(chk(&asn_DEF_Uutf8Astral, &s) != 0);
	roundtrip_all(&asn_DEF_Uutf8Astral, (const uint8_t *)"z", 1);

	s.buf = uni_smile; s.size = sizeof(uni_smile);
	assert(chk(&asn_DEF_UuniAstral, &s) != 0);
	roundtrip_all(&asn_DEF_UuniAstral, uni_a, sizeof(uni_a));

	/* Umulti: EXCEPT "ab" does NOT remove 'a' or 'b' from alphabet */
	s.buf = (uint8_t *)"ab"; s.size = 2;
	assert(chk(&asn_DEF_Umulti, &s) == 0);
	roundtrip_all(&asn_DEF_Umulti, (const uint8_t *)"ba", 2);

	/* Usize: SIZE(1..4) ^ FROM(("a".."z" | "Ω") EXCEPT "Ω") */
	s.buf = u_omega; s.size = sizeof(u_omega);
	assert(chk(&asn_DEF_Usize, &s) != 0);
	s.buf = (uint8_t *)"abcde"; s.size = 5;
	assert(chk(&asn_DEF_Usize, &s) != 0);
	roundtrip_all(&asn_DEF_Usize, (const uint8_t *)"test", 4);

	return 0;
}
