/*
 * A dummy reference as an actual parameter of a parameterized object written
 * in braces in the body of a parameterized type (X.683 8.4, 9.5 to 9.8).
 * The U types encode as the H types, which are written without parameters.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <U1.h>
#include <U2.h>
#include <U3.h>
#include <U4.h>
#include <U5.h>
#include <H1.h>
#include <H2.h>
#include <H3.h>
#include <H4.h>
#include <H5.h>

static void *
read_xer(const asn_TYPE_descriptor_t *td, const char *inner) {
	static char buf[2048];
	void *st = NULL;
	asn_dec_rval_t rv;
	snprintf(buf, sizeof(buf), "<%s>%s</%s>", td->xml_tag, inner,
		td->xml_tag);
	rv = xer_decode(NULL, td, &st, buf, strlen(buf));
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return NULL;
	}
	return st;
}

/* The value is one of both types, with the same bytes, which both read */
static void
same(const asn_TYPE_descriptor_t *u, const asn_TYPE_descriptor_t *h,
		const char *inner) {
	static const enum asn_transfer_syntax rules[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER };
	void *su = read_xer(u, inner), *sh = read_xer(h, inner);
	size_t i;

	assert(su && sh);
	assert(asn_check_constraints(u, su, NULL, NULL) == 0);
	assert(asn_check_constraints(h, sh, NULL, NULL) == 0);
	for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
		unsigned char bu[512], bh[512];
		asn_enc_rval_t eu, eh;
		asn_dec_rval_t rv;
		void *back = NULL;
		size_t len;

		eu = asn_encode_to_buffer(NULL, rules[i], u, su, bu, sizeof(bu));
		eh = asn_encode_to_buffer(NULL, rules[i], h, sh, bh, sizeof(bh));
		assert(eu.encoded > 0 && eu.encoded == eh.encoded);
		len = (size_t)eu.encoded;
		assert(len <= sizeof(bu) && !memcmp(bu, bh, len));
		rv = asn_decode(NULL, rules[i], u, &back, bh, len);
		assert(rv.code == RC_OK);
		assert(u->op->compare_struct(u, su, back) == 0);
		ASN_STRUCT_FREE(*u, back);
	}
	ASN_STRUCT_FREE(*u, su);
	ASN_STRUCT_FREE(*h, sh);
}

/* Neither type accepts it */
static void
neither(const asn_TYPE_descriptor_t *u, const asn_TYPE_descriptor_t *h,
		const char *inner) {
	void *su = read_xer(u, inner), *sh = read_xer(h, inner);
	assert(!su || asn_check_constraints(u, su, NULL, NULL) != 0);
	assert(!sh || asn_check_constraints(h, sh, NULL, NULL) != 0);
	ASN_STRUCT_FREE(*u, su);
	ASN_STRUCT_FREE(*h, sh);
}

#define	SAME(n, x)	same(&asn_DEF_U##n, &asn_DEF_H##n, (x))
#define	NEITHER(n, x)	neither(&asn_DEF_U##n, &asn_DEF_H##n, (x))

#define	T(id, v)	"<t><id>" id "</id><v>" v "</v></t>"
#define	INT		"<INTEGER>5</INTEGER>"
#define	BOOL		"<BOOLEAN><true/></BOOLEAN>"
#define	NUL		"<NULL/>"
#define	ID		"<INTEGER>2</INTEGER>"
#define	Y(t, uid, uv)	t "<u><id>" uid "</id><v>" uv "</v></u>" \
			"<v><id>1</id><v>" ID "</v></v>" \
			"<w><id>1</id><v>" ID "</v></w>"

int
main() {
	SAME(1, T("3", INT));
	NEITHER(1, T("4", INT));
	NEITHER(1, T("3", BOOL));
	SAME(2, T("4", INT));
	NEITHER(2, T("3", INT));
	SAME(3, "<w>" T("7", INT) "</w>");
	NEITHER(3, "<w>" T("3", INT) "</w>");

	SAME(4, Y(T("5", BOOL), "6", INT));
	SAME(4, Y(T("2", NUL), "9", NUL));
	SAME(4, Y(T("6", INT), "8", BOOL));
	NEITHER(4, Y(T("5", INT), "6", INT));
	NEITHER(4, Y(T("5", BOOL), "3", INT));
	NEITHER(4, Y(T("5", BOOL), "9", INT));

	/* the "m" of the user is 7, that of the body 50 */
	SAME(5, T("7", INT));
	SAME(5, T("50", BOOL));
	NEITHER(5, T("7", BOOL));
	NEITHER(5, T("50", INT));
	return 0;
}
