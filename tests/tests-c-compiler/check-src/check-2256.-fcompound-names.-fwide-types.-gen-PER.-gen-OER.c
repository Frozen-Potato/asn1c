/*
 * A table constraint on a defined type of a class value field (id Top2 ({S}),
 * Top2 ::= CL.&id (0..5)) is checked as on CL.&id itself (X.680 17.3, X.682
 * 10.1, 10.6 b); the range of Top2 stays, an extensible set accepts what it
 * does not know, and the octets are those of Top2.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>
#include <L.h>
#include <A.h>
#include <AA.h>
#include <C.h>
#include <T3.h>
#include <I.h>
#include <E.h>

/* ids of S are 1 and 2: 3 is in the range of Top2 and not in the set */
static void
check(const asn_TYPE_descriptor_t *td, const char *format, int value, int ok) {
	char text[128];
	uint8_t buf[16];
	void *st = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	snprintf(text, sizeof(text), format, value);
	rv = asn_decode(0, ATS_BASIC_XER, td, &st, text, strlen(text));
	assert(rv.code == RC_OK);
	assert(!asn_check_constraints(td, st, 0, 0) == ok);
	/* the check refuses nothing else: a value of Top2 is still encoded */
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, st, buf,
							  sizeof(buf));
	assert((er.encoded > 0) == (value <= 5));
	ASN_STRUCT_FREE(*td, st);
}

#define CHECK(T, format)                     \
	do {                                     \
		check(&asn_DEF_##T, format, 1, 1);   \
		check(&asn_DEF_##T, format, 2, 1);   \
		check(&asn_DEF_##T, format, 3, 0);   \
	} while(0)

int
main(void) {
	CHECK(T, "<T><id>%d</id></T>");
	CHECK(L, "<L><Top2>%d</Top2></L>");
	CHECK(A, "<A>%d</A>");
	CHECK(AA, "<AA>%d</AA>");
	CHECK(C, "<C><a>%d</a></C>");
	CHECK(T3, "<T3><id>%d</id></T3>");
	CHECK(T3, "<T3><id>1</id><o>%d</o></T3>");
	CHECK(T3, "<T3><id>1</id><d>%d</d></T3>");
	CHECK(I, "<I><id>%d</id></I>");
	check(&asn_DEF_E, "<E><id>%d</id></E>", 3, 1);
	check(&asn_DEF_E, "<E><id>%d</id></E>", 6, 0);
	return 0;
}
