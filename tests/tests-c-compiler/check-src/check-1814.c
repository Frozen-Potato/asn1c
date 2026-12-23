/*
 * Undefined behaviour, reported by UBSan:
 * - the generated permitted-alphabet check added 0 to the null pointer of an
 *   empty string;
 * - so did the XER decoder of an INTEGER or a string with an empty element;
 * - the generated UniversalString check shifted an int into its sign bit.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Ia5.h>
#include <Utf.h>
#include <Bmp.h>
#include <Univ.h>
#include <Int.h>
#include <Str.h>

/* An empty string that has no buffer at all */
static void
check_empty(const asn_TYPE_descriptor_t *td) {
	OCTET_STRING_t st;
	memset(&st, 0, sizeof(st));
	assert(asn_check_constraints(td, &st, 0, 0) == 0);
}

static void
check_univ(void) {
	static uint8_t high[] = {0x80, 0, 0, 0x41, 0xff, 0xff, 0xff, 0xff};
	static uint8_t good[] = {0, 0, 0, 0x41};
	UniversalString_t st;
	memset(&st, 0, sizeof(st));
	st.buf = good;
	st.size = sizeof(good);
	assert(asn_check_constraints(&asn_DEF_Univ, &st, 0, 0) == 0);
	st.buf = high;
	st.size = sizeof(high);
	assert(asn_check_constraints(&asn_DEF_Univ, &st, 0, 0) != 0);
}

static void
check_integer_xer(const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv =
	    asn_decode(0, ATS_BASIC_XER, &asn_DEF_Int, &st, xml, strlen(xml));
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_Int, st);
}

/* A UTF8String without a buffer is refused as a whole (not well-formed). */
static void
check_empty_utf8(void) {
	UTF8String_t st;
	memset(&st, 0, sizeof(st));
	assert(asn_check_constraints(&asn_DEF_Utf, &st, 0, 0) != 0);
}

static void
check_strings_xer(const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv =
	    asn_decode(0, ATS_BASIC_XER, &asn_DEF_Str, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	ASN_STRUCT_FREE(asn_DEF_Str, st);
}

int
main(void) {
	check_empty_utf8();
	check_empty(&asn_DEF_Ia5);
	check_empty(&asn_DEF_Bmp);
	check_empty(&asn_DEF_Univ);
	check_univ();
	check_integer_xer("<Int><i></i></Int>");
	check_integer_xer("<Int><i/></Int>");
	check_strings_xer("<Str><o></o><u></u><t></t><g></g><b></b></Str>");
	check_strings_xer("<Str><o/><u/><t/><g/><b/></Str>");
	printf("OK\n");
	return 0;
}
