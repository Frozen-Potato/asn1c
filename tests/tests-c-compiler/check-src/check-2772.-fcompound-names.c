/*
 * X.683 9.7: the sets passed on through 24 templates constrain the last one
 * as they do the first.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Plain.h>
#include <Union.h>
#include <Objects.h>
#include <List.h>
#include <Inner.h>

static int
passes(const asn_TYPE_descriptor_t *td, const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv;
	int ok;

	rv = asn_decode(0, ATS_BASIC_XER, td, &st, xml, strlen(xml));
	ok = rv.code == RC_OK && asn_check_constraints(td, st, 0, 0) == 0;
	ASN_STRUCT_FREE(*td, st);
	return ok;
}

/* Decode the XER text and check the constraints: 1 when both pass */
static int
accepted(const asn_TYPE_descriptor_t *td, const char *head, const char *inner) {
	static char xml[4096];
	void *st = 0;
	asn_dec_rval_t rv;
	size_t len = 0;
	int i, ok;

	len += sprintf(xml + len, "<%s>", td->xml_tag);
	for(i = 0; i < 24; i++) len += sprintf(xml + len, "%s<n>", head);
	len += sprintf(xml + len, "%s", inner);
	for(i = 0; i < 24; i++) len += sprintf(xml + len, "</n>");
	len += sprintf(xml + len, "</%s>", td->xml_tag);

	rv = asn_decode(0, ATS_BASIC_XER, td, &st, xml, len);
	ok = rv.code == RC_OK && asn_check_constraints(td, st, 0, 0) == 0;
	ASN_STRUCT_FREE(*td, st);
	return ok;
}

int
main(int ac, char **av) {
	(void)ac;
	(void)av;

	assert(accepted(&asn_DEF_Plain, "<x>1</x>", "<x>2</x>"));
	assert(!accepted(&asn_DEF_Plain, "<x>1</x>", "<x>3</x>"));
	assert(!accepted(&asn_DEF_Plain, "<x>1</x>", "<x>5</x>"));

	assert(accepted(&asn_DEF_Union, "<x>1</x>", "<x>5</x>"));
	assert(accepted(&asn_DEF_Union, "<x>2</x>", "<x>2</x>"));
	assert(!accepted(&asn_DEF_Union, "<x>1</x>", "<x>3</x>"));

	assert(accepted(&asn_DEF_Objects, "<x>1</x>",
	                "<x>2</x><t><NULL/></t>"));
	assert(accepted(&asn_DEF_Objects, "<x>1</x>",
	                "<x>1</x><t><BOOLEAN><true/></BOOLEAN></t>"));
	assert(!accepted(&asn_DEF_Objects, "<x>1</x>",
	                 "<x>3</x><t><NULL/></t>"));

	assert(passes(&asn_DEF_List,
	              "<List><n><SEQUENCE><x>2</x></SEQUENCE></n></List>"));
	assert(!passes(&asn_DEF_List,
	               "<List><n><SEQUENCE><x>3</x></SEQUENCE></n></List>"));
	assert(passes(&asn_DEF_Inner,
	              "<Inner><n><m><x>5</x></m></n></Inner>"));
	assert(!passes(&asn_DEF_Inner,
	               "<Inner><n><m><x>3</x></m></n></Inner>"));

	return 0;
}
