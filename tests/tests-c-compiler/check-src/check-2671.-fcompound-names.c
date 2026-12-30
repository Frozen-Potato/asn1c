/*
 * XER: white-space and comments before the empty element of a BOOLEAN or
 * special REAL value and before its "/>" (X.680 12.1.4), and a control
 * character element which has the name of the string element it is in.
 */
#undef	NDEBUG
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <T.h>

static void
decode(const char *b, const char *r, const char *so, const char *bel,
       int ok) {
	char in[512];
	T_t *st = 0;
	asn_dec_rval_t rv;
	double d = 0;

	snprintf(in, sizeof(in),
	         "<T><b>%s</b><r>%s</r><so>%s</so><bel>%s</bel></T>",
	         b, r, so, bel);
	rv = xer_decode(0, &asn_DEF_T, (void **)&st, in, strlen(in));
	if((rv.code == RC_OK) != ok) {
		printf("%s: %d\n", in, rv.code);
		assert(!"decode");
	}
	if(ok) {
		assert(st->b);
#ifdef	ASN_USE_WIDE_REAL
		assert(asn_REAL2double(&st->r, &d) == 0);
#else
		d = st->r;
#endif
		assert(isinf(d));
		assert(st->so.size == 0 || st->so.buf[st->so.size - 1] == 0x0e);
		assert(st->bel.size == 0 || st->bel.buf[st->bel.size - 1] == 7);
	}
	ASN_STRUCT_FREE(asn_DEF_T, st);
}

int
main(void) {
	const char *t = "<true/>";
	const char *inf = "<PLUS-INFINITY/>";

	decode(t, inf, "", "", 1);
	decode(" <true/>", inf, "", "", 1);
	decode("\r\n\t<true/>\n", inf, "", "", 1);
	decode("<!-- c --> <true />", inf, "", "", 1);
	decode(t, " <PLUS-INFINITY/> ", "", "", 1);
	decode(t, "<PLUS-INFINITY />", "", "", 1);
	decode(t, "\n<MINUS-INFINITY\t\r\n/>", "", "", 1);
	decode(t, inf, "<so/>", "", 1);
	decode(t, inf, "a<so/>b<so/>", "<bel/>", 1);
	decode(t, inf, "", " <bel/>", 1);

	decode(" ", inf, "", "", 0);
	decode("x<true/>", inf, "", "", 0);
	decode(t, "<PLUS-INFINITY x/>", "", "", 0);
	decode(t, "<PLUS- INFINITY/>", "", "", 0);
	decode(t, "<PLUS/>", "", "", 0);
	decode(t, inf, "<x/>", "", 0);
	decode(t, inf, "<so></so>", "", 0);

	return 0;
}
