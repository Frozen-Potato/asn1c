/*
 * An extension addition whose open types are selected by a component of the
 * holder, with every kind of holder: a bad length of the open type made the
 * OER decoder free the member's structure and keep the pointer to it, and
 * ASN_STRUCT_FREE() then used and freed it again.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <ExtList.h>
#include <ExtChoice.h>
#include <SetList.h>
#include <SetChoice.h>
#include <AltExt.h>
#include <LateSeq.h>
#include <LateSet.h>
#include <GrpSeq.h>
#include <GrpSet.h>

/* A length determinant of nine octets: more than any length can be */
static const uint8_t huge[] = {0x89, 1, 0, 0, 0, 0, 0, 0, 0, 0};

/* One call, or the input one octet at a time. */
static enum asn_dec_rval_code_e
decode(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size,
       int pieces) {
	void *st = 0;
	asn_dec_rval_t rv = {RC_WMORE, 0};
	size_t off = 0, end;

	if(!pieces) {
		uint8_t *exact = (uint8_t *)malloc(size ? size : 1);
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
check(const asn_TYPE_descriptor_t *td, const uint8_t *good, size_t size) {
	uint8_t bad[64];
	size_t at;
	unsigned v;
	int pieces;

	printf("%s\n", td->name);
	fflush(stdout);
	assert(size + sizeof(huge) <= sizeof(bad));
	for(pieces = 0; pieces < 2; pieces++) {
		assert(decode(td, good, size, pieces) == RC_OK);
		for(at = 0; at < size; at++) {
			/* cut short */
			(void)decode(td, good, at, pieces);
			/* the bad length inserted before an octet, or in its place */
			memcpy(bad, good, at);
			memcpy(bad + at, huge, sizeof(huge));
			memcpy(bad + at + sizeof(huge), good + at, size - at);
			(void)decode(td, bad, size + sizeof(huge), pieces);
			memcpy(bad + at + sizeof(huge), good + at + 1, size - at - 1);
			(void)decode(td, bad, size + sizeof(huge) - 1, pieces);
			/* every other value of one octet */
			for(v = 0; v < 256; v++) {
				memcpy(bad, good, size);
				bad[at] = (uint8_t)v;
				(void)decode(td, bad, size, pieces);
			}
		}
	}
}

/* The octets that reached the defect: the open type's length is replaced. */
static void
check_bad(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size) {
	printf("bad %s\n", td->name);
	fflush(stdout);
	assert(decode(td, buf, size, 0) == RC_FAIL);
	assert(decode(td, buf, size, 1) != RC_OK);
}

#define CHECK(type, ...)                                        \
	do {                                                    \
		static const uint8_t b[] = {__VA_ARGS__};       \
		check(&asn_DEF_##type, b, sizeof(b));           \
	} while(0)
#define BAD(type, ...)                                          \
	do {                                                    \
		static const uint8_t b[] = {__VA_ARGS__};       \
		check_bad(&asn_DEF_##type, b, sizeof(b));       \
	} while(0)
#define HUGE_LENGTH 0x89, 1, 0, 0, 0, 0, 0, 0, 0, 0

int
main(void) {
	BAD(ExtList, 0x80, 1, 2, 7, 0x80, HUGE_LENGTH, 1, 1, 1, 0xff);
	BAD(ExtChoice, 0x80, 1, 2, 7, 0x80, HUGE_LENGTH, 0x80, 1, 0xff);
	BAD(SetList, 0x80, 1, 2, 7, 0x80, HUGE_LENGTH, 1, 1, 1, 0xff);
	BAD(SetChoice, 0x80, 1, 2, 7, 0x80, HUGE_LENGTH, 0x80, 1, 0xff);
	BAD(AltExt, 1, 0x81, HUGE_LENGTH, 1, 0xff);

	CHECK(ExtList, 0x80, 1, 2, 7, 0x80, 4, 1, 1, 1, 0xff);
	CHECK(ExtChoice, 0x80, 1, 2, 7, 0x80, 3, 0x80, 1, 0xff);
	CHECK(SetList, 0x80, 1, 2, 7, 0x80, 4, 1, 1, 1, 0xff);
	CHECK(SetChoice, 0x80, 1, 2, 7, 0x80, 3, 0x80, 1, 0xff);
	CHECK(AltExt, 1, 0x81, 2, 1, 0xff);
	CHECK(LateSeq, 0x80, 0xff, 2, 6, 0xc0, 2, 1, 0xff, 1, 1);
	CHECK(LateSet, 0x80, 0xff, 2, 6, 0xc0, 2, 1, 0xff, 1, 1);
	CHECK(GrpSeq, 0x80, 1, 2, 7, 0x80, 2, 1, 0xff);
	CHECK(GrpSet, 0x80, 1, 2, 7, 0x80, 2, 1, 0xff);

	printf("OK\n");
	return 0;
}
