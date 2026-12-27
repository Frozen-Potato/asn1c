#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>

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

/* The encoding of the XER text is exactly the octets, and decodes again */
static void
octets(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
	const char *xer, const char *want, size_t n) {
	uint8_t buf[256], again[256];
	void *st = load(td, xer);
	void *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	assert(st);
	er = asn_encode_to_buffer(0, syntax, td, st, buf, sizeof(buf));
	if(er.encoded != (ssize_t)n || memcmp(buf, want, n)) {
		ssize_t i;
		fprintf(stderr, "%s: got", xer);
		for(i = 0; i < er.encoded; i++) fprintf(stderr, " %02x", buf[i]);
		fprintf(stderr, "\n");
		assert(!"octets");
	}
	rv = asn_decode(0, syntax, td, &back, want, n);
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, syntax, td, back, again, sizeof(again));
	assert(er.encoded == (ssize_t)n && !memcmp(again, want, n));
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*td, back);
}
#define	OCTETS(td, syntax, xer, want) \
	octets(&asn_DEF_##td, syntax, xer, want, sizeof(want) - 1)

int
main(void) {
#define	V(a, b, c) "<T><id>8</id><o><SEQUENCE><a>" #a "</a><b>" #b \
	"</b><c>" #c "</c></SEQUENCE></o><x>77</x></T>"
	OCTETS(T, ATS_DER, V(3, 6, 2),
		"\x30\x15\x80\x01\x08\xa1\x0d\x30\x0b\x02\x01\x03\x02\x01\x06"
		"\xa0\x03\x02\x01\x02\x82\x01\x4d");
	assert(good(&asn_DEF_T, V(3, 1, 0)));
	assert(!good(&asn_DEF_T, V(4, 1, 0)));
	assert(!good(&asn_DEF_T, V(3, 7, 0)));
	assert(!good(&asn_DEF_T, V(3, 0, 0)));
	assert(!good(&asn_DEF_T, V(3, 1, 3)));
	return 0;
}
