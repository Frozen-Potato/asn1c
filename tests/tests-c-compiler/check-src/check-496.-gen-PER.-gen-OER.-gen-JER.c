/*
 * Commutative SIZE/single-value unions, intersections, and EXCEPT (X.680 50.2).
 * See 496-size-union-singleval-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <S1.h>
#include <S2.h>
#include <S3.h>
#include <S4.h>
#include <S5.h>
#include <S6.h>
#include <S7.h>

static int
chk_str(const asn_TYPE_descriptor_t *td, const char *s) {
	OCTET_STRING_t v;
	char eb[300];
	size_t el = sizeof(eb);
	v.buf = (uint8_t *)(uintptr_t)s;
	v.size = strlen(s);
	return asn_check_constraints(td, &v, eb, &el);
}

int
main(void) {
	assert(chk_str(&asn_DEF_S1, "a") == 0);
	assert(chk_str(&asn_DEF_S1, "abc") == 0);
	assert(chk_str(&asn_DEF_S1, "ab") != 0);

	assert(chk_str(&asn_DEF_S2, "a") == 0);
	assert(chk_str(&asn_DEF_S2, "abc") == 0);
	assert(chk_str(&asn_DEF_S2, "ab") != 0);

	assert(chk_str(&asn_DEF_S3, "ab") == 0);
	assert(chk_str(&asn_DEF_S3, "abcdef") == 0);
	assert(chk_str(&asn_DEF_S3, "abcd") == 0); /* extensible SIZE (1..3, ...) */

	assert(chk_str(&asn_DEF_S4, "\xce\xb1") == 0);
	assert(chk_str(&asn_DEF_S4, "\xce\xb1\xce\xb2\xce\xb3") == 0);
	assert(chk_str(&asn_DEF_S4, "\xce\xb1\xce\xb2") != 0);

	assert(chk_str(&asn_DEF_S5, "a") == 0);
	assert(chk_str(&asn_DEF_S5, "abcd") != 0);
	assert(chk_str(&asn_DEF_S6, "a") == 0);
	assert(chk_str(&asn_DEF_S6, "abcd") != 0);

	assert(chk_str(&asn_DEF_S7, "a") == 0);
	assert(chk_str(&asn_DEF_S7, "abc") == 0);
	assert(chk_str(&asn_DEF_S7, "ab") != 0);

	return 0;
}
