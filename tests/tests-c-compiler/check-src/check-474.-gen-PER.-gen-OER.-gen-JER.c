/*
 * Verify PER alphabet tables and encoding/decoding for BMPString and
 * UniversalString FROM constraints with non-ASCII Unicode code points
 * (X.691 30.5, X.680 51.7).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <BmpLatin.h>
#include <BmpEuro.h>
#include <BmpCross7f.h>
#include <BmpCrossFf.h>
#include <BmpSized.h>
#include <BmpIsect.h>
#include <BmpExcept.h>
#include <BmpExt.h>
#include <UniEmoji.h>
#include <UniCrossFfff.h>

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
		void *dec = NULL;
		asn_dec_rval_t dr;
		OCTET_STRING_t *dv;

		assert(er.encoded > 0);
		dr = asn_decode(0, syns[i], td, &dec, buf, (size_t)er.encoded);
		assert(dr.code == RC_OK);
		assert(dec != NULL);
		dv = (OCTET_STRING_t *)dec;
		assert(dv->size == len);
		assert(memcmp(dv->buf, raw, len) == 0);
		ASN_STRUCT_FREE(*td, dec);
	}
	free(v.buf);
}

static void
check_per_bytes(const asn_TYPE_descriptor_t *td, const uint8_t *raw, size_t len,
                enum asn_transfer_syntax syn, const uint8_t *exp, size_t exp_len) {
	OCTET_STRING_t v;
	uint8_t buf[64];
	asn_enc_rval_t er;

	v.buf = (uint8_t *)malloc(len + 1);
	assert(v.buf);
	memcpy(v.buf, raw, len);
	v.buf[len] = '\0';
	v.size = len;
	er = asn_encode_to_buffer(0, syn, td, &v, buf, sizeof(buf));
	free(v.buf);
	assert(er.encoded == (ssize_t)exp_len);
	assert(memcmp(buf, exp, exp_len) == 0);
}

int
main(void) {
	/* BmpLatin: "a" + U+00E9 ("é") */
	static const uint8_t bmp_ae[] = { 0x00, 'a', 0x00, 0xe9 };
	static const uint8_t bmp_ae_uper[] = { 0x02, 0x06, 0x80 };
	static const uint8_t bmp_ae_aper[] = { 0x02, 0x61, 0xe9 };

	/* BmpEuro: "a" + U+20AC ("€") */
	static const uint8_t bmp_aeur[] = { 0x00, 'a', 0x20, 0xac };
	static const uint8_t bmp_aeur_uper[] = { 0x02, 0x06, 0x80 };
	static const uint8_t bmp_aeur_aper[] = { 0x02, 0x00, 0x1a };

	/* BmpCross7f: U+007E ("~"), U+00A1 ("¡") */
	static const uint8_t bmp_7f[] = { 0x00, 0x7e, 0x00, 0xa1 };

	/* BmpCrossFf: U+00FF ("ÿ"), U+0100 ("Ā") */
	static const uint8_t bmp_ff[] = { 0x00, 0xff, 0x01, 0x00 };

	/* BmpExcept: "a" + U+00E9 valid, "q" rejected by constraint check */
	static uint8_t bmp_q[] = { 0x00, 'q' };
	/* BmpExt: "Z" in extension addition, valid by constraint check and PER-encodable */
	static uint8_t bmp_ext[] = { 0x00, 'Z' };
	/* BmpIsect: "g" not in intersection */
	static uint8_t bmp_g[] = { 0x00, 'g' };

	/* UniEmoji: "a" + U+1F600 ("😀") */
	static const uint8_t uni_aemo[] = {
		0x00, 0x00, 0x00, 'a',
		0x00, 0x01, 0xf6, 0x00
	};
	static const uint8_t uni_aemo_uper[] = { 0x02, 0x06, 0x80 };
	static const uint8_t uni_aemo_aper[] = { 0x02, 0x00, 0x1a };

	/* UniCrossFfff: U+FFFD, U+10000 (crosses 0xFFFF; valid XML for XER) */
	static const uint8_t uni_ffff[] = {
		0x00, 0x00, 0xff, 0xfd,
		0x00, 0x01, 0x00, 0x00
	};

	OCTET_STRING_t bad;

	roundtrip_all(&asn_DEF_BmpLatin, bmp_ae, sizeof(bmp_ae));
	check_per_bytes(&asn_DEF_BmpLatin, bmp_ae, sizeof(bmp_ae),
		ATS_UNALIGNED_BASIC_PER, bmp_ae_uper, sizeof(bmp_ae_uper));
	check_per_bytes(&asn_DEF_BmpLatin, bmp_ae, sizeof(bmp_ae),
		ATS_ALIGNED_BASIC_PER, bmp_ae_aper, sizeof(bmp_ae_aper));

	roundtrip_all(&asn_DEF_BmpEuro, bmp_aeur, sizeof(bmp_aeur));
	check_per_bytes(&asn_DEF_BmpEuro, bmp_aeur, sizeof(bmp_aeur),
		ATS_UNALIGNED_BASIC_PER, bmp_aeur_uper, sizeof(bmp_aeur_uper));
	check_per_bytes(&asn_DEF_BmpEuro, bmp_aeur, sizeof(bmp_aeur),
		ATS_ALIGNED_BASIC_PER, bmp_aeur_aper, sizeof(bmp_aeur_aper));

	roundtrip_all(&asn_DEF_BmpCross7f, bmp_7f, sizeof(bmp_7f));
	roundtrip_all(&asn_DEF_BmpCrossFf, bmp_ff, sizeof(bmp_ff));
	roundtrip_all(&asn_DEF_BmpSized, bmp_aeur, sizeof(bmp_aeur));
	roundtrip_all(&asn_DEF_BmpIsect, bmp_ae, sizeof(bmp_ae));
	roundtrip_all(&asn_DEF_BmpExcept, bmp_ae, sizeof(bmp_ae));
	roundtrip_all(&asn_DEF_BmpExt, bmp_ext, sizeof(bmp_ext));

	roundtrip_all(&asn_DEF_UniEmoji, uni_aemo, sizeof(uni_aemo));
	check_per_bytes(&asn_DEF_UniEmoji, uni_aemo, sizeof(uni_aemo),
		ATS_UNALIGNED_BASIC_PER, uni_aemo_uper, sizeof(uni_aemo_uper));
	check_per_bytes(&asn_DEF_UniEmoji, uni_aemo, sizeof(uni_aemo),
		ATS_ALIGNED_BASIC_PER, uni_aemo_aper, sizeof(uni_aemo_aper));

	roundtrip_all(&asn_DEF_UniCrossFfff, uni_ffff, sizeof(uni_ffff));

	/* Constraint rejections */
	bad.buf = bmp_q;
	bad.size = sizeof(bmp_q);
	assert(chk(&asn_DEF_BmpExcept, &bad) != 0);
	assert(chk(&asn_DEF_BmpLatin, &bad) == 0);

	bad.buf = bmp_g;
	bad.size = sizeof(bmp_g);
	assert(chk(&asn_DEF_BmpIsect, &bad) != 0);

	bad.buf = bmp_ext;
	bad.size = sizeof(bmp_ext);
	assert(chk(&asn_DEF_BmpLatin, &bad) != 0);

	return 0;
}
