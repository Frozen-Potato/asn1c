#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <P.h>
#include <PL.h>
#include <PO.h>
#include <PD.h>
#include <PN.h>

static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

/* Round trip through every codec: the decoded value passes the checks */
static void
roundtrip(const char *name, const asn_TYPE_descriptor_t *td, const void *src) {
	size_t i;
	char err[256];
	size_t errlen = sizeof(err);
	if(asn_check_constraints(td, src, err, &errlen) != 0) {
		fprintf(stderr, "%s: constraints of the source: %s\n", name, err);
		abort();
	}
	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(NULL, codecs[i], td, src);
		void *dec = NULL;
		asn_dec_rval_t dr;
		if(er.result.encoded < 0 || !er.buffer) {
			fprintf(stderr, "%s codec %zu encode failed\n", name, i);
			abort();
		}
		dr = asn_decode(NULL, codecs[i], td, &dec, er.buffer,
				(size_t)er.result.encoded);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s codec %zu decode code=%d\n", name, i, dr.code);
			abort();
		}
		if(asn_check_constraints(td, dec, NULL, NULL) != 0) {
			fprintf(stderr, "%s codec %zu: constraints\n", name, i);
			abort();
		}
		ASN_STRUCT_FREE(*td, dec);
		free(er.buffer);
	}
}

/*
 * The ids of the object set are written in base 10, which is another value
 * than the same number in base 2 (X.680 21.3 NOTE): the keys here are base
 * 10, the NR3 form of ISO 6093 (X.690 8.5.8), 0x03 and the text.
 */
static void
real_set(REAL_t *r, double d) {
	char buf[64];
	int n = snprintf(buf + 1, sizeof(buf) - 1, "%.1fE0", d);
	assert(n > 0);
	buf[0] = 0x03;
	assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)r, buf, n + 1) == 0);
}

int
main(void) {
	P_t p;
	PN_t pn;
	PL_t pl;
	PO_t po;
	PD_t pd;
	REAL_t *r;

	/* a value of the object set, of the range */
	memset(&p, 0, sizeof(p));
	real_set(&p.id, 1.5);
	p.val.present = P__val_PR_BOOLEAN;
	p.val.choice.BOOLEAN = 1;
	roundtrip("P-1.5", &asn_DEF_P, &p);
	real_set(&p.id, 2.5);
	p.val.present = P__val_PR_INTEGER;
	memset(&p.val.choice, 0, sizeof(p.val.choice));
	assert(asn_long2INTEGER(&p.val.choice.INTEGER, 5) == 0);
	roundtrip("P-2.5", &asn_DEF_P, &p);

	/* in the range but not in the set, and out of the range */
	real_set(&p.id, 3.5);
	assert(asn_check_constraints(&asn_DEF_P, &p, NULL, NULL) != 0);
	real_set(&p.id, 11);
	assert(asn_check_constraints(&asn_DEF_P, &p, NULL, NULL) != 0);
	real_set(&p.id, -1);
	assert(asn_check_constraints(&asn_DEF_P, &p, NULL, NULL) != 0);
	ASN_STRUCT_RESET(asn_DEF_P, &p);

	/* a REAL without a range */
	memset(&pn, 0, sizeof(pn));
	real_set(&pn.id, 2.5);
	pn.val.present = PN__val_PR_INTEGER;
	memset(&pn.val.choice, 0, sizeof(pn.val.choice));
	assert(asn_long2INTEGER(&pn.val.choice.INTEGER, 7) == 0);
	roundtrip("PN-2.5", &asn_DEF_PN, &pn);
	real_set(&pn.id, 100);
	assert(asn_check_constraints(&asn_DEF_PN, &pn, NULL, NULL) != 0);
	ASN_STRUCT_RESET(asn_DEF_PN, &pn);

	/* SEQUENCE OF a value field */
	memset(&pl, 0, sizeof(pl));
	r = calloc(1, sizeof(*r));
	assert(r);
	real_set(r, 1.5);
	assert(ASN_SEQUENCE_ADD(&pl.ids.list, r) == 0);
	r = calloc(1, sizeof(*r));
	assert(r);
	real_set(r, 2.5);
	assert(ASN_SEQUENCE_ADD(&pl.ids.list, r) == 0);
	roundtrip("PL", &asn_DEF_PL, &pl);
	r = calloc(1, sizeof(*r));
	assert(r);
	real_set(r, 11);
	assert(ASN_SEQUENCE_ADD(&pl.ids.list, r) == 0);
	assert(asn_check_constraints(&asn_DEF_PL, &pl, NULL, NULL) != 0);
	ASN_STRUCT_RESET(asn_DEF_PL, &pl);

	/* OPTIONAL: absent, then given */
	memset(&po, 0, sizeof(po));
	roundtrip("PO-absent", &asn_DEF_PO, &po);
	po.id = calloc(1, sizeof(*po.id));
	assert(po.id);
	real_set(po.id, 1.5);
	po.val = calloc(1, sizeof(*po.val));
	assert(po.val);
	po.val->present = PO__val_PR_BOOLEAN;
	po.val->choice.BOOLEAN = 0;
	roundtrip("PO-given", &asn_DEF_PO, &po);
	real_set(po.id, 11);
	assert(asn_check_constraints(&asn_DEF_PO, &po, NULL, NULL) != 0);
	ASN_STRUCT_RESET(asn_DEF_PO, &po);

	/* DEFAULT 2.5: absent, the default, another value */
	memset(&pd, 0, sizeof(pd));
	pd.val.present = PD__val_PR_INTEGER;
	memset(&pd.val.choice, 0, sizeof(pd.val.choice));
	assert(asn_long2INTEGER(&pd.val.choice.INTEGER, 5) == 0);
	roundtrip("PD-absent", &asn_DEF_PD, &pd);
	pd.id = calloc(1, sizeof(*pd.id));
	assert(pd.id);
	real_set(pd.id, 2.5);
	roundtrip("PD-dflt", &asn_DEF_PD, &pd);
	real_set(pd.id, 1.5);
	ASN_STRUCT_RESET(asn_DEF_INTEGER, &pd.val.choice.INTEGER);
	pd.val.present = PD__val_PR_BOOLEAN;
	pd.val.choice.BOOLEAN = 1;
	roundtrip("PD-other", &asn_DEF_PD, &pd);
	real_set(pd.id, 11);
	assert(asn_check_constraints(&asn_DEF_PD, &pd, NULL, NULL) != 0);
	ASN_STRUCT_RESET(asn_DEF_PD, &pd);

	printf("OK\n");
	return 0;
}
