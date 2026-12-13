/*
 * FROM (...) EXCEPT FROM (...) excludes strings built only from the subtrahend
 * (X.680 50.2, 51.7.2). See 494-from-except-from-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Sia5.h>
#include <Sutf8.h>

static int
chk_str(const asn_TYPE_descriptor_t *td, const char *s) {
	OCTET_STRING_t v;
	char eb[300];
	size_t el = sizeof(eb);
	v.buf = (uint8_t *)(uintptr_t)s;
	v.size = strlen(s);
	return asn_check_constraints(td, &v, eb, &el);
}

static void
check_per_rt(const asn_TYPE_descriptor_t *td, const char *s) {
	OCTET_STRING_t src;
	uint8_t buf[256];
	asn_enc_rval_t er;
	asn_dec_rval_t dr;
	void *dec = NULL;

	src.buf = (uint8_t *)(uintptr_t)s;
	src.size = strlen(s);
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, &src,
				  buf, sizeof(buf));
	assert(er.encoded > 0);
	dr = asn_decode(0, ATS_UNALIGNED_BASIC_PER, td, &dec, buf,
			(size_t)er.encoded);
	assert(dr.code == RC_OK);
	assert((size_t)dr.consumed == (size_t)er.encoded);
	assert(td->op->compare_struct(td, &src, dec) == 0);
	ASN_STRUCT_FREE(*td, dec);
}

int
main(void) {
	assert(chk_str(&asn_DEF_Sia5, "ae") == 0);
	assert(chk_str(&asn_DEF_Sia5, "a") == 0);
	assert(chk_str(&asn_DEF_Sia5, "e") != 0);
	assert(chk_str(&asn_DEF_Sia5, "ee") != 0);
	assert(chk_str(&asn_DEF_Sia5, "") != 0);
	assert(chk_str(&asn_DEF_Sia5, "1") != 0);
	check_per_rt(&asn_DEF_Sia5, "ae");

	assert(chk_str(&asn_DEF_Sutf8, "a\xc3\xa9") == 0);
	assert(chk_str(&asn_DEF_Sutf8, "a") == 0);
	assert(chk_str(&asn_DEF_Sutf8, "\xc3\xa9") != 0);
	assert(chk_str(&asn_DEF_Sutf8, "\xc3\xa9\xc3\xa9") != 0);
	assert(chk_str(&asn_DEF_Sutf8, "") != 0);
	check_per_rt(&asn_DEF_Sutf8, "a\xc3\xa9");

	return 0;
}
