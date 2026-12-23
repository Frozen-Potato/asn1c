/*
 * X.691 20.5: a SEQUENCE OF or SET OF whose number of components is fixed
 * and below 64K has no length determinant. The aligned PER codec wrote and
 * read one 0 bit. The expected octets are computed by hand.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <S.h>
#include <T.h>
#include <X.h>
#include <Z.h>
#include <A.h>
#include <U.h>
#include <V.h>
#include <R.h>
#include <Par.h>
#include <Ch.h>
#include <Big.h>
#include <O.h>
#include <Nulls.h>

/* The value of xml is encoded as want, and want decodes to the value. */
static void
check(const asn_TYPE_descriptor_t *td, const char *xml, const uint8_t *want,
      size_t size) {
	void *st = 0, *back = 0;
	uint8_t buf[64];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	ssize_t i;

	rv = asn_decode(0, ATS_BASIC_XER, td, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_ALIGNED_CANONICAL_PER, td, st, buf,
	                          sizeof(buf));
	printf("%s:", td->name);
	for(i = 0; i < er.encoded; i++) printf(" %02x", buf[i]);
	printf("\n");
	fflush(stdout);
	assert(er.encoded == (ssize_t)size && !memcmp(buf, want, size));
	rv = asn_decode(0, ATS_ALIGNED_CANONICAL_PER, td, &back, want, size);
	assert(rv.code == RC_OK && rv.consumed == size);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*td, back);
}

#define CHECK(type, xml, ...)                                        \
	do {                                                         \
		static const uint8_t b[] = {__VA_ARGS__};            \
		check(&asn_DEF_##type, xml, b, sizeof(b));           \
	} while(0)
#define TT "<true/><false/>"

/* Not below 64K: the length determinant stays (20.6), in fragments. */
static void
check_big(void) {
	static uint8_t buf[9000];
	Big_t *st = calloc(1, sizeof(*st)), *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	int i;

	assert(st);
	for(i = 0; i < 65536; i++) {
		BOOLEAN_t *b = calloc(1, sizeof(*b));
		assert(b);
		*b = i & 1;
		assert(ASN_SEQUENCE_ADD(&st->list, b) == 0);
	}
	er = asn_encode_to_buffer(0, ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Big,
	                          st, buf, sizeof(buf));
	assert(er.encoded == 8194 && buf[0] == 0xc4 && buf[1] == 0x55
	       && buf[8193] == 0);
	rv = asn_decode(0, ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Big,
	                (void **)&back, buf, er.encoded);
	assert(rv.code == RC_OK && back->list.count == 65536);
	ASN_STRUCT_FREE(asn_DEF_Big, st);
	ASN_STRUCT_FREE(asn_DEF_Big, back);
}

int
main(void) {
	CHECK(S, "<S><l>" TT "</l><b><true/></b></S>", 0xa0);
	CHECK(T, "<T><l><true/><true/></l><b><false/></b></T>", 0xc0);
	CHECK(X, "<X><l>" TT "</l><b><true/></b></X>", 0x50);
	CHECK(X, "<X><l><true/><true/><true/></l><b><true/></b></X>",
	      0x80, 0x03, 0xf0);
	CHECK(Z, "<Z><l></l><b><true/></b></Z>", 0x80);
	/* a whole encoding without bits is one 0 octet (11.1.3) */
	CHECK(Nulls, "<Nulls><NULL/><NULL/></Nulls>", 0x00);
	CHECK(A, "<A><a><true/></a><l><INTEGER>5</INTEGER><INTEGER>6</INTEGER>"
	         "</l></A>", 0x80, 0x05, 0x06);
	CHECK(U, "<U><INTEGER>5</INTEGER><INTEGER>6</INTEGER></U>",
	      0x01, 0x05, 0x01, 0x06);
	CHECK(V, "<V><true/><true/></V>", 0xc0);
	CHECK(R, "<R><l>" TT "</l><b><true/></b></R>", 0xa0);
	CHECK(Par, "<Par><l><true/><true/><true/></l><b><true/></b></Par>",
	      0xf0);
	CHECK(Ch, "<Ch><x><true/><true/></x></Ch>", 0x60);
	CHECK(O, "<O><id>1</id><v><L2>" TT "</L2></v></O>", 0x01, 0x01, 0x80);
	CHECK(O, "<O><id>2</id><v><Nulls><NULL/><NULL/></Nulls></v></O>",
	      0x02, 0x01, 0x00);
	check_big();
	printf("OK\n");
	return 0;
}
