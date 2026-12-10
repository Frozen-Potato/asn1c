/*
 * A CHOICE value, identifier ":" Value (X.680 29.8), is the DEFAULT of a
 * component and is converted wherever the value of a SEQUENCE, SET or
 * SEQUENCE OF DEFAULT is: written directly, inside the braces of the
 * DEFAULT of a SEQUENCE or of a SEQUENCE OF, nested, by a value reference,
 * for an inline CHOICE, in a SET and in an extension addition group (see
 * 320-choice-default-OK.asn1). An absent component takes the default when it
 * is decoded, and a component that holds the default is not written by
 * the encoders that must omit it (DER and CER, X.690 11.5; canonical PER and
 * OER, X.691 11.5.2, X.696 8.3.5); canonical XER writes it (X.693 9.6.3).
 * The expected octets are written out from the tags of the module.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Cs.h>
#include <Cb.h>
#include <Cu.h>
#include <Cz.h>
#include <Ci.h>
#include <Cn.h>
#include <Cc.h>
#include <Cv.h>
#include <Rs.h>
#include <Ls.h>
#include <St.h>
#include <Gr.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_CANONICAL_OER, ATS_JER
};
#define NSYN (sizeof(syntaxes) / sizeof(syntaxes[0]))

static void *
from_xer(const asn_TYPE_descriptor_t *td, const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv =
		asn_decode(0, ATS_BASIC_XER, td, &st, xml, strlen(xml));
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: %s: cannot decode\n", td->name, xml);
		abort();
	}
	return st;
}

static int
hex_of(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
       const void *st, char *out, size_t outsz) {
	static const char d[] = "0123456789ABCDEF";
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	size_t i;
	if(!r.buffer || r.result.encoded < 0
	   || (size_t)r.result.encoded * 2 + 1 > outsz) return -1;
	for(i = 0; i < (size_t)r.result.encoded; i++) {
		out[2 * i] = d[((uint8_t *)r.buffer)[i] >> 4];
		out[2 * i + 1] = d[((uint8_t *)r.buffer)[i] & 15];
	}
	out[2 * i] = 0;
	free(r.buffer);
	return 0;
}

static void
hex_is(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
       const void *st, const char *want) {
	char got[256];
	if(hex_of(syn, td, st, got, sizeof(got)) || strcmp(got, want)) {
		fprintf(stderr, "%s: syntax %d: got %s, want %s\n", td->name,
			(int)syn, got, want);
		abort();
	}
}

static void
text_is(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
        const void *st, const char *want) {
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	char got[512];
	assert(r.buffer && r.result.encoded >= 0 && r.result.encoded < 500);
	memcpy(got, r.buffer, (size_t)r.result.encoded);
	got[r.result.encoded] = 0;
	if(strcmp(got, want)) {
		fprintf(stderr, "%s: syntax %d:\ngot  %s\nwant %s\n", td->name,
			(int)syn, got, want);
		abort();
	}
	free(r.buffer);
}

/* Every syntax round-trips st to an equal value */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;
	for(i = 0; i < NSYN; i++) {
		void *back = 0;
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syntaxes[i], td, st);
		asn_dec_rval_t rv;
		assert(r.buffer);
		rv = asn_decode(0, syntaxes[i], td, &back, r.buffer,
		                (size_t)r.result.encoded);
		if(rv.code != RC_OK
		   || td->op->compare_struct(td, st, back) != 0) {
			fprintf(stderr, "%s: syntax %d: round trip failed\n",
				td->name, (int)syntaxes[i]);
			abort();
		}
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/*
 * The text decodes to a value whose DEFAULT component is present and equals
 * the default (the decoder applies the default), the same value is read
 * from DER and from PER and OER.
 */
static void
absent_is_default(const asn_TYPE_descriptor_t *td, const char *absent_xml,
                  const char *full_xml, const char *der, const char *uper,
                  const char *oer) {
	void *a = from_xer(td, absent_xml);
	void *f = from_xer(td, full_xml);
	assert(td->op->compare_struct(td, a, f) == 0);
	assert(td->op->compare_struct(td, f, a) == 0);
	/* DER of both: the default is not written (X.690 11.5) */
	hex_is(ATS_DER, td, a, der);
	hex_is(ATS_DER, td, f, der);
	hex_is(ATS_UNALIGNED_CANONICAL_PER, td, a, uper);
	hex_is(ATS_UNALIGNED_CANONICAL_PER, td, f, uper);
	hex_is(ATS_CANONICAL_OER, td, a, oer);
	hex_is(ATS_CANONICAL_OER, td, f, oer);
	roundtrip(td, a);
	ASN_STRUCT_FREE(*td, a);
	ASN_STRUCT_FREE(*td, f);
}

/* A value with the DEFAULT component not the default: DER, UPER, OER */
static void
other_is(const asn_TYPE_descriptor_t *td, const char *xml, const char *der,
         const char *uper, const char *oer) {
	void *st = from_xer(td, xml);
	hex_is(ATS_DER, td, st, der);
	hex_is(ATS_UNALIGNED_BASIC_PER, td, st, uper);
	hex_is(ATS_BASIC_OER, td, st, oer);
	roundtrip(td, st);
	ASN_STRUCT_FREE(*td, st);
}

/* The octets of a value with the component absent decode to the default */
static void
decodes_default(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
                const char *hex, const char *full_xml) {
	uint8_t bin[64];
	size_t n = strlen(hex) / 2, i;
	void *st = 0, *f = from_xer(td, full_xml);
	asn_dec_rval_t rv;
	assert(n <= sizeof(bin));
	for(i = 0; i < n; i++) {
		unsigned v;
		sscanf(hex + 2 * i, "%2x", &v);
		bin[i] = (uint8_t)v;
	}
	rv = asn_decode(0, syn, td, &st, bin, n);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, st, f) == 0);
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*td, f);
}

#define ABSENT(T, axml, fxml, der, uper, oer) \
	absent_is_default(&asn_DEF_##T, axml, fxml, der, uper, oer)
#define OTHER(T, xml, der, uper, oer) \
	other_is(&asn_DEF_##T, xml, der, uper, oer)

int
main(void) {
	/* written directly: c Ch DEFAULT n : 3 */
	ABSENT(Cs, "<Cs><x>5</x></Cs>", "<Cs><c><n>3</n></c><x>5</x></Cs>",
		"3003810105", "28", "0005");
	OTHER(Cs, "<Cs><c><n>4</n></c><x>5</x></Cs>",
		"3008A003800104810105", "88A0", "80800405");
	OTHER(Cs, "<Cs><c><b><true/></b></c><x>5</x></Cs>",
		"3008A0038101FF810105", "B5", "8081FF05");
	decodes_default(&asn_DEF_Cs, ATS_DER, "3003810105",
		"<Cs><c><n>3</n></c><x>5</x></Cs>");
	decodes_default(&asn_DEF_Cs, ATS_UNALIGNED_BASIC_PER, "28",
		"<Cs><c><n>3</n></c><x>5</x></Cs>");
	decodes_default(&asn_DEF_Cs, ATS_BASIC_OER, "0005",
		"<Cs><c><n>3</n></c><x>5</x></Cs>");
	{
		void *st = from_xer(&asn_DEF_Cs, "<Cs><x>5</x></Cs>");
		/* canonical XER writes the default (X.693 9.6.3) */
		text_is(ATS_CANONICAL_XER, &asn_DEF_Cs, st,
			"<Cs><c><n>3</n></c><x>5</x></Cs>");
		ASN_STRUCT_FREE(asn_DEF_Cs, st);
	}

	/* the other alternatives */
	ABSENT(Cb, "<Cb/>", "<Cb><c><b><true/></b></c></Cb>", "3000", "00", "00");
	OTHER(Cb, "<Cb><c><b><false/></b></c></Cb>", "3005A003810100", "A0",
		"808100");
	OTHER(Cb, "<Cb><c><n>1</n></c></Cb>", "3005A003800101", "82", "808001");
	ABSENT(Cu, "<Cu/>", "<Cu><c><s>hi</s></c></Cu>", "3000", "00", "00");
	OTHER(Cu, "<Cu><c><s>ho</s></c></Cu>", "3006A0048202686F", "C04D0DE0",
		"808202686F");
	ABSENT(Cz, "<Cz/>", "<Cz><c><z/></c></Cz>", "3000", "00", "00");
	OTHER(Cz, "<Cz><c><n>1</n></c></Cz>", "3005A003800101", "82", "808001");

	/* an inline CHOICE */
	ABSENT(Ci, "<Ci/>", "<Ci><c><n>3</n></c></Ci>", "3000", "00", "00");
	OTHER(Ci, "<Ci><c><m/></c></Ci>", "3004A0028100", "C0", "8081");
	OTHER(Ci, "<Ci><c><n>4</n></c></Ci>", "3005A003800104", "90", "808004");

	/* a SEQUENCE alternative, a nested CHOICE */
	ABSENT(Cn, "<Cn/>",
		"<Cn><c><i><a>1</a><c><n>2</n></c></i></c></Cn>",
		"3000", "00", "00");
	OTHER(Cn, "<Cn><c><w>5</w></c></Cn>", "3005A003800105", "8140",
		"808005");
	OTHER(Cn, "<Cn><c><i><a>1</a><c><n>3</n></c></i></c></Cn>",
		"300CA00AA108800101A103800103", "A218", "8081018003");
	OTHER(Cn, "<Cn><c><c><n>1</n></c></c></Cn>", "3007A005A203800101",
		"C080", "80828001");
	ABSENT(Cc, "<Cc/>", "<Cc><c><c><s>x</s></c></c></Cc>", "3000", "00",
		"00");
	OTHER(Cc, "<Cc><c><w>7</w></c></Cc>", "3005A003800107", "81C0",
		"808007");
	OTHER(Cc, "<Cc><c><c><s>y</s></c></c></Cc>", "3007A005A203820179",
		"D00BC8", "8082820179");

	/* by a value reference: dflt-ch Ch ::= n : 4 */
	ABSENT(Cv, "<Cv/>", "<Cv><c><n>4</n></c></Cv>", "3000", "00", "00");
	OTHER(Cv, "<Cv><c><n>3</n></c></Cv>", "3005A003800103", "86", "808003");

	/* inside the braces of the DEFAULT of a SEQUENCE */
	ABSENT(Rs, "<Rs><x>5</x></Rs>",
		"<Rs><r><a>1</a><c><n>3</n></c></r><x>5</x></Rs>",
		"3003810105", "28", "0005");
	OTHER(Rs, "<Rs><r><a>2</a><c><n>3</n></c></r><x>5</x></Rs>",
		"300DA008800102A103800103810105", "906A", "8002800305");
	OTHER(Rs, "<Rs><r><a>1</a><c><n>4</n></c></r><x>5</x></Rs>",
		"300DA008800101A103800104810105", "888A", "8001800405");

	/* and of a SEQUENCE OF: l SEQUENCE OF Ch DEFAULT { n : 1, b : TRUE } */
	ABSENT(Ls, "<Ls/>", "<Ls><l><n>1</n><b><true/></b></l></Ls>", "3000",
		"00", "00");
	{
		void *a = from_xer(&asn_DEF_Ls, "<Ls><l><n>2</n></l></Ls>");
		void *b = from_xer(&asn_DEF_Ls,
			"<Ls><l><b><true/></b><n>1</n></l></Ls>");
		hex_is(ATS_DER, &asn_DEF_Ls, a, "3005A003800102");
		/* the elements are in another order: not the default */
		hex_is(ATS_DER, &asn_DEF_Ls, b, "3008A0068101FF800101");
		roundtrip(&asn_DEF_Ls, a);
		roundtrip(&asn_DEF_Ls, b);
		ASN_STRUCT_FREE(asn_DEF_Ls, a);
		ASN_STRUCT_FREE(asn_DEF_Ls, b);
	}

	/* in a SET */
	ABSENT(St, "<St><x>5</x></St>", "<St><c><n>3</n></c><x>5</x></St>",
		"3103810105", "28", "0005");
	OTHER(St, "<St><c><n>4</n></c><x>5</x></St>", "3108A003800104810105",
		"88A0", "80800405");

	/* in an extension addition group */
	{
		void *a = from_xer(&asn_DEF_Gr, "<Gr><a>1</a></Gr>");
		void *g = from_xer(&asn_DEF_Gr,
			"<Gr><a>1</a><c><n>4</n></c><d>1</d></Gr>");
		hex_is(ATS_DER, &asn_DEF_Gr, a, "3003800101");
		/* the group is present: d holds its default and is omitted */
		hex_is(ATS_DER, &asn_DEF_Gr, g, "3008800101A103800104");
		roundtrip(&asn_DEF_Gr, a);
		roundtrip(&asn_DEF_Gr, g);
		ASN_STRUCT_FREE(asn_DEF_Gr, a);
		ASN_STRUCT_FREE(asn_DEF_Gr, g);
	}

	printf("OK\n");
	return 0;
}
