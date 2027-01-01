/* The values which table constraints through link fields permit */
#undef	NDEBUG
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <asn_application.h>
#include <TX.h>
#include <TL.h>
#include <TC.h>
#include <TD.h>
#include <TE.h>
#include <TN.h>
#include <Fl.h>
#include <TO.h>
static int fails;
/* 1: decoded from XER, satisfies the constraints and comes back from the codecs */
static int verdict(asn_TYPE_descriptor_t *t, const char *body) {
	static const enum asn_transfer_syntax sy[] = { ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER, ATS_BASIC_XER, ATS_JER };
	char x[512], err[200];
	unsigned char b[512], b2[512];
	size_t el = sizeof err;
	void *st = 0;
	int ok, k;
	snprintf(x, sizeof(x), "<%s>%s</%s>", t->xml_tag, body, t->xml_tag);
	ok = xer_decode(0, t, &st, x, strlen(x)).code == RC_OK && !asn_check_constraints(t, st, err, &el);
	for(k = 0; ok && k < 6; k++) {
		void *o = 0;
		asn_enc_rval_t e = asn_encode_to_buffer(0, sy[k], t, st, b, sizeof b), e2;
		if(e.encoded < 0 || asn_decode(0, sy[k], t, &o, b, e.encoded).code != RC_OK) { printf("  codec %d %s %s\n", k, t->name, body); fails++; }
		else { e2 = asn_encode_to_buffer(0, sy[k], t, o, b2, sizeof b2);
			if(e2.encoded != e.encoded || memcmp(b, b2, e.encoded)) { printf("  differs %d %s %s\n", k, t->name, body); fails++; } }
		ASN_STRUCT_FREE(*t, o);
	}
	ASN_STRUCT_FREE(*t, st);
	return ok;
}
/* Whether the value is permitted */
static void want(asn_TYPE_descriptor_t *t, const char *body, int w) {
	int v = verdict(t, body);
	if(v != w) { printf("WRONG %s %s: %d, expected %d\n", t->name, body, v, w); fails++; }
}
#define B "<BOOLEAN><true/></BOOLEAN>"
#define S "<IA5String>ab</IA5String>"
#define I "<INTEGER>5</INTEGER>"
int main() {
	asn_TYPE_descriptor_t *t = &asn_DEF_TX;
	want(t, "<i>1</i><a>1</a><v>" B "</v>", 1);
	want(t, "<i>1</i><a>2</a><v>" S "</v>", 1);
	want(t, "<i>1</i><a>1</a><v>" S "</v>", 0);
	want(t, "<i>1</i><a>77</a>", 0);
	want(t, "<i>1</i>", 1);
	want(t, "<i>3</i><a>1</a>", 0);
	want(t, "<i>3</i>", 1);
	want(t, "<i>9</i><a>77</a>", 1);
	want(t, "<i>9</i><a>1</a>", 1);
	t = &asn_DEF_TL;
	want(t, "<i>4</i><a>1</a><v>" B "</v>", 1);
	want(t, "<i>4</i><a>77</a>", 1);
	want(t, "<i>4</i><a>1</a><v>" S "</v>", 0);
	want(t, "<i>1</i><a>77</a>", 0);
	want(t, "<i>9</i><a>1</a>", 0);
	t = &asn_DEF_TC;
	want(t, "<i>5</i><a>5</a>", 1);
	want(t, "<i>6</i><a>6</a>", 1);
	want(t, "<i>5</i><a>6</a>", 0);
	t = &asn_DEF_TD;
	want(t, "<i>7</i><a>1</a><v>" B "</v>", 1);
	want(t, "<i>7</i><a>2</a><v>" S "</v>", 1);
	want(t, "<i>7</i><a>3</a>", 0);
	t = &asn_DEF_TE;
	want(t, "<i>1</i><a>7</a>", 1);
	want(t, "<i>1</i><a>4</a>", 0);
	want(t, "<i>3</i>", 1);
	want(t, "<i>3</i><a>4</a>", 0);
	want(t, "<i>9</i><a>4</a>", 1);
	want(t, "<i>9</i><a>5</a>", 0);
	t = &asn_DEF_TN;
	want(t, "<n><i>1</i></n><s>" B S "</s>", 0);
	want(t, "<n><i>1</i></n><s>" I "</s>", 0);
	t = &asn_DEF_Fl;
	want(t, "<n><i>1</i></n><s>" B S "</s>", 0);
	t = &asn_DEF_TO;
	want(t, "<a>1</a><b>2</b>", 1);
	want(t, "<a>1</a><b>77</b>", 1);
	want(t, "<a>3</a><b>2</b>", 0);
	printf("fails %d\n", fails);
	assert(!fails);
	return 0;
}
