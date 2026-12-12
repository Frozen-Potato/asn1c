/*
 * With -fwide-types a REAL value range is checked on the digits of a base 10
 * value (X.680 51.4.2 NOTE, 21.8): a value that differs from an end below the
 * precision of a double is on its side of it, and a value beyond the range of
 * a double is ordered as the number it is, not refused. See
 * 355-real-range-digits-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Tenth.h>
#include <Above.h>
#include <Below.h>
#include <Wide.h>
#include <Capped.h>
#include <Both.h>

/* <tag>value</tag> decoded as XER; is it accepted by the constraint? */
static int
accepts(const asn_TYPE_descriptor_t *td, const char *value) {
	char text[1024], eb[256];
	size_t el = sizeof(eb);
	void *p = 0;
	asn_dec_rval_t rv;
	int r;

	snprintf(text, sizeof(text), "<%s>%s</%s>", td->xml_tag, value,
	         td->xml_tag);
	rv = asn_decode(0, ATS_BASIC_XER, td, &p, text, strlen(text));
	if(rv.code != RC_OK) { fprintf(stderr, "%s: not decoded\n", value); abort(); }
	r = asn_check_constraints(td, p, eb, &el) == 0;
	ASN_STRUCT_FREE(*td, p);
	return r;
}

int
main(void) {
	/* the digits, not the double: 0.1 reads back as the double of 0.1 */
	assert(accepts(&asn_DEF_Tenth, "0.1"));
	assert(accepts(&asn_DEF_Tenth, "0.1000000000000000055511151231257827"));
	assert(!accepts(&asn_DEF_Tenth, "0.09999999999999999999999999"));
	assert(!accepts(&asn_DEF_Tenth, "0.0999"));
	assert(accepts(&asn_DEF_Tenth, "0.2"));
	assert(!accepts(&asn_DEF_Tenth, "0.20000000000000000000001"));
	assert(!accepts(&asn_DEF_Above, "0.1"));
	assert(accepts(&asn_DEF_Above, "0.10000000000000000000001"));
	assert(accepts(&asn_DEF_Below, "0.19999999999999999999999"));
	assert(!accepts(&asn_DEF_Below, "0.2"));
	/* beyond the range of a double */
	assert(accepts(&asn_DEF_Wide, "1E400"));
	assert(accepts(&asn_DEF_Wide, "1E-400"));
	assert(!accepts(&asn_DEF_Wide, "-1E-400"));
	assert(!accepts(&asn_DEF_Wide, "-1E400"));
	assert(accepts(&asn_DEF_Capped, "-1E400"));
	assert(accepts(&asn_DEF_Capped, "1E299"));
	assert(!accepts(&asn_DEF_Capped, "1E400"));
	assert(!accepts(&asn_DEF_Capped, "1.0000000000000000000000000001E300"));
	assert(accepts(&asn_DEF_Capped, "1E300"));
	assert(accepts(&asn_DEF_Both, "1E-400"));
	assert(!accepts(&asn_DEF_Both, "1E400"));
	assert(!accepts(&asn_DEF_Both, "-1E400"));
	/* a base 2 value is by its number */
	{
		Tenth_t *p = calloc(1, sizeof(*p));
		char eb[256];
		size_t el = sizeof(eb);
		assert(p && asn_double2REAL(p, 0.15) == 0);
		assert(asn_check_constraints(&asn_DEF_Tenth, p, eb, &el) == 0);
		assert(asn_double2REAL(p, 0.3) == 0);
		el = sizeof(eb);
		assert(asn_check_constraints(&asn_DEF_Tenth, p, eb, &el) != 0);
		ASN_STRUCT_FREE(asn_DEF_Tenth, p);
	}
	return 0;
}
