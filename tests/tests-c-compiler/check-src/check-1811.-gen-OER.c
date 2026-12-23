/*
 * X.696: a variable-size number has one or more octets (3.7.11, 3.7.12), so
 * the length of an INTEGER without an upper bound, of a quantity field (17.2)
 * or of an OBJECT IDENTIFIER is never 0, and a long form length determinant
 * has 1 to 127 subsequent octets (8.6.5). The decoder accepted all of these;
 * for an INTEGER with a lower bound of 0 or more it read an octet past the
 * input.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Unsigned.h>
#include <Signed.h>
#include <SeqU.h>
#include <SeqI.h>
#include <List.h>
#include <SetL.h>
#include <Oid.h>
#include <Roid.h>
#include <Octets.h>
#include <Value.h>

/* One call (on an exact-size copy), or the input one octet at a time. */
static enum asn_dec_rval_code_e
decode(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size,
       int pieces) {
	void *st = 0;
	asn_dec_rval_t rv = {RC_WMORE, 0};
	size_t off = 0, end;

	if(!pieces) {
		uint8_t *exact = (uint8_t *)malloc(size);
		assert(exact);
		memcpy(exact, buf, size);
		rv = asn_decode(0, ATS_CANONICAL_OER, td, &st, exact, size);
		free(exact);
	} else {
		for(end = 1; end <= size; end++) {
			rv = asn_decode(0, ATS_CANONICAL_OER, td, &st, buf + off,
			                end - off);
			assert(rv.consumed <= end - off);
			off += rv.consumed;
			if(rv.code != RC_WMORE) break;
		}
	}
	ASN_STRUCT_FREE(*td, st);
	return rv.code;
}

static void
expect(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size,
       enum asn_dec_rval_code_e code) {
	int pieces;
	for(pieces = 0; pieces < 2; pieces++) {
		enum asn_dec_rval_code_e got = decode(td, buf, size, pieces);
		printf("%s %02x pieces=%d: %d\n", td->name, buf[0], pieces,
		       (int)got);
		fflush(stdout);
		assert(got == code);
	}
}

#define EXPECT(code, type, ...)                                  \
	do {                                                     \
		static const uint8_t b[] = {__VA_ARGS__};        \
		expect(&asn_DEF_##type, b, sizeof(b), code);     \
	} while(0)
#define REFUSED(type, ...) EXPECT(RC_FAIL, type, __VA_ARGS__)
#define ACCEPTED(type, ...) EXPECT(RC_OK, type, __VA_ARGS__)

int
main(void) {
	/* a number of no octet */
	REFUSED(Unsigned, 0);
	REFUSED(Signed, 0);
	REFUSED(SeqU, 0xff, 0);
	REFUSED(SeqI, 0xff, 0);
	REFUSED(Unsigned, 0x81, 0);
	REFUSED(List, 0);
	REFUSED(List, 0x81, 0);
	REFUSED(SetL, 0);
	REFUSED(Oid, 0);
	/* a long form length determinant without subsequent octets */
	REFUSED(Unsigned, 0x80);
	REFUSED(Signed, 0x80);
	REFUSED(List, 0x80);
	REFUSED(Octets, 0x80);
	REFUSED(Value, 0x80);
	REFUSED(Oid, 0x80);

	/* the shortest valid encodings */
	ACCEPTED(Unsigned, 1, 0);
	ACCEPTED(Signed, 1, 0xff);
	ACCEPTED(SeqU, 0xff, 1, 0);
	ACCEPTED(SeqI, 0xff, 1, 0x80);
	ACCEPTED(List, 1, 0);
	ACCEPTED(List, 1, 1, 0xff);
	ACCEPTED(SetL, 1, 0);
	ACCEPTED(Oid, 1, 0x2a);
	ACCEPTED(Roid, 1, 5);
	/* a RELATIVE-OID without arcs is a value (check-217) */
	ACCEPTED(Roid, 0);
	/* BASIC-OER: the long form of a short length */
	ACCEPTED(Unsigned, 0x81, 1, 5);
	/* an OCTET STRING of no octet; the REAL value plus zero */
	ACCEPTED(Octets, 0);
	ACCEPTED(Value, 0);

	printf("OK\n");
	return 0;
}
