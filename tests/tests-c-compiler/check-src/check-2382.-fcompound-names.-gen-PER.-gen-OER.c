/*
 * The values of an object set in a constraint: checked, and not visible to
 * PER and OER, so encoded as an unconstrained INTEGER (X.691 13.2.6, 11.8;
 * X.696 10.4). See 2382-values-from-objects-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <L.h>
#include <E.h>
#include <R.h>
#include <U.h>
#include <C.h>

static void
is(const asn_TYPE_descriptor_t *td, asn_int_t value,
   enum asn_transfer_syntax ats, const uint8_t *want, size_t size) {
	uint8_t buf[16];
	asn_int_t *back = 0;
	INTEGER_t wide;
	const void *st = &value;
	asn_enc_rval_t er;

	(void)wide;
	er = asn_encode_to_buffer(0, ats, td, st, buf, sizeof(buf));
	if(er.encoded != (ssize_t)size || memcmp(buf, want, size)) {
		ssize_t i;
		fprintf(stderr, "%s %ld:", td->name, (long)value);
		for(i = 0; i < er.encoded; i++)
			fprintf(stderr, " %02x", buf[i]);
		fprintf(stderr, "\n");
		assert(!"octets");
	}
	assert(asn_decode(0, ats, td, (void **)&back, want, size).code
		== RC_OK);
	assert(*back == value);
	ASN_STRUCT_FREE(*td, back);
}

static int
valid(const asn_TYPE_descriptor_t *td, asn_int_t value) {
	return asn_check_constraints(td, &value, 0, 0) == 0;
}

#define	UPER(T, v, ...) do { static const uint8_t w[] = { __VA_ARGS__ }; \
	is(&asn_DEF_##T, v, ATS_UNALIGNED_BASIC_PER, w, sizeof(w)); } while(0)
#define	OER(T, v, ...) do { static const uint8_t w[] = { __VA_ARGS__ }; \
	is(&asn_DEF_##T, v, ATS_BASIC_OER, w, sizeof(w)); } while(0)

int
main(void) {
	/* {1 | 5} */
	UPER(A, 5, 0x01, 0x05);
	OER(A, 5, 0x01, 0x05);
	assert(valid(&asn_DEF_A, 1) && valid(&asn_DEF_A, 5));
	assert(!valid(&asn_DEF_A, 3));

	/* the serially applied (0..7) stays visible */
	UPER(B, 5, 0xa0);
	OER(B, 5, 0x05);
	assert(valid(&asn_DEF_B, 5) && !valid(&asn_DEF_B, 4));

	/* a value set field: {2 | 3} */
	UPER(L, 3, 0x01, 0x03);
	assert(valid(&asn_DEF_L, 2) && !valid(&asn_DEF_L, 5));

	UPER(E, 3, 0x01, 0x03);
	assert(valid(&asn_DEF_E, 3) && !valid(&asn_DEF_E, 5));

	/* through an actual parameter */
	UPER(R, 5, 0x01, 0x05);
	OER(R, 5, 0x01, 0x05);
	assert(valid(&asn_DEF_R, 1) && !valid(&asn_DEF_R, 2));

	UPER(U, 9, 0x01, 0x09);
	assert(valid(&asn_DEF_U, 9) && !valid(&asn_DEF_U, 8));

	/* the set named in capitals only */
	UPER(C, 5, 0x01, 0x05);
	OER(C, 5, 0x01, 0x05);
	assert(valid(&asn_DEF_C, 5) && !valid(&asn_DEF_C, 9));

	return 0;
}
