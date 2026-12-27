#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>
#include <U.h>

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
	OCTETS(T, ATS_DER, "<T><id>5</id><v><BOOLEAN><true/></BOOLEAN></v>"
		"<e><p/></e></T>", "\x30\x08\x80\x01\x05\xa1\x03\x01\x01\xff");
	OCTETS(T, ATS_DER, "<T><id>7</id><v><NULL></NULL></v></T>",
		"\x30\x07\x80\x01\x07\xa1\x02\x05\x00");
	OCTETS(U, ATS_DER, "<U><id>5</id><v><BOOLEAN><true/></BOOLEAN></v></U>",
		"\x30\x08\x80\x01\x05\xa1\x03\x01\x01\xff");
	return 0;
}
