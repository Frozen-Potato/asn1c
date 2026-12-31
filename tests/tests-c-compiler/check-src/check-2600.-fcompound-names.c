/*
 * X.680 26.10: an element of a list has the XML name of its type, also when
 * that type is written as a tagged actual parameter.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <QInt.h>
#include <QTwo.h>
#include <QRef.h>
#include <QSel.h>
#include <QNul.h>
#include <QOct.h>
#include <QSeq.h>
#include <QOf.h>
#include <QNest.h>
#include <QOpen.h>

static void
check(const asn_TYPE_descriptor_t *td, const char *xml, int ok) {
	void *st = 0;
	char out[512];
	asn_dec_rval_t rv;

	rv = xer_decode(0, td, &st, xml, strlen(xml));
	printf("%s: %s -> %d\n", td->name, xml, rv.code);
	assert((rv.code == RC_OK) == ok);
	if(ok) {
		asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_CANONICAL_XER,
			td, st, out, sizeof(out));
		assert(er.encoded == (ssize_t)strlen(xml));
		assert(strlen(xml) < sizeof(out));
		assert(memcmp(out, xml, strlen(xml)) == 0);
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	check(&asn_DEF_QInt, "<QInt><INTEGER>5</INTEGER></QInt>", 1);
	check(&asn_DEF_QTwo, "<QTwo><INTEGER>5</INTEGER></QTwo>", 1);
	check(&asn_DEF_QRef, "<QRef><Foo>5</Foo></QRef>", 1);
	check(&asn_DEF_QSel, "<QSel><INTEGER>5</INTEGER></QSel>", 1);
	check(&asn_DEF_QNul, "<QNul><NULL/></QNul>", 1);
	check(&asn_DEF_QOct,
	      "<QOct><OCTET_STRING>0A</OCTET_STRING></QOct>", 1);
	check(&asn_DEF_QSeq,
	      "<QSeq><SEQUENCE><a>5</a></SEQUENCE></QSeq>", 1);
	check(&asn_DEF_QOf,
	      "<QOf><SEQUENCE_OF><INTEGER>5</INTEGER></SEQUENCE_OF></QOf>", 1);
	check(&asn_DEF_QNest,
	      "<QNest><SEQUENCE_OF><INTEGER>5</INTEGER></SEQUENCE_OF>"
	      "</QNest>", 1);
	check(&asn_DEF_QOpen,
	      "<QOpen><id>1</id><t><SEQUENCE><a><true/></a></SEQUENCE></t>"
	      "</QOpen>", 1);
	check(&asn_DEF_QOpen,
	      "<QOpen><id>2</id><t><Foo>5</Foo></t></QOpen>", 1);
	check(&asn_DEF_QInt,
	      "<QInt><TaggedActual-14-1>5</TaggedActual-14-1></QInt>", 0);
	return 0;
}
