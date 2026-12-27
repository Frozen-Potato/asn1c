/*
 * The values of "V{T} T" are checked and visible to PER (X.691 10.3).
 * See 2384-parameterized-value-set-of-type-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <W1.h>
#include <W3.h>
#include <W4.h>
#include <W5.h>
#include <W6.h>
#include <W7.h>

static void
is(const asn_TYPE_descriptor_t *td, asn_int_t value, uint8_t want) {
	uint8_t buf[16];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER,
		td, &value, buf, sizeof(buf));
	assert(er.encoded == 1);
	if(buf[0] != want) {
		fprintf(stderr, "%s %ld: %02x\n", td->name, (long)value, buf[0]);
		assert(!"octets");
	}
}

static int
valid(const asn_TYPE_descriptor_t *td, asn_int_t value) {
	return asn_check_constraints(td, &value, 0, 0) == 0;
}

int
main(void) {
	is(&asn_DEF_W1, 2, 0x80);	/* 1..2: one bit */
	is(&asn_DEF_W3, 2, 0x80);
	is(&asn_DEF_W4, 4, 0x30);	/* 1..9: four bits */
	is(&asn_DEF_W4, 9, 0x80);
	is(&asn_DEF_W5, 7, 0xc0);	/* 1..7: three bits */

	assert(valid(&asn_DEF_W1, 1) && !valid(&asn_DEF_W1, 3));
	assert(valid(&asn_DEF_W3, 2) && !valid(&asn_DEF_W3, 3));
	assert(valid(&asn_DEF_W4, 1) && valid(&asn_DEF_W4, 9));
	assert(!valid(&asn_DEF_W4, 5));
	assert(valid(&asn_DEF_W5, 7) && !valid(&asn_DEF_W5, 3));

	is(&asn_DEF_W6, 2, 0x80);
	is(&asn_DEF_W7, 2, 0x80);
	assert(valid(&asn_DEF_W6, 1) && !valid(&asn_DEF_W6, 3));
	assert(valid(&asn_DEF_W7, 2) && !valid(&asn_DEF_W7, 3));

	return 0;
}
