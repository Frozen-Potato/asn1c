#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Ta.h>
#include <Tb.h>
#include <Tc.h>
#include <Td.h>
#include <Te.h>
#include <Tf.h>
#include <Tg.h>
#include <Th.h>
#include <Ti.h>
#include <Tj.h>
#include <Tk.h>
#include <Tl.h>
#include <Tm.h>
#include <Ra.h>
#include <Rb.h>
#include <Rc.h>
#include <Rd.h>
#include <Re.h>
#include <Rf.h>
#include <Rg.h>
#include <Rk.h>
#include <Rl.h>
#include <Rm.h>

/* Tags on dummy types in object set and object bodies (X.680 31.2.7 c) */

static size_t
encode(enum asn_transfer_syntax s, const asn_TYPE_descriptor_t *td,
	const char *xml, uint8_t *buf, size_t size) {
	void *st = 0, *back = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	rv = xer_decode(0, td, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	er = asn_encode_to_buffer(0, s, td, st, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	rv = asn_decode(0, s, td, &back, buf, er.encoded);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*td, back);
	return er.encoded;
}

/* The open type holds the encoding of the parameterized type */
static void
same(const asn_TYPE_descriptor_t *t, const char *x,
	const asn_TYPE_descriptor_t *r, const char *y) {
	static const enum asn_transfer_syntax syntax[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER
	};
	uint8_t a[128], b[128];
	unsigned int i;

	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		size_t n = encode(syntax[i], t, x, a, sizeof(a));
		size_t m = encode(syntax[i], r, y, b, sizeof(b));
		assert(n > m && memcmp(a + n - m, b, m) == 0);
	}
}

#define	V(x)	"<q>" x "</q><r>0A</r>"
#define	X(t, x)	"<" #t "><i>1</i><v><SEQUENCE>" V(x) "</SEQUENCE></v></" #t ">"
#define	Y(t, x)	"<" #t ">" V(x) "</" #t ">"

int
main(void) {
	uint8_t a[128];
	size_t n;

	/* q: [0] EXPLICIT INTEGER, r: [1] */
	n = encode(ATS_DER, &asn_DEF_Ra, Y(Ra, "4"), a, sizeof(a));
	assert(n == 10 && !memcmp(a,
		"\x30\x08\xa0\x03\x02\x01\x04\x81\x01\x0a", 10));
	/* [5] of the actual inside [0] */
	n = encode(ATS_DER, &asn_DEF_Rc, Y(Rc, "4"), a, sizeof(a));
	assert(n == 10 && !memcmp(a,
		"\x30\x08\xa0\x03\x85\x01\x04\x81\x01\x0a", 10));

	same(&asn_DEF_Ta, X(Ta, "4"),
		&asn_DEF_Ra, Y(Ra, "4"));
	same(&asn_DEF_Tb, X(Tb, "<m>4</m>"),
		&asn_DEF_Rb, Y(Rb, "<m>4</m>"));
	same(&asn_DEF_Tc, X(Tc, "4"),
		&asn_DEF_Rc, Y(Rc, "4"));
	same(&asn_DEF_Td, X(Td, "4"),
		&asn_DEF_Rd, Y(Rd, "4"));
	same(&asn_DEF_Te, X(Te, "4"),
		&asn_DEF_Re, Y(Re, "4"));
	same(&asn_DEF_Tf, X(Tf, "4"),
		&asn_DEF_Rf, Y(Rf, "4"));
	same(&asn_DEF_Tg, X(Tg, "4"),
		&asn_DEF_Rg, Y(Rg, "4"));
	/* around comments: as P{INTEGER}; as the IMPLICIT template */
	same(&asn_DEF_Th, X(Th, "4"), &asn_DEF_Ra, Y(Ra, "4"));
	same(&asn_DEF_Ti, X(Ti, "4"), &asn_DEF_Rg, Y(Rg, "4"));
	same(&asn_DEF_Tj, X(Tj, "4"), &asn_DEF_Ra, Y(Ra, "4"));
	same(&asn_DEF_Tk,
		"<Tk><i>1</i><v><SEQUENCE><z>q</z><q>4</q></SEQUENCE></v></Tk>",
		&asn_DEF_Rk, "<Rk><z>q</z><q>4</q></Rk>");
	same(&asn_DEF_Tl,
		"<Tl><i>1</i><v><SEQUENCE><q>4</q><s/></SEQUENCE></v></Tl>",
		&asn_DEF_Rl, "<Rl><q>4</q><s/></Rl>");
	same(&asn_DEF_Tm, "<Tm><i>1</i><v><SEQUENCE_OF><INTEGER>4</INTEGER>"
		"</SEQUENCE_OF></v></Tm>",
		&asn_DEF_Rm, "<Rm><INTEGER>4</INTEGER></Rm>");
	return 0;
}
