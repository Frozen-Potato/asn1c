/*
 * Object sets and value sets taken from objects through object and object
 * set fields (X.681 15).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Closed.h>
#include <Two.h>
#include <Extensible.h>
#include <Param.h>
#include <Param2.h>
#include <Values.h>

/* Decode the XER of "i" and "v", and whether UPER and OER give it back */
static int
accepted(const asn_TYPE_descriptor_t *td, const char *body) {
	char xml[256];
	unsigned char buf[64];
	const enum asn_transfer_syntax rules[] = {
		ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
		ATS_BASIC_OER, ATS_DER };
	void *st = NULL;
	char err[128];
	size_t errlen = sizeof(err);
	size_t k;

	snprintf(xml, sizeof(xml), "<%s>%s</%s>", td->xml_tag, body,
		td->xml_tag);
	if(xer_decode(NULL, td, &st, xml, strlen(xml)).code != RC_OK
	   || asn_check_constraints(td, st, err, &errlen)) {
		ASN_STRUCT_FREE(*td, st);
		return 0;
	}
	for(k = 0; k < sizeof(rules) / sizeof(rules[0]); k++) {
		asn_enc_rval_t er = asn_encode_to_buffer(NULL, rules[k], td,
			st, buf, sizeof(buf));
		void *back = NULL;
		assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(buf));
		assert(asn_decode(NULL, rules[k], td, &back, buf,
			er.encoded).code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, st);
	return 1;
}

#define	CODE1	"<i>1</i><v><BOOLEAN><true/></BOOLEAN></v>"
#define	CODE2	"<i>2</i><v><INTEGER>7</INTEGER></v>"
#define	CODE3	"<i>3</i><v><NULL/></v>"
#define	CODE9	"<i>9</i><v><NULL/></v>"

int
main() {
	/* {Ops.&Errs}: the errors of both operations */
	assert(accepted(&asn_DEF_Closed, CODE1));
	assert(accepted(&asn_DEF_Closed, CODE2));
	assert(accepted(&asn_DEF_Closed, CODE3));
	assert(!accepted(&asn_DEF_Closed, CODE9));

	/* {o2.&Linked.&Errs}: those of o1 */
	assert(accepted(&asn_DEF_Two, CODE1));
	assert(accepted(&asn_DEF_Two, CODE2));
	assert(!accepted(&asn_DEF_Two, CODE3));

	/* of an extensible set: extensible */
	assert(accepted(&asn_DEF_Extensible, CODE1));
	assert(!accepted(&asn_DEF_Extensible,
		"<i>1</i><v><INTEGER>7</INTEGER></v>"));

	/* a parameterized type with {o1.&Errs}, and "S.&err" of one */
	assert(accepted(&asn_DEF_Param, CODE2));
	assert(!accepted(&asn_DEF_Param, CODE3));
	assert(accepted(&asn_DEF_Param2, "<i>1</i>"));
	assert(accepted(&asn_DEF_Param2, "<i>3</i>"));
	assert(!accepted(&asn_DEF_Param2, "<i>2</i>"));

	/* values: o3.&err is e1, o2 takes the DEFAULT e3 */
	assert(accepted(&asn_DEF_Values,
		"<a>1</a><b>2</b><c>11</c><d>1</d>"));
	assert(accepted(&asn_DEF_Values,
		"<a>1</a><b>3</b><c>20</c><d>1</d><e>5</e>"));
	assert(!accepted(&asn_DEF_Values,
		"<a>2</a><b>2</b><c>11</c><d>1</d>"));
	assert(!accepted(&asn_DEF_Values,
		"<a>1</a><b>9</b><c>11</c><d>1</d>"));
	assert(!accepted(&asn_DEF_Values,
		"<a>1</a><b>2</b><c>12</c><d>1</d>"));
	assert(!accepted(&asn_DEF_Values,
		"<a>1</a><b>2</b><c>11</c><d>2</d>"));

	return 0;
}
