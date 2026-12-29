/*
 * X.680 16.8: the constraint of the type of a value set holds also where only
 * constraints name the set: each Ax accepts and encodes as Hx does.
 */
#undef	NDEBUG
#include <assert.h>
#include <string.h>

#include <Aa.h>
#include <Ha.h>
#include <Ab.h>
#include <Hb.h>
#include <Ac.h>
#include <Hc.h>
#include <Ae.h>
#include <He.h>
#include <Af.h>
#include <Ad.h>
#include <Hd.h>
#include <Ag.h>

static int
ok(const asn_TYPE_descriptor_t *td, const void *value) {
	return asn_check_constraints(td, value, NULL, NULL) == 0;
}

/* Same verdict and, for a valid value, same bytes in UPER and OER */
static void
same(const asn_TYPE_descriptor_t *a, const asn_TYPE_descriptor_t *h,
		const void *value) {
	const enum asn_transfer_syntax syntax[] = {
		ATS_UNALIGNED_BASIC_PER, ATS_BASIC_OER };
	unsigned char ab[64], hb[64];
	size_t i;

	assert(ok(a, value) == ok(h, value));
	if(!ok(a, value)) return;
	for(i = 0; i < 2; i++) {
		asn_enc_rval_t x = asn_encode_to_buffer(NULL, syntax[i], a,
			value, ab, sizeof(ab));
		asn_enc_rval_t y = asn_encode_to_buffer(NULL, syntax[i], h,
			value, hb, sizeof(hb));
		assert(x.encoded > 0 && x.encoded == y.encoded);
		assert(memcmp(ab, hb, x.encoded) == 0);
	}
}

int
main() {
	const asn_TYPE_descriptor_t *ints[][2] = {
		{&asn_DEF_Aa, &asn_DEF_Ha}, {&asn_DEF_Ab, &asn_DEF_Hb},
		{&asn_DEF_Ac, &asn_DEF_Hc}, {&asn_DEF_Ae, &asn_DEF_He}};
	size_t i;
	long n;

	for(n = -3; n <= 40; n++) {
		asn_int_t v = n;
		E_t e = n;

		for(i = 0; i < 3; i++)
			same(ints[i][0], ints[i][1], &v);
		if(n >= 0 && n < 4)
			same(ints[3][0], ints[3][1], &e);
		/* W is Vsa | 30, Ag has Vsa as an actual parameter */
		assert(ok(&asn_DEF_Af, &v)
			== ((n >= 0 && n <= 10 && n != 5) || n == 30));
		{
			Ag_t g;
			memset(&g, 0, sizeof(g));
			g.m = v;
			assert(ok(&asn_DEF_Ag, &g)
				== (n >= 0 && n <= 10 && n != 5));
		}
	}
	{
		asn_int_t v = 11;
		assert(!ok(&asn_DEF_Aa, &v));
	}
	{
		const char *s[] = {"ab", "ff", "abc", "a", "ag"};
		for(i = 0; i < 5; i++) {
			OCTET_STRING_t o;
			memset(&o, 0, sizeof(o));
			o.buf = (uint8_t *)s[i];
			o.size = strlen(s[i]);
			same(&asn_DEF_Ad, &asn_DEF_Hd, &o);
			assert(ok(&asn_DEF_Ad, &o) == (i < 2));
		}
	}
	return 0;
}
