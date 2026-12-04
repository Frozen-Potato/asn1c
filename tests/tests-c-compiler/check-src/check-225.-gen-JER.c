/*
 * OBJECT IDENTIFIER and RELATIVE-OID in Basic XER and JER.
 *
 * X.680 32.3 and 33.3: XMLObjIdComponent is NameForm, XMLNumberForm or
 * XMLNameAndNumberForm (identifier & "(" & XMLNumberForm & ")"), and
 * XMLRelativeOIDComponent is XMLNumberForm or XMLNameAndNumberForm; X.680
 * 32.10: the identifiers are not part of the encoding. So the decoders take
 * identifier(number), with the identifier of X.680 12.3, and use the number;
 * a bare identifier (NameForm) is refused (no table of names). Canonical XER
 * writes the numbers only (X.693 9.8, 9.9), and so does the JER encoder.
 *
 * X.697 32 and 33: the JSON string denotes an XMLObjectIdentifierValue or an
 * XMLRelativeOIDValue, so JSON escapes are undone before the text is read.
 * An empty RELATIVE-OID has no text form, so an empty text is refused.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Oid.h>
#include <Roid.h>
#include <Rec.h>

static void
want_arcs(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
          const char *text, const asn_oid_arc_t *want, size_t want_count) {
	void *st = 0;
	asn_oid_arc_t got[16];
	ssize_t n;
	size_t i;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, text, strlen(text));
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: %s: not decoded (rc %d)\n", td->name, text,
		        (int)rv.code);
		assert(0);
	}
	if(td == &asn_DEF_Oid)
		n = OBJECT_IDENTIFIER_get_arcs(st, got, 16);
	else
		n = RELATIVE_OID_get_arcs(st, got, 16);
	if(n != (ssize_t)want_count) {
		fprintf(stderr, "%s: %s: %zd arcs\n", td->name, text, n);
		assert(0);
	}
	for(i = 0; i < want_count; i++) {
		if(got[i] != want[i]) {
			fprintf(stderr, "%s: %s: arc %zu is %lu\n", td->name, text, i,
			        (unsigned long)got[i]);
			assert(0);
		}
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
refused(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
        const char *text) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, text, strlen(text));
	if(rv.code == RC_OK) {
		fprintf(stderr, "%s: %s: decoded\n", td->name, text);
		assert(0);
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
written(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
        const void *st, const char *want) {
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(0, syntax, td, st);
	assert(er.buffer);
	if(er.result.encoded != (ssize_t)strlen(want)
	   || memcmp(er.buffer, want, strlen(want))) {
		fprintf(stderr, "%s: wrote %.*s, want %s\n", td->name,
		        (int)er.result.encoded, (char *)er.buffer, want);
		assert(0);
	}
	free(er.buffer);
}

static void
check_oid_xer(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Oid;
	static const asn_oid_arc_t app[] = { 1, 0, 8571, 1 };
	static const asn_oid_arc_t ex[] = { 2, 999, 1 };
	static const asn_oid_arc_t one3[] = { 1, 3 };

	want_arcs(td, ATS_BASIC_XER, "<Oid>1.0.8571.1</Oid>", app, 4);
	want_arcs(td, ATS_BASIC_XER,
	          "<Oid>iso(1).standard(0).8571.application-context(1)</Oid>",
	          app, 4);
	/* a number is not an identifier */
	refused(td, ATS_BASIC_XER, "<Oid>1(1).0.8571.1</Oid>");
	want_arcs(td, ATS_BASIC_XER,
	          "<Oid>joint-iso-itu-t(2).example(999).1</Oid>", ex, 3);
	/* the identifier is ignored, whatever it is */
	want_arcs(td, ATS_BASIC_XER, "<Oid>x(1).y3-Z-9(3)</Oid>", one3, 2);
	want_arcs(td, ATS_BASIC_XER, "<Oid> iso(1).3 </Oid>", one3, 2);

	/* NameForm: no table of names */
	refused(td, ATS_BASIC_XER, "<Oid>iso.standard.8571.1</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>iso(1).standard.8571</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>1.3.iso</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>iso</Oid>");
	/* identifier syntax (X.680 12.3) and no space inside the form (&) */
	refused(td, ATS_BASIC_XER, "<Oid>Iso(1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>1iso(1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>_a(1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a-(1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a--b(1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a b(1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a (1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a( 1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(1 ).3</Oid>");
	/* the number form */
	refused(td, ATS_BASIC_XER, "<Oid>a().3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(-1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(1.2).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(b(1)).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(1</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(1)(2).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>(1).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>1).3</Oid>");
	/* arcs run together, a missing separator */
	refused(td, ATS_BASIC_XER, "<Oid>a(1)b(2)</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(1)2</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>1.a(2)3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>1a(3)</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(1)..3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(1).3.</Oid>");
	/* too big a number, or an arc pair that cannot be encoded */
	refused(td, ATS_BASIC_XER, "<Oid>a(4294967296).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(3).3</Oid>");
	refused(td, ATS_BASIC_XER, "<Oid>a(1).40</Oid>");
	/* and the empty text */
	refused(td, ATS_BASIC_XER, "<Oid></Oid>");
	refused(td, ATS_BASIC_XER, "<Oid/>");
}

static void
check_oid_jer(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Oid;
	static const asn_oid_arc_t app[] = { 1, 0, 8571, 1 };
	static const asn_oid_arc_t one3[] = { 1, 3 };
	static const asn_oid_arc_t one30[] = { 1, 3, 0 };
	static const asn_oid_arc_t big[] = { 2, 4294967215u };

	want_arcs(td, ATS_JER, "\"1.0.8571.1\"", app, 4);
	want_arcs(td, ATS_JER, " \"1.0.8571.1\"\n", app, 4);
	want_arcs(td, ATS_JER,
	          "\"iso(1).standard(0).8571.application-context(1)\"", app, 4);
	refused(td, ATS_JER, "\"1(1).0.8571.1\"");
	/* JSON escapes denote the characters of the text (X.697 32) */
	want_arcs(td, ATS_JER, "\"1\\u002e3\"", one3, 2);
	want_arcs(td, ATS_JER, "\"\\u0031.\\u0033\"", one3, 2);
	want_arcs(td, ATS_JER, "\"\\u0069so\\u0028\\u0031\\u0029.3\"", one3, 2);
	want_arcs(td, ATS_JER, "\"a\\u002D\\u0062(1).3\"", one3, 2);
	want_arcs(td, ATS_JER, "\"1.3\\u002e\\u0030\"", one30, 3);
	want_arcs(td, ATS_JER, "\"2.4294967215\"", big, 2);

	refused(td, ATS_JER, "\"iso.standard.8571.1\"");
	refused(td, ATS_JER, "\"iso(1).standard.8571\"");
	refused(td, ATS_JER, "\"1.3.iso\"");
	refused(td, ATS_JER, "\"Iso(1).3\"");
	refused(td, ATS_JER, "\"a-(1).3\"");
	refused(td, ATS_JER, "\"a--b(1).3\"");
	refused(td, ATS_JER, "\"a (1).3\"");
	refused(td, ATS_JER, "\"a(1)b(2)\"");
	refused(td, ATS_JER, "\"a(1)2\"");
	refused(td, ATS_JER, "\"a()\"");
	/* no white space in the text, no braces */
	refused(td, ATS_JER, "\" 1.3\"");
	refused(td, ATS_JER, "\"1.3 \"");
	refused(td, ATS_JER, "\"1.\\u00203\"");
	refused(td, ATS_JER, "\"\\u0020\"");
	refused(td, ATS_JER, "\"{ 1 3 }\"");
	/* an escaped bare identifier is a bare identifier */
	refused(td, ATS_JER, "\"\\u0069so.3\"");
	/* a bad escape, a non-string, an empty string */
	refused(td, ATS_JER, "\"1\\x.3\"");
	refused(td, ATS_JER, "\"1.\\u00e9\"");
	refused(td, ATS_JER, "\"\"");
	refused(td, ATS_JER, "1.3");
	refused(td, ATS_JER, "null");
}

static void
check_roid(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Roid;
	static const asn_oid_arc_t r1[] = { 8571, 3, 2 };
	static const asn_oid_arc_t r0[] = { 0 };
	static const asn_oid_arc_t r7[] = { 7 };

	want_arcs(td, ATS_BASIC_XER, "<Roid>8571.3.2</Roid>", r1, 3);
	want_arcs(td, ATS_BASIC_XER, "<Roid>a(8571).b(3).2</Roid>", r1, 3);
	want_arcs(td, ATS_BASIC_XER, "<Roid>a(0)</Roid>", r0, 1);
	want_arcs(td, ATS_BASIC_XER, "<Roid> a(8571).3.2 </Roid>", r1, 3);
	/* any first arc is fine in a RELATIVE-OID, there is no root */
	want_arcs(td, ATS_BASIC_XER, "<Roid>a(7)</Roid>", r7, 1);
	refused(td, ATS_BASIC_XER, "<Roid>a.3.2</Roid>");
	refused(td, ATS_BASIC_XER, "<Roid>8571.b</Roid>");
	refused(td, ATS_BASIC_XER, "<Roid>A(1)</Roid>");
	refused(td, ATS_BASIC_XER, "<Roid>a-(1)</Roid>");
	refused(td, ATS_BASIC_XER, "<Roid>a (1)</Roid>");
	refused(td, ATS_BASIC_XER, "<Roid>a(1)b(2)</Roid>");
	refused(td, ATS_BASIC_XER, "<Roid>a()</Roid>");
	refused(td, ATS_BASIC_XER, "<Roid></Roid>");
	refused(td, ATS_BASIC_XER, "<Roid/>");

	want_arcs(td, ATS_JER, "\"8571.3.2\"", r1, 3);
	want_arcs(td, ATS_JER, "\"a(8571).b(3).2\"", r1, 3);
	want_arcs(td, ATS_JER, "\"\\u0038571.\\u0033.2\"", r1, 3);
	want_arcs(td, ATS_JER, "\"a\\u0028\\u0038571\\u0029.3.2\"", r1, 3);
	want_arcs(td, ATS_JER, "\"a(0)\"", r0, 1);
	refused(td, ATS_JER, "\"a.3.2\"");
	refused(td, ATS_JER, "\"\\u0061.3\"");
	refused(td, ATS_JER, "\"8571.b\"");
	refused(td, ATS_JER, "\"a(1)b(2)\"");
	refused(td, ATS_JER, "\"8571.3 \"");
	refused(td, ATS_JER, "\"\"");
	refused(td, ATS_JER, "\"\\u0020\"");
}

static void
check_rec(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Rec;
	void *st = 0;
	asn_dec_rval_t rv;
	const char xer[] =
		"<Rec><o>iso(1).standard(0).8571.application-context(1)</o>"
		"<r>a(8571).b(3).2</r></Rec>";
	const char jer[] =
		"{\"o\":\"iso(1).standard(0).8571.application-context(1)\","
		"\"r\":\"a(8571).b(3).2\"}";
	const char jer_esc[] =
		"{\"o\":\"1\\u002e0.8571.1\",\"r\":\"\\u0038571.3.2\"}";
	const char want_xer[] =
		"<Rec><o>1.0.8571.1</o><r>8571.3.2</r></Rec>";
	const char want_bxer[] =
		"<Rec>\n    <o>1.0.8571.1</o>\n    <r>8571.3.2</r>\n</Rec>\n";
	const char want_jer[] =
		"{\n    \"o\": \"1.0.8571.1\",\n    \"r\": \"8571.3.2\"\n}";
	const char *const texts[3] = { xer, jer, jer_esc };
	size_t i;

	for(i = 0; i < 3; i++) {
		st = 0;
		rv = asn_decode(0, i ? ATS_JER : ATS_BASIC_XER, td, &st, texts[i],
		                strlen(texts[i]));
		assert(rv.code == RC_OK);
		/* only the numbers are written back, in every form */
		written(td, ATS_CANONICAL_XER, st, want_xer);
		written(td, ATS_BASIC_XER, st, want_bxer);
		written(td, ATS_JER, st, want_jer);
		ASN_STRUCT_FREE(*td, st);
	}
	refused(td, ATS_BASIC_XER,
	        "<Rec><o>iso.standard.8571.1</o><r>1</r></Rec>");
	refused(td, ATS_BASIC_XER, "<Rec><o>1.0.8571.1</o><r>a</r></Rec>");
	refused(td, ATS_JER, "{\"o\":\"iso.1\",\"r\":\"1\"}");
	refused(td, ATS_JER, "{\"o\":\"1.3\",\"r\":\"\"}");
}

/* No arcs: no text form, so no encoder writes it. */
static void
check_empty_roid(void) {
	Roid_t r;
	char buf[64];
	asn_oid_arc_t none = 0;
	asn_enc_rval_t er;

	memset(&r, 0, sizeof(r));
	assert(RELATIVE_OID_set_arcs(&r, &none, 0) == 0);
	er = asn_encode_to_buffer(0, ATS_BASIC_XER, &asn_DEF_Roid, &r, buf,
	                          sizeof(buf));
	assert(er.encoded == -1);
	er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, &asn_DEF_Roid, &r, buf,
	                          sizeof(buf));
	assert(er.encoded == -1);
	er = asn_encode_to_buffer(0, ATS_JER, &asn_DEF_Roid, &r, buf,
	                          sizeof(buf));
	assert(er.encoded == -1);
	ASN_STRUCT_RESET(asn_DEF_Roid, &r);
}

int
main(void) {
	check_oid_xer();
	check_oid_jer();
	check_roid();
	check_rec();
	check_empty_roid();
	return 0;
}
