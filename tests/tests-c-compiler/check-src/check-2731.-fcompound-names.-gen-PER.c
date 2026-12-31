/*
 * A parameterized value of an ENUMERATED type of another module
 * (2731-imported-enum-value-OK.asn1, X.680 20.8, X.683 9.2).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <T.h>

/*
 * Whether the value of the XER text is decoded and passes; a value which
 * passes gives these UPER bytes and is read back.
 */
static void
expect(const asn_TYPE_descriptor_t *td, const char *body, const char *uper) {
	char xer[512];
	char hex[128];
	unsigned char buf[60];
	void *st = 0, *back = 0;
	asn_dec_rval_t dr;
	asn_enc_rval_t er;
	int ok, i;

	snprintf(xer, sizeof(xer), "<%s>%s</%s>", td->xml_tag, body,
		 td->xml_tag);
	dr = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
	ok = dr.code == RC_OK && asn_check_constraints(td, st, 0, 0) == 0;
	if(!uper) {
		assert(!ok);
		ASN_STRUCT_FREE(*td, st);
		return;
	}
	assert(ok);
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, st, buf,
				  sizeof(buf));
	assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(buf));
	for(i = 0; i < er.encoded; i++)
		snprintf(hex + 2 * i, sizeof(hex) - 2 * i, "%02x", buf[i]);
	if(strcmp(hex, uper)) {
		printf("%s: %s, expected %s\n", xer, hex, uper);
		assert(!"the bytes differ");
	}
	dr = asn_decode(0, ATS_UNALIGNED_BASIC_PER, td, &back, buf,
			er.encoded);
	assert(dr.code == RC_OK);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*td, back);
}

int
main() {
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>2</h><i>77</i><l><b/></l><m><b/></m><o><true/></o>", "0558");
	expect(&asn_DEF_T,
		"<f><a/></f><g><b/></g><h>2</h><i>77</i><l><b/></l><m><b/></m><o><true/></o>", 0);
	expect(&asn_DEF_T,
		"<f><b/></f><g><a/></g><h>2</h><i>77</i><l><b/></l><m><b/></m><o><true/></o>", 0);
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>22</h><i>77</i><l><b/></l><m><b/></m><o><true/></o>", 0);
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>2</h><i>2</i><l><b/></l><m><b/></m><o><true/></o>", 0);
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>2</h><i>77</i><l><c/></l><m><b/></m><o><true/></o>", 0);
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>2</h><i>77</i><l><a/></l><m><b/></m><o><true/></o>", "0518");
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>2</h><i>77</i><l><b/></l><m><a/></m><o><true/></o>", 0);
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>2</h><i>77</i><l><b/></l><m><b/></m><o><false/></o>", 0);
	/* a DEFAULT value is written as absent: the same bytes */
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>2</h><i>77</i><j><b/></j><k><b/></k><l><b/></l><m><b/></m><n>2</n><o><true/></o><p>1001</p>", "15582480");
	expect(&asn_DEF_T,
		"<f><b/></f><g><b/></g><h>2</h><i>77</i><j><a/></j><k><c/></k><l><b/></l><m><b/></m><n>1</n><o><true/></o><p>1</p>", "f5a5010180c0");

	return 0;
}
