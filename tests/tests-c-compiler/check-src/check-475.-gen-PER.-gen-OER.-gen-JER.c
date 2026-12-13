/*
 * Verify asn_check_constraints() and codec round-trips for SIZE and FROM
 * joined by a union (X.680 51.5, 51.7), with intersections, EXCEPT, and
 * inside WITH COMPONENTS.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Uia5.h>
#include <Uutf8.h>
#include <Unum.h>
#include <Uprint.h>
#include <Uvis.h>
#include <Ubmp.h>
#include <Uuni.h>
#include <Umix.h>
#include <Uexc.h>
#include <Uwcomps.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[256];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static void
set_str(OCTET_STRING_t *s, const void *data, size_t len) {
	s->buf = (uint8_t *)data;
	s->size = len;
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

int
main(void) {
	OCTET_STRING_t s;
	Uwcomps_t wc;

	/* Uia5: SIZE (2) | FROM ("x") */
	set_str(&s, "ab", 2);   assert(chk(&asn_DEF_Uia5, &s) == 0);
	set_str(&s, "xxx", 3);  assert(chk(&asn_DEF_Uia5, &s) == 0);
	set_str(&s, "", 0);     assert(chk(&asn_DEF_Uia5, &s) == 0);
	set_str(&s, "a", 1);    assert(chk(&asn_DEF_Uia5, &s) != 0);
	set_str(&s, "abc", 3);  assert(chk(&asn_DEF_Uia5, &s) != 0);
	set_str(&s, "\x80\x80", 2); assert(chk(&asn_DEF_Uia5, &s) != 0);
	roundtrip_all(&asn_DEF_Uia5, (const uint8_t *)"ab", 2);
	roundtrip_all(&asn_DEF_Uia5, (const uint8_t *)"xxx", 3);

	/* Uutf8: SIZE (2) | FROM ("x") */
	set_str(&s, "\xc3\xa9" "a", 3); assert(chk(&asn_DEF_Uutf8, &s) == 0); /* 2 chars */
	set_str(&s, "xxx", 3);          assert(chk(&asn_DEF_Uutf8, &s) == 0);
	set_str(&s, "\xc3\xa9", 2);     assert(chk(&asn_DEF_Uutf8, &s) != 0); /* 1 char */
	set_str(&s, "abc", 3);          assert(chk(&asn_DEF_Uutf8, &s) != 0);
	set_str(&s, "\xff\xfe", 2);     assert(chk(&asn_DEF_Uutf8, &s) != 0); /* bad UTF-8 */
	roundtrip_all(&asn_DEF_Uutf8, (const uint8_t *)"\xc3\xa9" "a", 3);

	/* Unum: NumericString (SIZE (2) | FROM ("0")) */
	set_str(&s, "12", 2);   assert(chk(&asn_DEF_Unum, &s) == 0);
	set_str(&s, "000", 3);  assert(chk(&asn_DEF_Unum, &s) == 0);
	set_str(&s, "ab", 2);   assert(chk(&asn_DEF_Unum, &s) != 0); /* not NumericString */
	set_str(&s, "123", 3);  assert(chk(&asn_DEF_Unum, &s) != 0);

	/* Uprint & Uvis */
	set_str(&s, "ab", 2);   assert(chk(&asn_DEF_Uprint, &s) == 0);
	set_str(&s, "xxx", 3);  assert(chk(&asn_DEF_Uprint, &s) == 0);
	set_str(&s, "abc", 3);  assert(chk(&asn_DEF_Uprint, &s) != 0);
	set_str(&s, "ab", 2);   assert(chk(&asn_DEF_Uvis, &s) == 0);
	set_str(&s, "xxx", 3);  assert(chk(&asn_DEF_Uvis, &s) == 0);
	set_str(&s, "abc", 3);  assert(chk(&asn_DEF_Uvis, &s) != 0);

	/* Ubmp: BMPString (SIZE (2) | FROM ("x")) */
	{
		static const uint8_t bmp_ab[] = { 0, 'a', 0, 'b' };
		static const uint8_t bmp_xxx[] = { 0, 'x', 0, 'x', 0, 'x' };
		static const uint8_t bmp_abc[] = { 0, 'a', 0, 'b', 0, 'c' };
		static const uint8_t bmp_odd[] = { 0, 'a', 0, 'b', 0 };
		set_str(&s, bmp_ab, sizeof(bmp_ab));   assert(chk(&asn_DEF_Ubmp, &s) == 0);
		set_str(&s, bmp_xxx, sizeof(bmp_xxx)); assert(chk(&asn_DEF_Ubmp, &s) == 0);
		set_str(&s, bmp_abc, sizeof(bmp_abc)); assert(chk(&asn_DEF_Ubmp, &s) != 0);
		set_str(&s, bmp_odd, sizeof(bmp_odd)); assert(chk(&asn_DEF_Ubmp, &s) != 0);
	}

	/* Uuni: UniversalString (SIZE (2) | FROM ("x")) */
	{
		static const uint8_t uni_ab[] = { 0,0,0,'a', 0,0,0,'b' };
		static const uint8_t uni_xxx[] = { 0,0,0,'x', 0,0,0,'x', 0,0,0,'x' };
		static const uint8_t uni_abc[] = { 0,0,0,'a', 0,0,0,'b', 0,0,0,'c' };
		set_str(&s, uni_ab, sizeof(uni_ab));   assert(chk(&asn_DEF_Uuni, &s) == 0);
		set_str(&s, uni_xxx, sizeof(uni_xxx)); assert(chk(&asn_DEF_Uuni, &s) == 0);
		set_str(&s, uni_abc, sizeof(uni_abc)); assert(chk(&asn_DEF_Uuni, &s) != 0);
	}

	/* Umix: (SIZE (2) | FROM ("x")) ^ FROM ("a".."z") */
	set_str(&s, "ab", 2);   assert(chk(&asn_DEF_Umix, &s) == 0);
	set_str(&s, "xxx", 3);  assert(chk(&asn_DEF_Umix, &s) == 0);
	set_str(&s, "AB", 2);   assert(chk(&asn_DEF_Umix, &s) != 0);
	set_str(&s, "abc", 3);  assert(chk(&asn_DEF_Umix, &s) != 0);

	/* Uexc: (SIZE (1..3) | FROM ("x")) EXCEPT FROM ("y") */
	set_str(&s, "ab", 2);   assert(chk(&asn_DEF_Uexc, &s) == 0);
	set_str(&s, "xy", 2);   assert(chk(&asn_DEF_Uexc, &s) == 0);
	set_str(&s, "yy", 2);   assert(chk(&asn_DEF_Uexc, &s) != 0);
	set_str(&s, "abcd", 4); assert(chk(&asn_DEF_Uexc, &s) != 0);

	/* Uwcomps: WITH COMPONENTS */
	memset(&wc, 0, sizeof(wc));
	set_str(&wc.a, "ab", 2);
	set_str(&wc.b, "yyy", 3);
	assert(chk(&asn_DEF_Uwcomps, &wc) == 0);
	set_str(&wc.a, "abc", 3);
	assert(chk(&asn_DEF_Uwcomps, &wc) != 0);
	set_str(&wc.a, "xxx", 3);
	set_str(&wc.b, "abc", 3);
	assert(chk(&asn_DEF_Uwcomps, &wc) != 0);

	return 0;
}
