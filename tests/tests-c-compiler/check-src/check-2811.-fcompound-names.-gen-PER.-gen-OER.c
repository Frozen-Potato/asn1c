/*
 * A CHOICE value "c : 5" as actual parameter is no open type value
 * (X.680 29.8): it is the DEFAULT of the component.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <C1.h>
#include <C2.h>

/* Whether the DER of the value "a" is empty, being the DEFAULT */
static int
is_default(const asn_TYPE_descriptor_t *td, const char *a) {
	char xml[128];
	unsigned char buf[32];
	void *st = NULL;
	asn_enc_rval_t er;

	snprintf(xml, sizeof(xml), "<%s><a>%s</a></%s>", td->xml_tag, a,
		td->xml_tag);
	assert(xer_decode(NULL, td, &st, xml, strlen(xml)).code == RC_OK);
	er = der_encode_to_buffer(td, st, buf, sizeof(buf));
	assert(er.encoded >= 2);
	ASN_STRUCT_FREE(*td, st);
	return er.encoded == 2;
}

int
main() {
	assert(is_default(&asn_DEF_C1, "<c>5</c>"));
	assert(!is_default(&asn_DEF_C1, "<c>6</c>"));
	assert(!is_default(&asn_DEF_C1, "<d><true/></d>"));
	assert(is_default(&asn_DEF_C2, "<d><true/></d>"));
	assert(!is_default(&asn_DEF_C2, "<c>5</c>"));
	return 0;
}
