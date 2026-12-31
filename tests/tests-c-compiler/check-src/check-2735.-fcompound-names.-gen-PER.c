/*
 * A contained subtype of a column of an object set
 * (2735-contained-table-column-OK.asn1, X.680 51.3, X.682 10.6).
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
		"<v>2</v>", "80000408");
	expect(&asn_DEF_T,
		"<v>9</v>", "80000424");
	expect(&asn_DEF_T,
		"<v>3</v>", 0);
	expect(&asn_DEF_T,
		"<u>1</u>", "40000404");
	expect(&asn_DEF_T,
		"<u>12</u>", "40000430");
	expect(&asn_DEF_T,
		"<u>5</u>", 0);
	expect(&asn_DEF_T,
		"<i>1</i>", "20000404");
	expect(&asn_DEF_T,
		"<i>3</i>", 0);
	expect(&asn_DEF_T,
		"<x>0</x>", "10000400");
	expect(&asn_DEF_T,
		"<x>8</x>", "10000420");
	expect(&asn_DEF_T,
		"<x>2</x>", 0);
	expect(&asn_DEF_T,
		"<x>7</x>", 0);
	expect(&asn_DEF_T,
		"<r>2</r>", "080080");
	expect(&asn_DEF_T,
		"<r>5</r>", 0);
	expect(&asn_DEF_T,
		"<w>9</w>", "04000424");
	expect(&asn_DEF_T,
		"<w>99</w>", 0);
	expect(&asn_DEF_T,
		"<e>5</e>", "02000414");
	expect(&asn_DEF_T,
		"<f>5</f>", "01000414");
	expect(&asn_DEF_T,
		"<n>7</n>", "0080041c");
	expect(&asn_DEF_T,
		"<n>5</n>", 0);
	expect(&asn_DEF_T,
		"<m>20</m>", "00400450");
	expect(&asn_DEF_T,
		"<m>3</m>", 0);
	expect(&asn_DEF_T,
		"<p>9</p>", "00200424");
	expect(&asn_DEF_T,
		"<p>3</p>", 0);
	expect(&asn_DEF_T,
		"<c>4</c>", "00100410");
	expect(&asn_DEF_T,
		"<c>5</c>", 0);
	expect(&asn_DEF_T,
		"<q>2</q>", "00080408");
	expect(&asn_DEF_T,
		"<q>20</q>", "00080450");
	expect(&asn_DEF_T,
		"<q>3</q>", 0);
	expect(&asn_DEF_T,
		"<z><true/><false/></z>", "00040a");
	expect(&asn_DEF_T,
		"<z><true/></z>", 0);

	return 0;
}
