/*
 * The XML names of values of instances of parameterized types
 * (2785-instance-xml-names-OK.asn1, X.680 26.10, X.681 14.12).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <U.h>

static char out[1024];
static size_t out_len;

static int
keep(const void *buf, size_t size, void *key) {
	(void)key;
	assert(out_len + size < sizeof(out));
	memcpy(out + out_len, buf, size);
	out_len += size;
	out[out_len] = '\0';
	return 0;
}

/* The XML is read and written again as it was, and so in basic XER */
static void
check(const char *id_and_value) {
	static const char *head = "<T>"
		"<a><SEQUENCE><id>1</id></SEQUENCE></a>"
		"<b><SEQUENCE><a><true/></a></SEQUENCE></b>"
		"<c><INTEGER>2</INTEGER></c>"
		"<d><x><id>1</id></x></d>"
		"<e><A><id>1</id></A></e>"
		"<f><INTEGER>3</INTEGER></f>"
		"<g><SEQUENCE_OF><NULL/></SEQUENCE_OF></g>";
	static const enum xer_encoder_flags_e flags[] = { XER_F_CANONICAL,
							  XER_F_BASIC };
	char xml[1024];
	int i;

	snprintf(xml, sizeof(xml), "%s%s</T>", head, id_and_value);
	for(i = 0; i < 2; i++) {
		void *st = 0, *back = 0;
		asn_dec_rval_t rv = xer_decode(0, &asn_DEF_T, &st, xml,
					       strlen(xml));
		assert(rv.code == RC_OK);
		out_len = 0;
		assert(xer_encode(&asn_DEF_T, st, flags[i], keep, 0).encoded
		       > 0);
		if(flags[i] == XER_F_CANONICAL) {
			fprintf(stderr, "%s\n", out);
			assert(strcmp(out, xml) == 0);
		}
		rv = xer_decode(0, &asn_DEF_T, &back, out, out_len);
		assert(rv.code == RC_OK);
		assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, st, back) == 0);
		ASN_STRUCT_FREE(asn_DEF_T, st);
		ASN_STRUCT_FREE(asn_DEF_T, back);
	}
}

/* Class field types and chains of templates (U) */
static void
check_fields(const char *id_and_value) {
	static const char *head = "<U>"
		"<a><INTEGER>3</INTEGER></a>"
		"<b><F><z/></F></b>"
		"<c><F><z/></F></c>"
		"<d><SEQUENCE><z/></SEQUENCE></d>"
		"<e><UTF8String>s</UTF8String></e>"
		"<f><INTEGER>3</INTEGER></f>"
		"<g><F><z/></F></g>"
		"<h><SEQUENCE><z/></SEQUENCE></h>"
		"<i><SEQUENCE><a><false/></a></SEQUENCE></i>"
		"<j><SEQUENCE><z/></SEQUENCE></j>";
	char xml[1024];
	void *st = 0;
	asn_dec_rval_t rv;

	snprintf(xml, sizeof(xml), "%s%s</U>", head, id_and_value);
	rv = xer_decode(0, &asn_DEF_U, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	out_len = 0;
	assert(xer_encode(&asn_DEF_U, st, XER_F_CANONICAL, keep, 0).encoded > 0);
	fprintf(stderr, "%s\n", out);
	assert(strcmp(out, xml) == 0);
	ASN_STRUCT_FREE(asn_DEF_U, st);
}

int
main(void) {
	/* Two alternatives are named SEQUENCE: the id selects */
	check("<id>1</id><v><SEQUENCE><a><false/></a></SEQUENCE></v>");
	check("<id>2</id><v><SEQUENCE><a/></SEQUENCE></v>");
	check("<id>3</id><v><INTEGER>1</INTEGER></v>");
	check("<id>4</id><v><CHOICE><c/></CHOICE></v>");
	check("<id>5</id><v><BOOLEAN><true/></BOOLEAN></v>");
	check_fields("<id>1</id><v><F><z/></F></v>");
	check_fields("<id>2</id><v><F><z/></F></v>");
	check_fields("<id>3</id><v><SEQUENCE><z/></SEQUENCE></v>");
	return 0;
}
