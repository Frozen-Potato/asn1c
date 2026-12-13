/*
 * asn_encode_to_new_buffer() returns a NULL buffer, and -1 in .result.encoded,
 * when the encoder fails (asn_application.h; it returned the part written,
 * "<Big>", before). A success returns a NUL terminated buffer. See
 * 435-real-new-buffer-failure-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Big.h>
#include <Pair.h>

int
main(void) {
	/* a binary exponent beyond 2^60: no text */
	uint8_t huge[11] = { 0x83, 0x08, 0x40, 0, 0, 0, 0, 0, 0, 0, 0x01 };
	enum asn_transfer_syntax ts[] = { ATS_BASIC_XER, ATS_CANONICAL_XER,
	                                  ATS_JER, ATS_JER_MINIFIED };
	asn_encode_to_new_buffer_result_t e;
	Big_t r;
	Pair_t p;
	size_t k;

	memset(&r, 0, sizeof(r));
	r.buf = huge;
	r.size = sizeof(huge);
	for(k = 0; k < sizeof(ts) / sizeof(ts[0]); k++) {
		e = asn_encode_to_new_buffer(0, ts[k], &asn_DEF_Big, &r);
		assert(e.result.encoded == -1);
		assert(e.buffer == NULL);
	}

	/* a REAL that holds nothing */
	memset(&r, 0, sizeof(r));
	for(k = 0; k < sizeof(ts) / sizeof(ts[0]); k++) {
		e = asn_encode_to_new_buffer(0, ts[k], &asn_DEF_Big, &r);
		assert(e.result.encoded == -1);
		assert(e.buffer == NULL);
	}

	/* a constraint of a member: the PER encoder refuses a value out of range */
	memset(&p, 0, sizeof(p));
	p.a = 11;
	asn_double2REAL(&p.r, 1.5);
	e = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Pair, &p);
	assert(e.result.encoded == -1);
	assert(e.buffer == NULL);
	p.a = 7;
	e = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Pair, &p);
	assert(e.result.encoded > 0 && e.buffer);
	assert(((char *)e.buffer)[(size_t)(e.result.encoded)] == '\0');
	free(e.buffer);
	e = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, &asn_DEF_Pair, &p);
	assert(e.result.encoded > 0 && e.buffer);
	free(e.buffer);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Pair, &p);
	return 0;
}
