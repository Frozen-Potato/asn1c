/*
 * A parameterized object of another module in the braces of an actual
 * parameter (2730-imported-object-in-actuals-OK.asn1, X.683 9.8).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Two.h>
#include <Mix.h>
#include <Val.h>
#include <Arg.h>
#include <Enu.h>
#include <Typ.h>
#include <Own.h>
#include <Nwo.h>
#include <Nam.h>
#include <Unu.h>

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
	/* po{4}: I of the module of po, 0..7, in 3 bits */
	expect(&asn_DEF_Two,
		"<a>4</a><v><I>7</I></v>", "010401e0");
	expect(&asn_DEF_Two,
		"<a>4</a><v><I>8</I></v>", 0);
	expect(&asn_DEF_Two,
		"<a>5</a><v><I>6</I></v>", "010501c0");
	expect(&asn_DEF_Two,
		"<a>5</a><v><I>200</I></v>", 0);
	/* the I written here and in o is this module's, 0..255 */
	expect(&asn_DEF_Mix,
		"<a>4</a><v><I>7</I></v>", "010401e0");
	expect(&asn_DEF_Mix,
		"<a>4</a><v><I>200</I></v>", 0);
	expect(&asn_DEF_Mix,
		"<a>2</a><v><I>200</I></v>", "010201c8");
	expect(&asn_DEF_Mix,
		"<a>6</a><v><I>200</I></v>", "010601c8");
	expect(&asn_DEF_Mix,
		"<a>1</a><v><BOOLEAN><true/></BOOLEAN></v>", "01010180");
	/* the dummy in a constraint of the body */
	expect(&asn_DEF_Val,
		"<a>4</a><v><INTEGER>4</INTEGER></v>", "01040180");
	expect(&asn_DEF_Val,
		"<a>4</a><v><INTEGER>5</INTEGER></v>", 0);
	/* max of this module, 200, is the actual parameter */
	expect(&asn_DEF_Arg,
		"<a>200</a><v><INTEGER>200</INTEGER></v>", "0200c801c8");
	expect(&asn_DEF_Arg,
		"<a>200</a><v><INTEGER>201</INTEGER></v>", 0);
	/* E of the module of po is { x, y, z } */
	expect(&asn_DEF_Enu,
		"<a>4</a><v><E><x/></E></v>", "01040100");
	expect(&asn_DEF_Enu,
		"<a>4</a><v><E><z/></E></v>", "01040180");
	/* the type actual I is this module's, the I of the body not */
	expect(&asn_DEF_Typ,
		"<a>4</a><v><SEQUENCE><d>200</d><i>5</i></SEQUENCE></v>", "010402c8a0");
	expect(&asn_DEF_Typ,
		"<a>4</a><v><SEQUENCE><d>200</d><i>50</i></SEQUENCE></v>", 0);
	expect(&asn_DEF_Own,
		"<p><a>4</a><v><I>200</I></v></p><q><a>4</a><v><I>7</I></v></q>", "010401c8010401e0");
	expect(&asn_DEF_Own,
		"<p><a>4</a><v><I>200</I></v></p><q><a>4</a><v><I>200</I></v></q>", 0);
	expect(&asn_DEF_Nwo,
		"<q><a>7</a><v><I>7</I></v></q><p><a>7</a><v><I>200</I></v></p>", "010701e0010701c8");
	expect(&asn_DEF_Nwo,
		"<q><a>7</a><v><I>200</I></v></q><p><a>7</a><v><I>200</I></v></p>", 0);
	expect(&asn_DEF_Nam,
		"<a>9</a><v><I>7</I></v>", "010901e0");
	expect(&asn_DEF_Nam,
		"<a>9</a><v><I>8</I></v>", 0);
	expect(&asn_DEF_Nam,
		"<a>8</a><v><I>7</I></v>", "010801e0");
	expect(&asn_DEF_Nam,
		"<a>8</a><v><I>8</I></v>", 0);
	/* an unused dummy (X.683 8.6) */
	expect(&asn_DEF_Unu,
		"<a>3</a><v><I>7</I></v>", "010301e0");
	expect(&asn_DEF_Unu,
		"<a>3</a><v><I>8</I></v>", 0);

	return 0;
}
