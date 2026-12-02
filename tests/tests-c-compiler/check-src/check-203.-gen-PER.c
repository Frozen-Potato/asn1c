/*
 * A SEQUENCE OF / SET OF with a SIZE constraint (see
 * 203-seqof-size-OK.asn1): a count of elements above the upper bound is
 * refused at decode in UPER and APER (the 2-bit length code 3 of SIZE(1..3)
 * stands for 4), with the length reason in the optional decode diagnostics,
 * and asn_check_constraints() reports a count outside the SIZE. A size
 * extensible with "..." accepts every count.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Q.h>
#include <T.h>
#include <X.h>
#include <L.h>
#include <F.h>

/* The layout shared by every SEQUENCE OF / SET OF structure above. */
struct list_s {
	void **array;
	int count;
	int size;
	void (*free_)(void *);
};

static asn_dec_rval_t
dec(int aper, asn_dec_diag_t *diag, const asn_TYPE_descriptor_t *td,
    void **sptr, const uint8_t *buf, size_t size) {
	asn_codec_ctx_t ctx;
	memset(&ctx, 0, sizeof(ctx));
	ctx.diag = diag;
	memset(diag, 0, sizeof(*diag));
	if(aper)
		return aper_decode(&ctx, td, sptr, buf, size, 0, 0);
	return uper_decode(&ctx, td, sptr, buf, size, 0, 0);
}

/* The decode must succeed with `count' elements, or (-1) must fail. */
static void
expect(int aper, const asn_TYPE_descriptor_t *td, const uint8_t *buf,
       size_t size, int count) {
	asn_dec_diag_t diag;
	void *p = 0;
	asn_dec_rval_t rv = dec(aper, &diag, td, &p, buf, size);
	if(count < 0) {
		assert(rv.code != RC_OK);
		assert(diag.reason == ASN_DDR_LENGTH);
	} else {
		assert(rv.code == RC_OK);
		assert(((struct list_s *)p)->count == count);
	}
	ASN_STRUCT_FREE(*td, p);
}

static int
check_n(const asn_TYPE_descriptor_t *td, int n) {
	void *p = calloc(1, sizeof(Q_t));
	struct list_s *l = (struct list_s *)p;
	int i, ret;
	assert(p);
	for(i = 0; i < n; i++) {
		BOOLEAN_t *b = (BOOLEAN_t *)calloc(1, sizeof(*b));
		assert(b);
		assert(asn_sequence_add(l, b) == 0);
	}
	ret = asn_check_constraints(td, p, 0, 0);
	ASN_STRUCT_FREE(*td, p);
	return ret;
}

int
main(void) {
	int aper;
	/* 4 elements TFTF: 2-bit code 3 (11), then 1010 */
	static const uint8_t over[] = { 0xe8 };
	/* 3 elements TFT: code 2 (10), then 101 */
	static const uint8_t three[] = { 0xa8 };
	/* 1 element T: code 0 (00), then 1 */
	static const uint8_t one[] = { 0x20 };

	for(aper = 0; aper <= 1; aper++) {
		expect(aper, &asn_DEF_Q, over, sizeof(over), -1);
		expect(aper, &asn_DEF_T, over, sizeof(over), -1);
		expect(aper, &asn_DEF_Q, three, sizeof(three), 3);
		expect(aper, &asn_DEF_T, three, sizeof(three), 3);
		expect(aper, &asn_DEF_Q, one, sizeof(one), 1);
	}

	/* X: extension bit 0 and code 3 is a count of 4 outside of the root */
	{
		static const uint8_t xover[] = { 0x74 };
		static const uint8_t xin[] = { 0x54 };	/* 0, 10, 101 */
		expect(0, &asn_DEF_X, xover, sizeof(xover), -1);
		expect(1, &asn_DEF_X, xover, sizeof(xover), -1);
		expect(0, &asn_DEF_X, xin, sizeof(xin), 3);
		expect(1, &asn_DEF_X, xin, sizeof(xin), 3);
	}

	/* The check after the decode (and for a value built by hand). */
	assert(check_n(&asn_DEF_Q, 0) != 0);
	assert(check_n(&asn_DEF_Q, 1) == 0);
	assert(check_n(&asn_DEF_Q, 3) == 0);
	assert(check_n(&asn_DEF_Q, 4) != 0);
	assert(check_n(&asn_DEF_T, 0) != 0);
	assert(check_n(&asn_DEF_T, 3) == 0);
	assert(check_n(&asn_DEF_T, 4) != 0);
	assert(check_n(&asn_DEF_X, 0) == 0);
	assert(check_n(&asn_DEF_X, 4) == 0);
	assert(check_n(&asn_DEF_X, 100) == 0);
	assert(check_n(&asn_DEF_L, 1) != 0);
	assert(check_n(&asn_DEF_L, 2) == 0);
	assert(check_n(&asn_DEF_L, 50) == 0);
	assert(check_n(&asn_DEF_F, 1) != 0);
	assert(check_n(&asn_DEF_F, 2) == 0);
	assert(check_n(&asn_DEF_F, 3) != 0);

	return 0;
}
