/*
 * "Module.po{...}" in the braces of an actual parameter
 * (2732-external-object-in-actuals-OK.asn1, X.680 14.5).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <One.h>
#include <Two.h>
#include <Set.h>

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
	expect(&asn_DEF_One,
		"<a>4</a><v><I>7</I></v>", "010401e0");
	expect(&asn_DEF_One,
		"<a>4</a><v><I>8</I></v>", 0);
	expect(&asn_DEF_One,
		"<a>5</a><v><I>1</I></v>", 0);
	expect(&asn_DEF_Two,
		"<a>4</a><v><I>7</I></v>", "010401e0");
	expect(&asn_DEF_Two,
		"<a>5</a><v><I>7</I></v>", "010501e0");
	expect(&asn_DEF_Two,
		"<a>5</a><v><I>8</I></v>", 0);
	expect(&asn_DEF_Two,
		"<a>2</a><v><I>200</I></v>", "010201c8");
	expect(&asn_DEF_Set,
		"<a>6</a><v><I>7</I></v>", "010601e0");
	expect(&asn_DEF_Set,
		"<a>6</a><v><I>8</I></v>", 0);
	expect(&asn_DEF_Set,
		"<a>2</a><v><I>200</I></v>", "010201c8");
	expect(&asn_DEF_Set,
		"<a>4</a><v><I>1</I></v>", 0);

	return 0;
}
