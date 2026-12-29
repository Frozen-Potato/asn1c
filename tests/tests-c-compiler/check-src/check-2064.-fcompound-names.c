/*
 * BER of [[ ]] groups whose components have equal tags (KNOWN-ISSUES row
 * 715): the position tells them apart. Every encoding is decoded whole, in
 * pieces of every size and cut at every octet, with definite and indefinite
 * length, encoded again, and sent through XER.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <G1.h>
#include <G2.h>
#include <G3.h>
#include <G4.h>
#include <G5.h>
#include <G6.h>

static int failures;

static size_t
from_hex(const char *hex, unsigned char *out) {
	size_t n = 0;
	for(; *hex; hex += 2) {
		unsigned x;
		assert(sscanf(hex, "%2x", &x) == 1);
		out[n++] = (unsigned char)x;
	}
	return n;
}

static void
failed(const asn_TYPE_descriptor_t *td, const char *what, const char *body) {
	printf("%s: %s: %s\n", td->name, what, body);
	failures++;
}

/* Decode with step more octets each time: 0, or what went wrong */
static int
decode_in_pieces(const asn_TYPE_descriptor_t *td, const unsigned char *buf,
				 size_t size, size_t step, void **st) {
	size_t used = 0, avail = step;
	for(;;) {
		asn_dec_rval_t rv;
		if(avail > size) avail = size;
		rv = ber_decode(0, td, st, buf + used, avail - used);
		used += rv.consumed;
		if(rv.code == RC_OK) return used == size ? 0 : 1;
		if(rv.code == RC_FAIL) return 2;
		if(avail == size) return 3;
		avail += step;
	}
}

/* The SEQUENCE of the body, with a definite or an indefinite length */
static size_t
wrap(const char *body, int indefinite, unsigned char *buf) {
	size_t n = from_hex(body, buf + 2);
	assert(n < 128);
	buf[0] = 0x30;
	if(!indefinite) {
		buf[1] = (unsigned char)n;
		return n + 2;
	}
	buf[1] = 0x80;
	buf[n + 2] = 0;
	buf[n + 3] = 0;
	return n + 4;
}

static void
accept_body(const asn_TYPE_descriptor_t *td, const char *body) {
	unsigned char buf[132], der[132], again[132], xer[2048];
	int indefinite;

	for(indefinite = 0; indefinite < 2; indefinite++) {
		size_t size = wrap(body, indefinite, buf);
		size_t dersize = wrap(body, 0, der);
		size_t step;
		for(step = 1; step <= size; step++) {
			void *st = 0;
			asn_enc_rval_t er;
			if(decode_in_pieces(td, buf, size, step, &st)) {
				failed(td, "not decoded", body);
				ASN_STRUCT_FREE(*td, st);
				return;
			}
			er = der_encode_to_buffer(td, st, again, sizeof(again));
			if(er.encoded != (ssize_t)dersize || memcmp(again, der, dersize))
				failed(td, "other DER", body);
			if(step == size) {
				asn_enc_rval_t xr = asn_encode_to_buffer(0, ATS_BASIC_XER,
					td, st, xer, sizeof(xer));
				void *back = 0;
				asn_dec_rval_t rv;
				assert(xr.encoded > 0 && xr.encoded <= (ssize_t)sizeof(xer));
				rv = asn_decode(0, ATS_BASIC_XER, td, &back, xer,
					(size_t)xr.encoded);
				if(rv.code != RC_OK || td->op->compare_struct(td, st, back))
					failed(td, "XER differs", body);
				ASN_STRUCT_FREE(*td, back);
			}
			ASN_STRUCT_FREE(*td, st);
		}
		for(step = 0; step < size; step++) {	/* Cut */
			void *st = 0;
			asn_dec_rval_t rv = ber_decode(0, td, &st, buf, step);
			if(rv.code == RC_OK) failed(td, "a cut one decoded", body);
			ASN_STRUCT_FREE(*td, st);
		}
	}
}

static void
refuse_body(const asn_TYPE_descriptor_t *td, const char *body) {
	unsigned char buf[132];
	int indefinite;

	for(indefinite = 0; indefinite < 2; indefinite++) {
		size_t size = wrap(body, indefinite, buf);
		size_t step;
		for(step = 1; step <= size; step++) {
			void *st = 0;
			if(!decode_in_pieces(td, buf, size, step, &st))
				failed(td, "decoded", body);
			ASN_STRUCT_FREE(*td, st);
		}
	}
}

/* One INTEGER is b, the first of the two: c is absent */
static void
first_of_them(const asn_TYPE_descriptor_t *td, const char *body) {
	unsigned char buf[132], xer[2048];
	size_t size = wrap(body, 0, buf);
	void *st = 0;
	asn_dec_rval_t rv = ber_decode(0, td, &st, buf, size);
	asn_enc_rval_t er;
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, st, xer,
		sizeof(xer) - 1);
	assert(er.encoded > 0 && er.encoded < (ssize_t)sizeof(xer));
	xer[er.encoded] = 0;
	if(!strstr((char *)xer, "<b>1</b>") || strstr((char *)xer, "<c>"))
		failed(td, (const char *)xer, body);
	ASN_STRUCT_FREE(*td, st);
}

#define B1 "020101"
#define B2 "020102"
#define B3 "020103"

/* The last element is skipped: the DER is that of (kept) */
static void
skips_body(const asn_TYPE_descriptor_t *td, const char *body,
		   const char *kept) {
	unsigned char buf[132], der[132], again[132];
	int indefinite;

	for(indefinite = 0; indefinite < 2; indefinite++) {
		size_t size = wrap(body, indefinite, buf);
		size_t dersize = wrap(kept, 0, der);
		size_t step;
		for(step = 1; step <= size; step++) {
			void *st = 0;
			asn_enc_rval_t er;
			if(decode_in_pieces(td, buf, size, step, &st)) {
				failed(td, "not decoded", body);
				ASN_STRUCT_FREE(*td, st);
				return;
			}
			er = der_encode_to_buffer(td, st, again, sizeof(again));
			if(er.encoded != (ssize_t)dersize || memcmp(again, der, dersize))
				failed(td, "other DER", body);
			ASN_STRUCT_FREE(*td, st);
		}
	}
}

int
main() {
	setvbuf(stdout, 0, _IONBF, 0);
	accept_body(&asn_DEF_G1, "0500");
	accept_body(&asn_DEF_G1, "0500" B1 B2);
	refuse_body(&asn_DEF_G1, "0500" B1);		/* c is missing */
	/* the third may be of a later version (X.680 25.6.3, 52.1) */
	skips_body(&asn_DEF_G1, "0500" B1 B2 B3,
		"0500" B1 B2);

	accept_body(&asn_DEF_G2, "0500");
	accept_body(&asn_DEF_G2, "0500" B1);
	accept_body(&asn_DEF_G2, "0500" B1 B2);
	/* the third may be of a later version (X.680 25.6.3, 52.1) */
	skips_body(&asn_DEF_G2, "0500" B1 B2 B3,
		"0500" B1 B2);

	/* z and then v, which is BOOLEAN or INTEGER as id says */
	accept_body(&asn_DEF_G3, B1);
	accept_body(&asn_DEF_G3, B1 "020105" "0101ff");
	accept_body(&asn_DEF_G3, B2 "020105" "020107");
	refuse_body(&asn_DEF_G3, B2 "020105");
	/* the third may be of a later version (X.680 25.6.3, 52.1) */
	skips_body(&asn_DEF_G3, B2 "020105" "020107" "020109",
		B2 "020105" "020107");

	accept_body(&asn_DEF_G4, "0500" B1 B2);

	accept_body(&asn_DEF_G5, "0500" B1);
	accept_body(&asn_DEF_G5, "0500" B1 B2);
	accept_body(&asn_DEF_G5, "0500" "a0020500" B1 B2);
	accept_body(&asn_DEF_G5, "0500" "a9020500" B1 B2);
	/* the third may be of a later version (X.680 25.6.3, 52.1) */
	skips_body(&asn_DEF_G5, "0500" B1 B2 B3,
		"0500" B1 B2);

	accept_body(&asn_DEF_G6, "0500" B1 B2 B3);
	accept_body(&asn_DEF_G6, "0500" B1 B2 "0101ff" B3);
	refuse_body(&asn_DEF_G6, "0500" B1 B2);
	/* A later version may send that tag here (X.680 25.6.3, 52.1) */
	skips_body(&asn_DEF_G6, "0500" B1 B2 B3 B1, "0500" B1 B2 B3);
	refuse_body(&asn_DEF_G6, "0500" B1 B2 "0101ff" "0101ff" B3);	/* 25.15 */

	first_of_them(&asn_DEF_G2, "0500" B1);
	first_of_them(&asn_DEF_G5, "0500" B1);
	first_of_them(&asn_DEF_G5, "0500" "a9020500" B1);

	assert(failures == 0);
	return 0;
}
