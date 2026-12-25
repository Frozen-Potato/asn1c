/*
 * BER and DER of open types (KNOWN-ISSUES rows 712 and 713):
 * an open type without a tag of its own takes the TLV at its position,
 * whatever the tag is (X.681 14.2 b, X.680 25.6); a type written with a tag in
 * the object (TYPE [5] INTEGER) is read with that tag. Every encoding is
 * decoded whole, in pieces of every size and cut at every octet, with definite
 * and indefinite length, and encoded again.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PMand.h>
#include <POpt.h>
#include <PExt.h>
#include <PNext.h>
#include <PFirst.h>
#include <PTwo.h>
#include <PAdd.h>
#include <PAdd2.h>
#include <PGrp.h>
#include <PCho.h>
#include <PList.h>
#include <PTag.h>

static const struct { const char *id, *value; } cases[] = {
	{ "020101", "020105" },
	{ "020102", "0101ff" },
	{ "020103", "3003020105" },
	{ "020104", "a003020107" },
	{ "020104", "a1020500" },
	{ "020105", "a503020109" },		/* [5] EXPLICIT INTEGER */
	{ "020106", "860109" },			/* [6] IMPLICIT INTEGER */
	{ "020107", "a703020109" },		/* [7] IMPLICIT SEQUENCE */
	{ "020108", "a805a003020107" },		/* [8] CHOICE */
	{ "020109", "a905aa03020109" },		/* [9] [10] INTEGER */
	{ "02010a", "0403010203" }
};

static int failures;

static void
failed(const asn_TYPE_descriptor_t *td, const char *what, const char *hex,
	   int code) {
	printf("%s: %s: %s (%d)\n", td->name, what, hex, code);
	failures++;
}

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

static void
accept_body(const asn_TYPE_descriptor_t *td, const char *body) {
	char hex[200];
	unsigned char der[100], buf[100], out[100];
	size_t der_size, size, i;
	int indefinite;

	sprintf(hex, "30%02x%s", (unsigned)strlen(body) / 2, body);
	der_size = from_hex(hex, der);
	for(indefinite = 0; indefinite < 2; indefinite++) {
		if(indefinite) sprintf(hex, "3080%s0000", body);
		size = from_hex(hex, buf);
		for(i = 1; i <= size; i++) {
			void *st = 0;
			int code = decode_in_pieces(td, buf, size, i, &st);
			if(code) {
				failed(td, "not decoded", hex, code);
			} else {
				asn_enc_rval_t er = der_encode_to_buffer(td, st, out,
					sizeof(out));
				if(er.encoded != (ssize_t)der_size
				   || memcmp(out, der, der_size))
					failed(td, "other DER", hex, (int)er.encoded);
			}
			ASN_STRUCT_FREE(*td, st);
		}
		for(i = 0; i < size; i++) {
			void *st = 0;
			asn_dec_rval_t rv = ber_decode(0, td, &st, buf, i);
			if(rv.code != RC_WMORE) failed(td, "cut", hex, (int)i);
			ASN_STRUCT_FREE(*td, st);
		}
	}
}

static void
decode_one(const asn_TYPE_descriptor_t *td, const char *hex,
		   enum asn_dec_rval_code_e expected) {
	unsigned char buf[100];
	size_t size = from_hex(hex, buf);
	void *st = 0;
	asn_dec_rval_t rv = ber_decode(0, td, &st, buf, size);
	if(rv.code != expected || (rv.code == RC_OK && rv.consumed != size))
		failed(td, "unexpected result", hex, rv.code);
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	char body[200];
	size_t i;

#define ACCEPT(type, ...) do {                      \
		sprintf(body, __VA_ARGS__);                 \
		accept_body(&asn_DEF_##type, body);         \
	} while(0)
	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		const char *id = cases[i].id, *v = cases[i].value;
		unsigned size = (unsigned)strlen(v) / 2;
		ACCEPT(PMand, "%s%s", id, v);
		ACCEPT(POpt, "%s%s", id, v);
		ACCEPT(POpt, "%s", id);
		ACCEPT(PExt, "%s%s", id, v);
		ACCEPT(PNext, "%s%s020121", id, v);
		ACCEPT(PFirst, "%s%s", v, id);
		ACCEPT(PTwo, "%s%s%s", id, v, v);
		ACCEPT(PAdd, "%s", id);
		ACCEPT(PAdd, "%s%s", id, v);
		ACCEPT(PAdd2, "%s%s020121", id, v);
		ACCEPT(PGrp, "%s", id);
		ACCEPT(PGrp, "%s%s", id, v);
		ACCEPT(PCho, "%s%s", id, v);
		ACCEPT(PList, "%s30%02x%s%s", id, 2 * size, v, v);
		ACCEPT(PTag, "%sa0%02x%s", id, size, v);
	}

	/* An unknown extension addition after the open type is skipped */
	decode_one(&asn_DEF_PExt, "3009020101020105850102", RC_OK);
	decode_one(&asn_DEF_PAdd, "3009020101020105850102", RC_OK);
	decode_one(&asn_DEF_PGrp, "3009020101020105850102", RC_OK);

	/* [0] around [5], one of them or both with indefinite length */
	decode_one(&asn_DEF_PTag, "300c020105a080a5030201090000", RC_OK);
	decode_one(&asn_DEF_PTag, "300e020105a080a58002010900000000", RC_OK);
	decode_one(&asn_DEF_PTag, "300c020105a007a5800201090000", RC_OK);

	/* Absent, too many, of another type, with another tag or without it */
	decode_one(&asn_DEF_PMand, "3003020101", RC_FAIL);
	decode_one(&asn_DEF_PNext, "3006020101020105", RC_FAIL);
	decode_one(&asn_DEF_PMand, "3009020101020105020106", RC_FAIL);
	decode_one(&asn_DEF_PMand, "30060201010101ff", RC_FAIL);
	decode_one(&asn_DEF_POpt, "30060201010101ff", RC_FAIL);
	decode_one(&asn_DEF_PMand, "3008020105a603020109", RC_FAIL);
	decode_one(&asn_DEF_PMand, "3006020105020109", RC_FAIL);
	decode_one(&asn_DEF_PMand, "3006020105850109", RC_FAIL);
	decode_one(&asn_DEF_PMand, "3006020106020109", RC_FAIL);
	decode_one(&asn_DEF_PTag, "300a020105a005a603020109", RC_FAIL);
	decode_one(&asn_DEF_PTag, "300a020105a006a503020109", RC_FAIL);
	decode_one(&asn_DEF_PTag, "300c020105a007a5030201090500", RC_FAIL);
	decode_one(&asn_DEF_PTag, "3008020105a503020109", RC_FAIL);

	printf("%d failures\n", failures);
	return failures != 0;
}
