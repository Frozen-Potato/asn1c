/*
 * 2423: rows selected by several "@" (X.682 10.7, 10.20).
 */
#undef NDEBUG
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <asn_application.h>
#include <asn_random_fill.h>
#include <P.h>
#include <Q.h>
#include <R.h>
#include <V.h>
#include <W.h>
static int wrong;
static void t(const asn_TYPE_descriptor_t *td, const char *body, int want) {
	char x[300], e[200]; size_t el = sizeof(e); void *st = 0;
	snprintf(x, sizeof(x), "<%s>%s</%s>", td->xml_tag, body, td->xml_tag);
	int r = asn_decode(0, ATS_BASIC_XER, td, &st, x, strlen(x)).code != RC_OK ? -2 : asn_check_constraints(td, st, e, &el) == 0;
	if(r != want) wrong++;
	printf("%s want %d got %d %s\n", r == want ? "ok   " : "WRONG", want, r, x);
	ASN_STRUCT_FREE(*td, st);
}
#define C(N, a, b, x, w) t(&asn_DEF_##N, "<a>" a "</a><b>" b "</b>" x, w)
#define R(N) { int i, bad = 0, fail = 0; for(i = 0; i < 1000; i++) { void *s = 0; if(asn_random_fill(&asn_DEF_##N, &s, 60)) fail++; else if(asn_check_constraints(&asn_DEF_##N, s, 0, 0)) bad++; ASN_STRUCT_FREE(asn_DEF_##N, s); } assert(!bad && fail < 500); }
int main(void) {
	C(P,"1","x","<n>11</n>",1); C(P,"1","x","<n>12</n>",0); C(P,"1","y","<n>11</n>",0); C(P,"1","y","",1);
	C(Q,"1","x","<s>2</s>",1); C(Q,"2","y","<s>7</s>",1); C(Q,"1","y","",1);
	/* a selected object without a value set permits none */
	C(Q,"1","y","<s>2</s>",0);
	/* not checked for the selected object: the union only */
	C(Q,"1","x","<s>3</s>",0);
	C(R,"1","x","<t><INTEGER>5</INTEGER></t>",1); C(R,"2","x","",1);
	C(R,"2","x","<t><INTEGER>5</INTEGER></t>",-2);
	C(V,"1","x","<v><INTEGER>5</INTEGER></v>",1);
	C(V,"1","x","<v><INTEGER>6</INTEGER></v>",1); /* no key is UNIQUE */
	C(V,"2","x","<v><INTEGER>6</INTEGER></v>",-2); /* no type: not decoded */
	C(W,"1","x","<v><INTEGER>5</INTEGER></v>",1); C(W,"1","x","<v><INTEGER>6</INTEGER></v>",0);
	C(W,"2","x","<v><INTEGER>6</INTEGER></v>",0); C(W,"2","x","",1);
	R(P) R(Q) R(R) R(V) R(W) assert(!wrong);
	return 0;
}
