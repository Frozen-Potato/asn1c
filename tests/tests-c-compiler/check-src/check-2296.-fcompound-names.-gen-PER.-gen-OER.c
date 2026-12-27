/*
 * KNOWN-ISSUES row 815: WITH COMPONENT(S) of a defined type of a class field
 * of a constructed type is checked by asn_check_constraints() (X.680 51.8).
 * The inner constraint is not PER-visible (X.691 10.3.18): the value which
 * the check refuses is encoded as one of the field's type.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <Plain.h>
#include <Small.h>
#include <Again.h>
#include <NoY.h>
#include <Full.h>
#include <Chain.h>
#include <Chain2.h>
#include <Nested.h>
#include <Pick.h>
#include <Low.h>
#include <Rows.h>
#include <Uses.h>
#include <List.h>
#include <Sel.h>

static void
check(const asn_TYPE_descriptor_t *td, const char *body, int ok) {
	char text[512];
	uint8_t buf[64];
	void *st = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	snprintf(text, sizeof(text), "<%s>%s</%s>", td->xml_tag, body,
			 td->xml_tag);
	rv = asn_decode(0, ATS_BASIC_XER, td, &st, text, strlen(text));
	assert(rv.code == RC_OK);
	if(!asn_check_constraints(td, st, 0, 0) != ok) {
		fprintf(stderr, "%s %s: expected %d\n", td->name, body, ok);
		assert(0);
	}
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, st, buf,
							  sizeof(buf));
	assert(er.encoded > 0);
	ASN_STRUCT_FREE(*td, st);
}

#define T "<y><true/></y>"
#define OK(N, b) check(&asn_DEF_##N, b, 1)
#define NO(N, b) check(&asn_DEF_##N, b, 0)

int
main(void) {
	OK(Plain, "<x>8</x>" T);
	OK(Small, "<x>7</x>");
	NO(Small, "<x>7</x>" T); /* a full specification: y absent */
	NO(Small, "<x>8</x>");
	OK(Again, "<x>7</x>");
	NO(Again, "<x>8</x>");
	OK(NoY, "<x>8</x>");
	NO(NoY, "<x>1</x>" T);
	OK(Full, "<x>200</x>" T);
	NO(Full, "<x>1</x>");
	OK(Chain, "<x>7</x>");
	NO(Chain, "<x>8</x>");
	NO(Chain, "<x>1</x>" T);
	NO(Chain2, "<x>8</x>");
	NO(Chain2, "<x>1</x>" T);
	OK(Chain2, "<x>7</x>");
	OK(Nested, "<a><x>2</x></a><l><INTEGER>3</INTEGER></l>");
	NO(Nested, "<a><x>3</x></a><l><INTEGER>3</INTEGER></l>");
	NO(Nested, "<a><x>2</x></a><l><INTEGER>4</INTEGER></l>");
	NO(Nested, "<a><x>2</x></a><l></l>");
	OK(Pick, "<a>200</a>");
	NO(Pick, "<b><true/></b>");
	OK(Low, "<INTEGER>3</INTEGER>");
	NO(Low, "<INTEGER>3</INTEGER><INTEGER>4</INTEGER>");
	OK(Rows, "<Rec><x>9</x>" T "</Rec>");
	NO(Rows, "<Rec><x>9</x></Rec>");
	OK(Uses, "<m><x>7</x></m><o><x>8</x></o>");
	NO(Uses, "<m><x>8</x></m>");
	OK(List, "<Small><x>7</x></Small>");
	NO(List, "<Small><x>8</x></Small>");
	NO(Sel, "<s><x>8</x></s>");
	OK(Sel, "<p><x>8</x></p>");
	return 0;
}
