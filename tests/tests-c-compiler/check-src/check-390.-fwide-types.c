/*
 * With -fwide-types a base 2 REAL beyond the range of a double is ordered
 * against a base 10 value or literal that is also beyond a double exactly:
 * 2^1100 and 2^-1100 against their decimal digits and the digits next to
 * them (they were ordered by logarithms: the base 2 value was above all of
 * them). Equal numbers are two values, the base 10 one the smaller (X.680
 * 21.3 NOTE). See 390-real-binary-decimal-exact-order-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Big.h>
#include <Rng.h>

static const char P2_1100[] =
	"135829852904938584927735142835926677860349384693174454974851"
	"966972781309275424184872053920832075605922985782629538473834"
	"750387255432349299711555483428006287218857634994063903317828"
	"641441646807307668371605262231765127984357721299565533552860"
	"322030803807757597323201989850948840040691161230841478754371"
	"83658467465148948790552744165376";
static const char P2_1100_P1[] =
	"135829852904938584927735142835926677860349384693174454974851"
	"966972781309275424184872053920832075605922985782629538473834"
	"750387255432349299711555483428006287218857634994063903317828"
	"641441646807307668371605262231765127984357721299565533552860"
	"322030803807757597323201989850948840040691161230841478754371"
	"83658467465148948790552744165377";
static const char P2_1100_M1[] =
	"135829852904938584927735142835926677860349384693174454974851"
	"966972781309275424184872053920832075605922985782629538473834"
	"750387255432349299711555483428006287218857634994063903317828"
	"641441646807307668371605262231765127984357721299565533552860"
	"322030803807757597323201989850948840040691161230841478754371"
	"83658467465148948790552744165375";
static const char P5_1100[] =
	"736215182902286267543686617714496511764913503250963634886720"
	"303447061042890263724126368517222458112805778629624017652468"
	"274022207194477016327939623610350308010430206642018861365088"
	"548016323122536672232502783833042864575991611792375989235024"
	"619807894934966586738872103967365732977149733291821221498484"
	"442782680749238000251251377570020396195842780853129030954063"
	"131973146709698422862709189300722665722888512931356996535294"
	"113474413953428754945802717475633041129632547994289822094639"
	"498119418611540255381682271966353954599226982854765406590300"
	"549454674867171754058655489571075835240599245389471903373844"
	"477232199567196536907635807861611975893594479242375219948732"
	"232658525347559700132897669703618084950786716158322180096669"
	"1283408561974344053169261314906179904937744140625";
static const char P5_1100_P1[] =
	"736215182902286267543686617714496511764913503250963634886720"
	"303447061042890263724126368517222458112805778629624017652468"
	"274022207194477016327939623610350308010430206642018861365088"
	"548016323122536672232502783833042864575991611792375989235024"
	"619807894934966586738872103967365732977149733291821221498484"
	"442782680749238000251251377570020396195842780853129030954063"
	"131973146709698422862709189300722665722888512931356996535294"
	"113474413953428754945802717475633041129632547994289822094639"
	"498119418611540255381682271966353954599226982854765406590300"
	"549454674867171754058655489571075835240599245389471903373844"
	"477232199567196536907635807861611975893594479242375219948732"
	"232658525347559700132897669703618084950786716158322180096669"
	"1283408561974344053169261314906179904937744140626";
static const char P5_1100_M1[] =
	"736215182902286267543686617714496511764913503250963634886720"
	"303447061042890263724126368517222458112805778629624017652468"
	"274022207194477016327939623610350308010430206642018861365088"
	"548016323122536672232502783833042864575991611792375989235024"
	"619807894934966586738872103967365732977149733291821221498484"
	"442782680749238000251251377570020396195842780853129030954063"
	"131973146709698422862709189300722665722888512931356996535294"
	"113474413953428754945802717475633041129632547994289822094639"
	"498119418611540255381682271966353954599226982854765406590300"
	"549454674867171754058655489571075835240599245389471903373844"
	"477232199567196536907635807861611975893594479242375219948732"
	"232658525347559700132897669703618084950786716158322180096669"
	"1283408561974344053169261314906179904937744140624";

static void
from_text(Big_t *r, const char *text) {
	memset(r, 0, sizeof(*r));
	assert(asn_REAL_set_decimal(r, text, strlen(text)) == 0);
}

static void
from_octets(Big_t *r, const uint8_t *o, size_t n) {
	memset(r, 0, sizeof(*r));
	r->buf = malloc(n + 1);
	assert(r->buf);
	memcpy(r->buf, o, n);
	r->buf[n] = 0;
	r->size = n;
}

#define	CMP(x, y) REAL_compare(&asn_DEF_REAL, (x), (y))


int
main(void) {
	static const uint8_t p2big[]  = { 0x81, 0x04, 0x4c, 0x01 };	/* 2^1100 */
	static const uint8_t n2big[]  = { 0xc1, 0x04, 0x4c, 0x01 };	/* -2^1100 */
	static const uint8_t p2tiny[] = { 0x81, 0xfb, 0xb4, 0x01 };	/* 2^-1100 */
	static const uint8_t n2tiny[] = { 0xc1, 0xfb, 0xb4, 0x01 };
	Big_t bin, dec;
	char t[2048];
	char eb[128];
	size_t el = sizeof(eb);

	/* 2^1100 against its digits */
	from_octets(&bin, p2big, sizeof(p2big));
	from_text(&dec, P2_1100);
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);	/* equal: base 10 below */
	assert(asn_REAL_cmp_literal(&bin, P2_1100) > 0);
	free(dec.buf);
	from_text(&dec, P2_1100_P1);
	assert(CMP(&dec, &bin) > 0 && CMP(&bin, &dec) < 0);	/* one above */
	assert(asn_REAL_cmp_literal(&bin, P2_1100_P1) < 0);
	free(dec.buf);
	from_text(&dec, P2_1100_M1);
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);	/* one below */
	assert(asn_REAL_cmp_literal(&bin, P2_1100_M1) > 0);
	free(dec.buf);
	/* a fraction of the last digit does not matter: the digits are all there */
	snprintf(t, sizeof(t), "%s.5", P2_1100_M1);
	assert(asn_REAL_cmp_literal(&bin, t) > 0);
	snprintf(t, sizeof(t), "%s.5", P2_1100);
	assert(asn_REAL_cmp_literal(&bin, t) < 0);
	/* trailing zeros of the decimal value are no new digits */
	snprintf(t, sizeof(t), "%s000", P2_1100);
	assert(asn_REAL_cmp_literal(&bin, t) < 0);
	snprintf(t, sizeof(t), "%s000", P2_1100_M1);
	assert(asn_REAL_cmp_literal(&bin, t) < 0);
	free(bin.buf);

	/* the negative of it: the order is reversed */
	from_octets(&bin, n2big, sizeof(n2big));
	snprintf(t, sizeof(t), "-%s", P2_1100);
	from_text(&dec, t);
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);
	assert(asn_REAL_cmp_literal(&bin, t) > 0);
	free(dec.buf);
	snprintf(t, sizeof(t), "-%s", P2_1100_P1);
	from_text(&dec, t);
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);
	assert(asn_REAL_cmp_literal(&bin, t) > 0);
	free(dec.buf);
	snprintf(t, sizeof(t), "-%s", P2_1100_M1);
	from_text(&dec, t);
	assert(CMP(&dec, &bin) > 0 && CMP(&bin, &dec) < 0);
	assert(asn_REAL_cmp_literal(&bin, t) < 0);
	free(dec.buf);
	free(bin.buf);

	/* 2^-1100 = 5^1100 x 10^-1100 */
	from_octets(&bin, p2tiny, sizeof(p2tiny));
	snprintf(t, sizeof(t), "%sE-1100", P5_1100);
	from_text(&dec, t);
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);
	assert(asn_REAL_cmp_literal(&bin, t) > 0);
	free(dec.buf);
	snprintf(t, sizeof(t), "%sE-1100", P5_1100_P1);
	from_text(&dec, t);
	assert(CMP(&dec, &bin) > 0 && CMP(&bin, &dec) < 0);
	assert(asn_REAL_cmp_literal(&bin, t) < 0);
	free(dec.buf);
	snprintf(t, sizeof(t), "%sE-1100", P5_1100_M1);
	from_text(&dec, t);
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);
	assert(asn_REAL_cmp_literal(&bin, t) > 0);
	free(dec.buf);
	free(bin.buf);
	from_octets(&bin, n2tiny, sizeof(n2tiny));
	snprintf(t, sizeof(t), "-%sE-1100", P5_1100_P1);
	from_text(&dec, t);
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);
	assert(asn_REAL_cmp_literal(&bin, t) > 0);
	free(dec.buf);
	snprintf(t, sizeof(t), "-%sE-1100", P5_1100_M1);
	from_text(&dec, t);
	assert(CMP(&dec, &bin) > 0 && CMP(&bin, &dec) < 0);
	assert(asn_REAL_cmp_literal(&bin, t) < 0);
	free(dec.buf);
	free(bin.buf);

	/* far apart, with exponents of any size */
	from_octets(&bin, p2big, sizeof(p2big));
	from_text(&dec, "1E1000000000000000000000");
	assert(CMP(&dec, &bin) > 0 && CMP(&bin, &dec) < 0);
	assert(asn_REAL_cmp_literal(&bin, "1E332") < 0);
	assert(asn_REAL_cmp_literal(&bin, "1E331") > 0);
	free(dec.buf);
	from_text(&dec, "1E-1000000000000000000000");
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);
	free(dec.buf);
	free(bin.buf);
	from_octets(&bin, p2tiny, sizeof(p2tiny));
	from_text(&dec, "1E-1000000000000000000000");
	assert(CMP(&dec, &bin) < 0 && CMP(&bin, &dec) > 0);
	free(dec.buf);
	from_text(&dec, "1E-331");
	assert(CMP(&dec, &bin) > 0);
	free(dec.buf);
	free(bin.buf);

	/* a value range whose bounds are 1e-41 apart: 2^1100 is inside */
	from_octets(&bin, p2big, sizeof(p2big));
	assert(asn_check_constraints(&asn_DEF_Rng, &bin, eb, &el) == 0);
	free(bin.buf);
	from_octets(&bin, n2big, sizeof(n2big));
	el = sizeof(eb);
	assert(asn_check_constraints(&asn_DEF_Rng, &bin, eb, &el) != 0);
	free(bin.buf);
	
	return 0;
}
