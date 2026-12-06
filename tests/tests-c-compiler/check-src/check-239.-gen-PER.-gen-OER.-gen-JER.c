/*
 * An information object set whose id class field is an INTEGER too wide for
 * asn_int_t (held as INTEGER_t): the row value of the set has the same C
 * representation and descriptor as the id member of the SEQUENCE, so the
 * open type lookup finds the object whatever the codec. The class field is
 * written inline (MI, MS), as a named type (MN), and a narrow inline range
 * (MW) is checked as the unchanged case. The id 18446744073709551615 is the
 * greatest value of the field (X.680 51.3, X.681 9.1). See
 * 239-ios-wide-integer-id-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>

#include <asn_application.h>
#include <MI.h>
#include <MN.h>
#include <MS.h>
#include <MW.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};
#define	NSYNTAXES	(sizeof(syntaxes) / sizeof(syntaxes[0]))

static int
enc(const asn_TYPE_descriptor_t *td, const void *st,
    enum asn_transfer_syntax ats, uint8_t *buf, size_t sz, size_t *out) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, st, buf, sz);
	if(er.encoded < 0 || (size_t)er.encoded > sz) return -1;
	*out = (size_t)er.encoded;
	return 0;
}

/* Encode in every syntax, decode, compare, check, encode again. */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st,
          void (*check)(const void *back, const void *want),
          const char *what) {
	size_t i;
	for(i = 0; i < NSYNTAXES; i++) {
		uint8_t a[512], b[512];
		size_t na, nb;
		void *back = 0;
		asn_dec_rval_t dr;

		if(enc(td, st, syntaxes[i], a, sizeof(a), &na)) {
			fprintf(stderr, "%s: syntax %d: encoding failed\n", what,
				(int)syntaxes[i]);
			exit(EXIT_FAILURE);
		}
		dr = asn_decode(0, syntaxes[i], td, &back, a, na);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s: syntax %d: decoding failed (%d)\n",
				what, (int)syntaxes[i], (int)dr.code);
			exit(EXIT_FAILURE);
		}
		assert(td->op->compare_struct(td, st, back) == 0);
		check(back, st);
		if(enc(td, back, syntaxes[i], b, sizeof(b), &nb)
		   || nb != na || memcmp(a, b, na)) {
			fprintf(stderr, "%s: syntax %d: re-encoding differs\n",
				what, (int)syntaxes[i]);
			exit(EXIT_FAILURE);
		}
		ASN_STRUCT_FREE(*td, back);
	}
}

/* The open type of the decoded id is the one of the object of the id. */
#define	DEFCHECK(T, V)							\
static void								\
check_##T(const void *back, const void *want) {			\
	const T##_t *b = (const T##_t *)back;				\
	const T##_t *w = (const T##_t *)want;				\
	assert(b->V.present == w->V.present);				\
	assert(b->V.present != V##_PR_NOTHING);				\
}
DEFCHECK(MI, vi)
DEFCHECK(MN, vn)
DEFCHECK(MS, vs)
DEFCHECK(MW, vw)

static void
check_unsigned(void) {
	static const struct {
		uintmax_t id;
		int which;	/* 0: Va, 1: Vb, 2: Vc */
	} ids[] = {
		{ 1, 0 }, { 4294967296u, 1 },
		{ (uintmax_t)INT64_MAX, 2 }, { UINT64_MAX, 0 }
	};
	size_t k;

	for(k = 0; k < sizeof(ids) / sizeof(ids[0]); k++) {
		MI_t mi;
		MN_t mn;
		memset(&mi, 0, sizeof(mi));
		memset(&mn, 0, sizeof(mn));
		assert(asn_umax2INTEGER(&mi.id, ids[k].id) == 0);
		assert(asn_umax2INTEGER(&mn.id, ids[k].id) == 0);
		switch(ids[k].which) {
		case 0:
			mi.vi.present = vi_PR_Va; mi.vi.choice.Va.a = 7;
			mn.vn.present = vn_PR_Va; mn.vn.choice.Va.a = 7;
			break;
		case 1:
			mi.vi.present = vi_PR_Vb; mi.vi.choice.Vb.b = 8;
			mn.vn.present = vn_PR_Vb; mn.vn.choice.Vb.b = 8;
			break;
		default:
			mi.vi.present = vi_PR_Vc; mi.vi.choice.Vc.c = 9;
			mn.vn.present = vn_PR_Vc; mn.vn.choice.Vc.c = 9;
			break;
		}
		roundtrip(&asn_DEF_MI, &mi, check_MI, "MI");
		roundtrip(&asn_DEF_MN, &mn, check_MN, "MN");
		ASN_STRUCT_RESET(asn_DEF_MI, &mi);
		ASN_STRUCT_RESET(asn_DEF_MN, &mn);
	}
}

static void
check_signed(void) {
	static const struct {
		intmax_t id;
		int which;
	} ids[] = {
		{ INT64_MIN, 0 }, { -1, 1 }, { INT64_MAX, 2 }
	};
	size_t k;

	for(k = 0; k < sizeof(ids) / sizeof(ids[0]); k++) {
		MS_t ms;
		memset(&ms, 0, sizeof(ms));
		assert(asn_imax2INTEGER(&ms.id, ids[k].id) == 0);
		switch(ids[k].which) {
		case 0:
			ms.vs.present = vs_PR_Va; ms.vs.choice.Va.a = 7;
			break;
		case 1:
			ms.vs.present = vs_PR_Vb; ms.vs.choice.Vb.b = 8;
			break;
		default:
			ms.vs.present = vs_PR_Vc; ms.vs.choice.Vc.c = 9;
			break;
		}
		roundtrip(&asn_DEF_MS, &ms, check_MS, "MS");
		ASN_STRUCT_RESET(asn_DEF_MS, &ms);
	}
}

static void
check_narrow(void) {
	MW_t mw;

	memset(&mw, 0, sizeof(mw));
	mw.id = 65535;
	mw.vw.present = vw_PR_Vb;
	mw.vw.choice.Vb.b = 3;
	roundtrip(&asn_DEF_MW, &mw, check_MW, "MW");
	ASN_STRUCT_RESET(asn_DEF_MW, &mw);
	mw.id = 1;
	mw.vw.present = vw_PR_Va;
	mw.vw.choice.Va.a = 4;
	roundtrip(&asn_DEF_MW, &mw, check_MW, "MW");
	ASN_STRUCT_RESET(asn_DEF_MW, &mw);
}

int
main(void) {
	check_unsigned();
	check_signed();
	check_narrow();
	return 0;
}
