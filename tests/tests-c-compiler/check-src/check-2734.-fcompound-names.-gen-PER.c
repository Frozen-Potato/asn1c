/*
 * A field "&d X" of an instance of a parameterized class in a table
 * constraint (2734-parameterized-class-typed-field-OK.asn1, X.681 14.3).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <B.h>
#include <C.h>
#include <R.h>
#include <I.h>
#include <F.h>
#include <H.h>
#include <V.h>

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
	expect(&asn_DEF_B,
		"<a>1</a><d>100</d><e>200</e>", "808080b201006400");
	expect(&asn_DEF_B,
		"<a>1</a><d>101</d><e>200</e>", 0);
	expect(&asn_DEF_B,
		"<a>1</a><d>100</d><e>201</e>", 0);
	expect(&asn_DEF_B,
		"<a>2</a><e>7</e>", "0081008380");
	expect(&asn_DEF_C,
		"<a>1</a><d>5</d>", "8080d0");
	expect(&asn_DEF_C,
		"<a>1</a><d>6</d>", 0);
	expect(&asn_DEF_C,
		"<a>1</a><d>8</d>", 0);
	expect(&asn_DEF_C,
		"<a>2</a>", "008100");
	expect(&asn_DEF_R,
		"<a>1</a><d>12</d><e>13</e>", "8080e680");
	expect(&asn_DEF_R,
		"<a>1</a><d>11</d><e>13</e>", 0);
	expect(&asn_DEF_R,
		"<a>1</a><d>12</d><e>7</e>", 0);
	expect(&asn_DEF_R,
		"<a>2</a><e>7</e>", "008138");
	expect(&asn_DEF_I,
		"<a>1</a><d>40</d>", "8080d0");
	expect(&asn_DEF_I,
		"<a>1</a><d>41</d>", 0);
	expect(&asn_DEF_F,
		"<a>1</a><d>2</d>", "8080c0");
	expect(&asn_DEF_F,
		"<a>1</a><d>3</d>", 0);
	expect(&asn_DEF_H,
		"<a>1</a><d>6</d>", "8080808300");
	expect(&asn_DEF_H,
		"<a>1</a><d>7</d>", 0);
	expect(&asn_DEF_V,
		"<a>1</a><b>5</b>", "01010105");
	expect(&asn_DEF_V,
		"<a>1</a><b>4</b>", 0);

	return 0;
}
