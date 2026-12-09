/*
 * An open type whose id the extensible object set does not know, in XER
 * (see 274-open-type-unknown-xer-OK.asn1). The XER decoder keeps the XML
 * element of the value as it was read (the unknown alternative, codec
 * OPEN_TYPE_RAW_XER) like the other decoders keep their octets, and the XER
 * encoder writes it back (X.681 12.9, 14.10; X.693 8.5). The value is not
 * converted to another codec: it can only be written back as XER. The
 * closed set still refuses the id (X.681 12.8), and a known id selects its
 * type as before.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <CSeq.h>
#include <ESeq.h>
#include <ESet.h>
#include <EOpt.h>
#include <EAdd.h>
#include <Outer.h>
#include <Late.h>
#include <Attr.h>

static asn_dec_rval_t
dec_xer(asn_TYPE_descriptor_t *td, void **st, const char *xml) {
	return asn_decode(0, ATS_BASIC_XER, td, st, xml, strlen(xml));
}

static int
is_raw_xer(const OPEN_TYPE_raw_t *r, const char *elem) {
	return r->codec == OPEN_TYPE_RAW_XER && r->raw.size == strlen(elem)
	       && memcmp(r->raw.buf, elem, r->raw.size) == 0;
}

/* encode to XER, decode that again, compare, and refuse the other codecs */
static void
roundtrip(asn_TYPE_descriptor_t *td, void *st, const char *must_contain) {
	asn_encode_to_new_buffer_result_t er, er2, er3;
	void *back = 0;
	asn_dec_rval_t rv;
	char err[200];
	size_t errlen = sizeof(err);

	assert(asn_check_constraints(td, st, err, &errlen) == 0);
	er = asn_encode_to_new_buffer(0, ATS_BASIC_XER, td, st);
	assert(er.buffer && er.result.encoded > 0);
	assert(strstr((const char *)er.buffer, must_contain) != 0);
	rv = asn_decode(0, ATS_BASIC_XER, td, &back, er.buffer,
	                (size_t)er.result.encoded);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, st, back) == 0);
	er2 = asn_encode_to_new_buffer(0, ATS_BASIC_XER, td, back);
	assert(er2.buffer && er2.result.encoded == er.result.encoded);
	assert(memcmp(er.buffer, er2.buffer, (size_t)er.result.encoded) == 0);
	/* canonical XER is the same element */
	free(er2.buffer);
	er2 = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, td, st);
	assert(er2.buffer && er2.result.encoded > 0);
	assert(strstr((const char *)er2.buffer, must_contain) != 0);
	/* no other codec writes a value read from XER */
	er3 = asn_encode_to_new_buffer(0, ATS_DER, td, st);
	assert(!er3.buffer || er3.result.encoded <= 0);
	free(er3.buffer);
	er3 = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, td, st);
	assert(!er3.buffer || er3.result.encoded <= 0);
	free(er3.buffer);
	er3 = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER, td, st);
	assert(!er3.buffer || er3.result.encoded <= 0);
	free(er3.buffer);
	free(er.buffer);
	free(er2.buffer);
	ASN_STRUCT_FREE(*td, back);
}

/* a value read from DER is written back as DER only; XER refuses it */
static void
from_der(asn_TYPE_descriptor_t *td, const uint8_t *der, size_t len) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_DER, td, &st, der, len);
	asn_encode_to_new_buffer_result_t er;
	assert(rv.code == RC_OK);
	er = asn_encode_to_new_buffer(0, ATS_DER, td, st);
	assert(er.buffer && (size_t)er.result.encoded == len);
	assert(memcmp(er.buffer, der, len) == 0);
	free(er.buffer);
	er = asn_encode_to_new_buffer(0, ATS_BASIC_XER, td, st);
	assert(!er.buffer || er.result.encoded <= 0);
	free(er.buffer);
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	void *st;
	asn_dec_rval_t rv;
	size_t n;
	const char *xml;
	char err[200];
	size_t errlen;

	/* the flat shape: the id, then the open type */
	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st,
	    "<ESeq><id>9</id><val><OCTET_STRING>41</OCTET_STRING></val></ESeq>");
	assert(rv.code == RC_OK);
	assert(((ESeq_t *)st)->id == 9);
	assert(((ESeq_t *)st)->val.present == ESeq__val_PR_unknown);
	assert(is_raw_xer(&((ESeq_t *)st)->val.choice.unknown,
	                  "<OCTET_STRING>41</OCTET_STRING>"));
	roundtrip(&asn_DEF_ESeq, st, "<OCTET_STRING>41</OCTET_STRING>");
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);

	/* white space and comments around the element, an empty-element tag,
	 * nested elements and text */
	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st,
	    "<ESeq> <id>77</id>\n <val> <!-- c --> <X a=\"1\"><y/>t<z>u</z></X>"
	    " </val> </ESeq>");
	assert(rv.code == RC_OK);
	assert(((ESeq_t *)st)->val.present == ESeq__val_PR_unknown);
	assert(is_raw_xer(&((ESeq_t *)st)->val.choice.unknown,
	                  "<X a=\"1\"><y/>t<z>u</z></X>"));
	roundtrip(&asn_DEF_ESeq, st, "<X a=\"1\"><y/>t<z>u</z></X>");
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);

	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st, "<ESeq><id>9</id><val><E/></val></ESeq>");
	assert(rv.code == RC_OK);
	assert(is_raw_xer(&((ESeq_t *)st)->val.choice.unknown, "<E/>"));
	roundtrip(&asn_DEF_ESeq, st, "<E/>");
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);

	/* a truncated document asks for more data, whatever the cut */
	xml = "<ESeq><id>9</id><val><X><y/>text</X></val></ESeq>";
	for(n = 1; n < strlen(xml); n++) {
		st = 0;
		rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_ESeq, &st, xml, n);
		assert(rv.code == RC_WMORE);
		ASN_STRUCT_FREE(asn_DEF_ESeq, st);
	}

	/* a known id: as before */
	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st,
	    "<ESeq><id>2</id><val><INTEGER>7</INTEGER></val></ESeq>");
	assert(rv.code == RC_OK);
	assert(((ESeq_t *)st)->val.present == ESeq__val_PR_INTEGER_0_255_);
	assert(((ESeq_t *)st)->val.choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);
	/* ... with a value of another type: refused */
	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st,
	    "<ESeq><id>2</id><val><BOOLEAN><true/></BOOLEAN></val></ESeq>");
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);

	/* a broken element is refused */
	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st,
	    "<ESeq><id>9</id><val><X><y></X></val></ESeq>");
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);
	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st, "<ESeq><id>9</id><val>text</val></ESeq>");
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);
	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st, "<ESeq><id>9</id><val></val></ESeq>");
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);

	/* the closed set refuses the id (X.681 12.8) */
	st = 0;
	rv = dec_xer(&asn_DEF_CSeq, &st,
	    "<CSeq><id>9</id><val><X/></val></CSeq>");
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_CSeq, st);

	/* DER: kept, written back as DER; XER cannot write it */
	{
		static const uint8_t der[] = {0x30, 8, 0x80, 1, 9, 0xa1, 3, 4, 1, 0x41};
		from_der(&asn_DEF_ESeq, der, sizeof(der));
	}

	/* a SET, the id after the open type */
	st = 0;
	rv = dec_xer(&asn_DEF_ESet, &st,
	    "<ESet><val><X/></val><id>9</id></ESet>");
	assert(rv.code == RC_OK);
	assert(((ESet_t *)st)->val.present == ESet__val_PR_unknown);
	assert(is_raw_xer(&((ESet_t *)st)->val.choice.unknown, "<X/>"));
	roundtrip(&asn_DEF_ESet, st, "<X/>");
	ASN_STRUCT_FREE(asn_DEF_ESet, st);
	st = 0;
	rv = dec_xer(&asn_DEF_ESet, &st,
	    "<ESet><id>9</id><val><X/></val></ESet>");
	assert(rv.code == RC_OK);
	assert(((ESet_t *)st)->val.present == ESet__val_PR_unknown);
	ASN_STRUCT_FREE(asn_DEF_ESet, st);

	/* the id follows the open type of a SEQUENCE (a late id) */
	st = 0;
	rv = dec_xer(&asn_DEF_Late, &st, "<Late><val><X/></val><id>9</id></Late>");
	assert(rv.code == RC_OK);
	assert(((Late_t *)st)->val.present == Late__val_PR_unknown);
	assert(is_raw_xer(&((Late_t *)st)->val.choice.unknown, "<X/>"));
	roundtrip(&asn_DEF_Late, st, "<X/>");
	ASN_STRUCT_FREE(asn_DEF_Late, st);
	st = 0;
	rv = dec_xer(&asn_DEF_Late, &st,
	    "<Late><val><INTEGER>7</INTEGER></val><id>2</id></Late>");
	assert(rv.code == RC_OK);
	assert(((Late_t *)st)->val.present == Late__val_PR_INTEGER_0_255_);
	ASN_STRUCT_FREE(asn_DEF_Late, st);

	/* an OPTIONAL open type between other members */
	st = 0;
	rv = dec_xer(&asn_DEF_EOpt, &st,
	    "<EOpt><a>1</a><id>9</id><val><X><y/>t</X></val><z><true/></z></EOpt>");
	assert(rv.code == RC_OK);
	assert(((EOpt_t *)st)->val
	       && ((EOpt_t *)st)->val->present == EOpt__val_PR_unknown);
	assert(is_raw_xer(&((EOpt_t *)st)->val->choice.unknown, "<X><y/>t</X>"));
	assert(((EOpt_t *)st)->z == 1);
	roundtrip(&asn_DEF_EOpt, st, "<X><y/>t</X>");
	ASN_STRUCT_FREE(asn_DEF_EOpt, st);
	st = 0;
	rv = dec_xer(&asn_DEF_EOpt, &st,
	    "<EOpt><a>1</a><id>9</id><z><true/></z></EOpt>");
	assert(rv.code == RC_OK);
	assert(!((EOpt_t *)st)->val);
	ASN_STRUCT_FREE(asn_DEF_EOpt, st);

	/* an extension addition */
	st = 0;
	rv = dec_xer(&asn_DEF_EAdd, &st,
	    "<EAdd><a>1</a><id>9</id><val><X/></val></EAdd>");
	assert(rv.code == RC_OK);
	assert(((EAdd_t *)st)->val->present == EAdd__val_PR_unknown);
	assert(is_raw_xer(&((EAdd_t *)st)->val->choice.unknown, "<X/>"));
	roundtrip(&asn_DEF_EAdd, st, "<X/>");
	ASN_STRUCT_FREE(asn_DEF_EAdd, st);

	/* the id is a member of the outer SEQUENCE */
	st = 0;
	rv = dec_xer(&asn_DEF_Outer, &st,
	    "<Outer><id>9</id><inner><val><X/></val></inner></Outer>");
	assert(rv.code == RC_OK);
	assert(((Outer_t *)st)->inner.val.present == Outer__inner__val_PR_unknown);
	assert(is_raw_xer(&((Outer_t *)st)->inner.val.choice.unknown, "<X/>"));
	roundtrip(&asn_DEF_Outer, st, "<X/>");
	ASN_STRUCT_FREE(asn_DEF_Outer, st);

	/* the elements of a SET OF: unknown and known mixed */
	st = 0;
	rv = dec_xer(&asn_DEF_Attr, &st,
	    "<Attr><id>9</id><vals><OPEN_TYPE><X/></OPEN_TYPE>"
	    "<OPEN_TYPE><Y>t</Y></OPEN_TYPE></vals></Attr>");
	assert(rv.code == RC_OK);
	assert(((Attr_t *)st)->vals.list.count == 2);
	assert(((Attr_t *)st)->vals.list.array[0]->present
	       == Attr__vals__Member_PR_unknown);
	assert(((Attr_t *)st)->vals.list.array[1]->present
	       == Attr__vals__Member_PR_unknown);
	roundtrip(&asn_DEF_Attr, st, "<Y>t</Y>");
	ASN_STRUCT_FREE(asn_DEF_Attr, st);
	st = 0;
	rv = dec_xer(&asn_DEF_Attr, &st,
	    "<Attr><id>1</id><vals><OPEN_TYPE><BOOLEAN><true/></BOOLEAN>"
	    "</OPEN_TYPE></vals></Attr>");
	assert(rv.code == RC_OK);
	assert(((Attr_t *)st)->vals.list.array[0]->present
	       == Attr__vals__Member_PR_BOOLEAN);
	ASN_STRUCT_FREE(asn_DEF_Attr, st);

	/* the unknown value of an id the set knows is refused by the check */
	st = 0;
	rv = dec_xer(&asn_DEF_ESeq, &st, "<ESeq><id>9</id><val><X/></val></ESeq>");
	assert(rv.code == RC_OK);
	((ESeq_t *)st)->id = 1;
	errlen = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_ESeq, st, err, &errlen) == -1);
	ASN_STRUCT_FREE(asn_DEF_ESeq, st);

	return 0;
}
