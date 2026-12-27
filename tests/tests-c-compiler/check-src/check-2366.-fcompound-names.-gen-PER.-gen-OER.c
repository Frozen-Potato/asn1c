#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <S.h>

/* The structure which the XER text holds, or NULL */
static void *
load(const asn_TYPE_descriptor_t *td, const char *xer) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &st, xer,
		strlen(xer));
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return 0;
	}
	return st;
}

static int
good(const asn_TYPE_descriptor_t *td, const char *xer) {
	char err[128];
	size_t len = sizeof(err);
	void *st = load(td, xer);
	int ok;
	assert(st);
	ok = asn_check_constraints(td, st, err, &len) == 0;
	ASN_STRUCT_FREE(*td, st);
	return ok;
}

int
main(void) {
#define	S(id, v) "<S><a>" #id "</a><e><INTEGER>" #v "</INTEGER></e></S>"
	assert(good(&asn_DEF_S, S(5, 5)));
	assert(!good(&asn_DEF_S, S(5, 6)));
	assert(good(&asn_DEF_S, S(6, 6)));
	assert(good(&asn_DEF_S, S(6, 8)));
	assert(!good(&asn_DEF_S, S(6, 5)));
	assert(!good(&asn_DEF_S, S(6, 9)));
	assert(good(&asn_DEF_S, S(9, 9)));
	assert(!good(&asn_DEF_S, S(9, 10)));
	return 0;
}
