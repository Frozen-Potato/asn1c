/*
 * The permitted alphabet (FROM, X.680 51.7) of IA5String, PrintableString,
 * NumericString, VisibleString, BMPString and UniversalString is checked on
 * the characters by asn_check_constraints(): with SIZE, in unions, with
 * EXCEPT and with characters beyond ASCII. See 455-string-from-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Ia.h>
#include <IaOnly.h>
#include <Pr.h>
#include <Nu.h>
#include <Vi.h>
#include <Bmp.h>
#include <BmpSize.h>
#include <BmpExc.h>
#include <Uni.h>
#include <UniSize.h>
#include <UniExc.h>

/* The value of a type: the code points cp[0..n-1], w bytes each (1, 2, 4) */
static int
okv(const asn_TYPE_descriptor_t *td, int w, const unsigned *cp, size_t n) {
	uint8_t buf[64];
	OCTET_STRING_t s;
	char eb[300];
	size_t el = sizeof(eb);
	size_t i;
	int k;
	assert(n * w < sizeof(buf));
	for(i = 0; i < n; i++)
		for(k = 0; k < w; k++)
			buf[i * w + k] = (uint8_t)(cp[i] >> (8 * (w - 1 - k)));
	s.buf = buf;
	s.size = n * w;
	return asn_check_constraints(td, &s, eb, &el) == 0;
}

/* The same for ASCII text */
static int
ok(const asn_TYPE_descriptor_t *td, int w, const char *t) {
	unsigned cp[64];
	size_t n;
	for(n = 0; t[n]; n++) cp[n] = (unsigned char)t[n];
	return okv(td, w, cp, n);
}

int
main(void) {
	static const unsigned eacute[] = { 'a', 0xe9 };
	static const unsigned e2[] = { 0xe9, 0xe9 };
	static const unsigned euro[] = { 'a', 0x20ac };
	static const unsigned u0[] = { 0x20ad };
	static const unsigned bigu[] = { 0x10000 };

	/* 8-bit strings: SIZE, EXCEPT, unions, intersections */
	assert(ok(&asn_DEF_Ia, 1, "abd"));
	assert(!ok(&asn_DEF_Ia, 1, "abc"));
	assert(!ok(&asn_DEF_Ia, 1, "abdf"));
	assert(!ok(&asn_DEF_Ia, 1, ""));
	assert(ok(&asn_DEF_IaOnly, 1, "xyz"));
	assert(!ok(&asn_DEF_IaOnly, 1, "xcz"));
	assert(!ok(&asn_DEF_IaOnly, 1, "xZ"));
	assert(ok(&asn_DEF_Pr, 1, "A0C2"));
	assert(!ok(&asn_DEF_Pr, 1, "A3"));
	assert(ok(&asn_DEF_Nu, 1, "05"));
	assert(!ok(&asn_DEF_Nu, 1, "06"));
	assert(!ok(&asn_DEF_Nu, 1, "0"));
	assert(ok(&asn_DEF_Vi, 1, "abc"));
	assert(!ok(&asn_DEF_Vi, 1, "abd"));
	assert(!ok(&asn_DEF_Vi, 1, "abca"));

	/* BMPString: code points, SIZE counts characters */
	assert(okv(&asn_DEF_Bmp, 2, eacute, 2));
	assert(!okv(&asn_DEF_Bmp, 2, u0, 1));
	assert(ok(&asn_DEF_BmpSize, 2, "abc"));
	assert(!ok(&asn_DEF_BmpSize, 2, "abd"));
	assert(!ok(&asn_DEF_BmpSize, 2, "abca"));
	assert(ok(&asn_DEF_BmpExc, 2, "abz"));
	assert(!ok(&asn_DEF_BmpExc, 2, "aqz"));

	/* UniversalString */
	assert(okv(&asn_DEF_Uni, 4, euro, 2));
	assert(!okv(&asn_DEF_Uni, 4, u0, 1));
	assert(!okv(&asn_DEF_Uni, 4, bigu, 1));
	assert(!okv(&asn_DEF_Uni, 4, e2, 2));
	assert(ok(&asn_DEF_UniSize, 4, "ab"));
	assert(!ok(&asn_DEF_UniSize, 4, "abc"));
	assert(!ok(&asn_DEF_UniSize, 4, "ad"));
	assert(ok(&asn_DEF_UniExc, 4, "abz"));
	assert(!ok(&asn_DEF_UniExc, 4, "aqz"));
	printf("check-455 done\n");
	return 0;
}
