/*
 * Optional groups left out in the objects of an instance of a
 * parameterized class (2733-parameterized-class-optional-groups-OK.asn1,
 * X.681 10.10).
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
		"<a>1</a><v><BOOLEAN><true/></BOOLEAN></v>", "008080c000");
	expect(&asn_DEF_T,
		"<a>2</a><v><NULL></NULL></v>", "0081008000");
	expect(&asn_DEF_T,
		"<a>3</a><v><INTEGER>9</INTEGER></v>", "008181008480");
	expect(&asn_DEF_T,
		"<a>4</a><h>7</h><v><BOOLEAN><true/></BOOLEAN></v>", "8082008380c000");
	expect(&asn_DEF_T,
		"<a>5</a><h>7</h><v><NULL></NULL></v>", "80828083808000");
	expect(&asn_DEF_T,
		"<a>6</a><h>9</h><v><INTEGER>9</INTEGER></v>", "8083008481008480");
	expect(&asn_DEF_T,
		"<a>6</a><h>8</h><v><INTEGER>9</INTEGER></v>", 0);
	expect(&asn_DEF_T,
		"<a>2</a><v><INTEGER>9</INTEGER></v>", 0);
	expect(&asn_DEF_T,
		"<a>1</a><v><NULL></NULL></v>", 0);

	return 0;
}
