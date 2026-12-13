/*
 * ALL EXCEPT constraints on strings and integers (X.680 50.2, 51.2).
 * See 498-all-except-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SA.h>
#include <SB.h>
#include <SC.h>
#include <SD.h>
#include <IA.h>
#include <Rec.h>

static int
chk(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[300];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el);
}

static int
chk_str(const asn_TYPE_descriptor_t *td, const char *s) {
	OCTET_STRING_t v;
	v.buf = (uint8_t *)(uintptr_t)s;
	v.size = strlen(s);
	return chk(td, &v);
}

int
main(void) {
	IA_t ia;
	Rec_t rec;
	uint8_t buf[256];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	SA_t *dec = NULL;
	OCTET_STRING_t src;

	assert(chk_str(&asn_DEF_SA, "abc") != 0);
	assert(chk_str(&asn_DEF_SA, "abd") == 0);
	assert(chk_str(&asn_DEF_SA, "") == 0);

	assert(chk_str(&asn_DEF_SB, "a") != 0);
	assert(chk_str(&asn_DEF_SB, "b") != 0);
	assert(chk_str(&asn_DEF_SB, "c") == 0);

	assert(chk_str(&asn_DEF_SC, "a") != 0);
	assert(chk_str(&asn_DEF_SC, "") == 0);
	assert(chk_str(&asn_DEF_SC, "ab") == 0);

	assert(chk_str(&asn_DEF_SD, "a") != 0);
	assert(chk_str(&asn_DEF_SD, "aa") != 0);
	assert(chk_str(&asn_DEF_SD, "") != 0);
	assert(chk_str(&asn_DEF_SD, "ab") == 0);
	assert(chk_str(&asn_DEF_SD, "b") == 0);

	ia = 5; assert(chk(&asn_DEF_IA, &ia) != 0);
	ia = 4; assert(chk(&asn_DEF_IA, &ia) == 0);
	ia = 6; assert(chk(&asn_DEF_IA, &ia) == 0);

	memset(&rec, 0, sizeof(rec));
	rec.s.buf = (uint8_t *)(uintptr_t)"abd";
	rec.s.size = 3;
	rec.n = 4;
	assert(chk(&asn_DEF_Rec, &rec) == 0);
	rec.s.buf = (uint8_t *)(uintptr_t)"abc";
	assert(chk(&asn_DEF_Rec, &rec) != 0);
	rec.s.buf = (uint8_t *)(uintptr_t)"abd";
	rec.n = 5;
	assert(chk(&asn_DEF_Rec, &rec) != 0);

	/* PER round-trip on SA */
	src.buf = (uint8_t *)(uintptr_t)"abd";
	src.size = 3;
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_SA, &src,
				  buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_SA, (void **)&dec,
			buf, (size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert((size_t)dr.consumed == (size_t)er.encoded);
	ASN_STRUCT_FREE(asn_DEF_SA, dec);

	return 0;
}
