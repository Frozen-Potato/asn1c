/*
 * A dummy object set passed on as "{S, ...}" (X.681 12.3, X.683 9.7): the U
 * types encode and check their values as the H types, written without it.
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
#include <U6.h>
#include <U7.h>
#include <U8.h>
#include <H1.h>
#include <H2.h>
#include <H3.h>
#include <H4.h>
#include <H5.h>
#include <H6.h>
#include <H7.h>
#include <H8.h>

static void *
read_xer(const asn_TYPE_descriptor_t *td, const char *id, const char *v) {
	static char buf[512];
	void *st = NULL;
	asn_dec_rval_t rv;
	snprintf(buf, sizeof(buf), "<%s><t><id>%s</id><v>%s</v></t></%s>",
		td->xml_tag, id, v, td->xml_tag);
	rv = xer_decode(NULL, td, &st, buf, strlen(buf));
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return NULL;
	}
	return st;
}

/* The same bytes of both types, which both read */
static void
same(const asn_TYPE_descriptor_t *u, const asn_TYPE_descriptor_t *h,
		const char *id, const char *v) {
	static const enum asn_transfer_syntax rules[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER };
	void *su = read_xer(u, id, v), *sh = read_xer(h, id, v);
	size_t i;

	assert(su && sh);
	assert(asn_check_constraints(u, su, NULL, NULL) == 0);
	assert(asn_check_constraints(h, sh, NULL, NULL) == 0);
	for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
		unsigned char bu[128], bh[128];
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

/*
 * The identifiers -1..20 which are accepted are those of the H type: the
 * ones listed, or all of them where the set is extensible.
 */
static void
ids(const asn_TYPE_descriptor_t *u, asn_int_t *uid, const void *su,
		const asn_TYPE_descriptor_t *h, asn_int_t *hid, const void *sh,
		int closed) {
	int i;
	for(i = -1; i <= 20; i++) {
		int ru, rh;
		*uid = *hid = i;
		ru = asn_check_constraints(u, su, NULL, NULL) == 0;
		rh = asn_check_constraints(h, sh, NULL, NULL) == 0;
		assert(ru == rh);
		/* the value is an INTEGER: that of 1 */
		if(closed) assert(ru == (i == 1));
		else if(i == 1 || i == 17) assert(ru);
	}
}

#define	SAME(n, id, v)	same(&asn_DEF_U##n, &asn_DEF_H##n, id, v)
#define	IDS(n, closed)	do {					\
	U##n##_t *u = read_xer(&asn_DEF_U##n, "1", INT);	\
	H##n##_t *h = read_xer(&asn_DEF_H##n, "1", INT);	\
	assert(u && h);						\
	ids(&asn_DEF_U##n, &u->t.id, u, &asn_DEF_H##n, &h->t.id, h, closed); \
	ASN_STRUCT_FREE(asn_DEF_U##n, u);			\
	ASN_STRUCT_FREE(asn_DEF_H##n, h);			\
} while(0)

#define	INT	"<INTEGER>5</INTEGER>"
#define	BOOL	"<BOOLEAN><true/></BOOLEAN>"
#define	NUL	"<NULL/>"

int
main() {
	SAME(1, "1", INT);
	SAME(1, "2", BOOL);
	SAME(2, "1", INT);
	SAME(2, "3", NUL);
	SAME(3, "2", BOOL);
	SAME(4, "1", INT);
	SAME(4, "3", NUL);
	SAME(5, "2", BOOL);
	SAME(5, "9", NUL);
	SAME(6, "1", INT);
	SAME(7, "1", INT);
	SAME(7, "2", BOOL);
	SAME(8, "1", INT);
	SAME(8, "2", BOOL);

	IDS(1, 0);
	IDS(2, 0);
	IDS(3, 0);
	IDS(4, 0);
	IDS(5, 0);
	IDS(6, 1);
	IDS(7, 0);
	IDS(8, 0);
	return 0;
}
