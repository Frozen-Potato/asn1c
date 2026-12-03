/*
 * A class field with an inline ENUMERATED type (&crit ENUMERATED { reject,
 * ignore }) takes its value by identifier in an object (CRIT reject). The
 * component relation check refuses a crit that is not the one of the row
 * the id selects (see 214-ioc-inline-enum-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <F.h>

static int
check(const F_t *f) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(&asn_DEF_F, f, err, &errlen);
}

static void
fill(F_t *f, asn_int_t id) {
	memset(f, 0, sizeof(*f));
	f->id = id;
	if(id == 1) {
		f->crit = crit_reject;
		f->v.present = v_PR_BOOLEAN;
		f->v.choice.BOOLEAN = 1;
	} else {
		f->crit = crit_ignore;
		f->v.present = v_PR_INTEGER_0_9_;
		f->v.choice.INTEGER_0_9_ = 5;
	}
}

static void
roundtrip(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
          const F_t *in, const uint8_t *exp, size_t explen) {
	uint8_t buf[256];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	F_t *out = 0;

	er = asn_encode_to_buffer(0, syn, td, in, buf, sizeof(buf));
	assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
	if(exp) {
		assert((size_t)er.encoded == explen);
		assert(memcmp(buf, exp, explen) == 0);
	}
	dr = asn_decode(0, syn, td, (void **)&out, buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert(out->id == in->id && out->crit == in->crit);
	assert(out->v.present == in->v.present);
	assert(check(out) == 0);
	ASN_STRUCT_FREE(*td, out);
}

int
main(void) {
	F_t f1, f2;
	/* the bytes of the same module with a named type for the field */
	static const uint8_t aper[] = { 0x01, 0x00, 0x01, 0x80 };
	static const uint8_t uper[] = { 0x01, 0x00, 0xc0, 0x00 };
	static const uint8_t der[] = { 0x30, 0x0b, 0x80, 0x01, 0x01, 0x81, 0x01,
	                               0x00, 0xa2, 0x03, 0x01, 0x01, 0xff };
	static const uint8_t oer[] = { 0x01, 0x00, 0x01, 0xff };

	fill(&f1, 1);
	fill(&f2, 2);
	assert(check(&f1) == 0);
	assert(check(&f2) == 0);

	roundtrip(&asn_DEF_F, ATS_ALIGNED_BASIC_PER, &f1, aper, sizeof(aper));
	roundtrip(&asn_DEF_F, ATS_UNALIGNED_BASIC_PER, &f1, uper, sizeof(uper));
	roundtrip(&asn_DEF_F, ATS_DER, &f1, der, sizeof(der));
	roundtrip(&asn_DEF_F, ATS_BASIC_OER, &f1, oer, sizeof(oer));
	roundtrip(&asn_DEF_F, ATS_BASIC_XER, &f1, 0, 0);
	roundtrip(&asn_DEF_F, ATS_ALIGNED_BASIC_PER, &f2, 0, 0);

	f1.crit = crit_ignore;		/* not the crit of id 1 */
	assert(check(&f1) != 0);
	f2.crit = crit_reject;		/* not the crit of id 2 */
	assert(check(&f2) != 0);
	return 0;
}
