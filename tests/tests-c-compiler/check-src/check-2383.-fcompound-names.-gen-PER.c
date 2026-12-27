/*
 * The objects of a set whose governor is its own parameter are those of the
 * table: see 2383-set-of-dummy-class-OK.asn1. UPER (X.691): the id is an
 * unconstrained INTEGER, the open type a length and the octets.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Msg.h>

int
main(void) {
	static const uint8_t one[] = { 0x01, 0x01, 0x01, 0x80 };
	static const uint8_t two[] = { 0x01, 0x02, 0x01, 0x00 };
	const uint8_t *vectors[2] = { one, two };
	int i;

	for(i = 0; i < 2; i++) {
		Msg_t *msg = 0;
		uint8_t buf[16];
		asn_enc_rval_t er;

		assert(asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Msg,
			(void **)&msg, vectors[i], sizeof(one)).code == RC_OK);
		assert(msg->id == i + 1);
		er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER,
			&asn_DEF_Msg, msg, buf, sizeof(buf));
		assert(er.encoded == (ssize_t)sizeof(one));
		assert(!memcmp(buf, vectors[i], sizeof(one)));
		assert(asn_check_constraints(&asn_DEF_Msg, msg, 0, 0) == 0);
		ASN_STRUCT_FREE(asn_DEF_Msg, msg);
	}

	return 0;
}
