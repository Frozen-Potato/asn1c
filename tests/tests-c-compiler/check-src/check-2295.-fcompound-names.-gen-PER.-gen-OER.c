/*
 * KNOWN-ISSUES row 821: the id of a table is a member of a defined type which
 * names the class field. The octets are those of X.691 worked by hand, which
 * the Go code of the module gives too (2295_defined_id_test.go).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <Ta2295.h>
#include <Tb2295.h>
#include <Tc2295.h>
#include <Td2295.h>
#include <Te2295.h>
#include <Tf2295.h>
#include <Th2295.h>
#include <Ti2295.h>
#include <Tj2295.h>

static void
check(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
	  const char *hex) {
	uint8_t in[32], out[32];
	size_t n = strlen(hex) / 2, i;
	unsigned int byte;
	void *st = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	for(i = 0; i < n; i++) {
		assert(sscanf(hex + 2 * i, "%2x", &byte) == 1);
		in[i] = byte;
	}
	rv = asn_decode(0, syntax, td, &st, in, n);
	assert(rv.code == RC_OK);
	assert(rv.consumed == n);
	assert(!asn_check_constraints(td, st, 0, 0));
	er = asn_encode_to_buffer(0, syntax, td, st, out, sizeof(out));
	assert(er.encoded == (ssize_t)n);
	assert(!memcmp(in, out, n));
	ASN_STRUCT_FREE(*td, st);
}

#define CHECK(T, aper, uper)                                   \
	do {                                                       \
		check(&asn_DEF_##T, ATS_ALIGNED_BASIC_PER, aper);      \
		check(&asn_DEF_##T, ATS_UNALIGNED_BASIC_PER, uper);    \
	} while(0)

int
main(void) {
	static const uint8_t no_object[] = {0x0c, 0x01, 0x54};
	Ta2295_t *ta = 0;
	asn_dec_rval_t rv;

	CHECK(Ta2295, "040154", "0402a8");
	CHECK(Tb2295, "840180", "840300");
	CHECK(Tb2295, "04", "04");
	CHECK(Tc2295, "60012c010a0007", "696008500e");
	CHECK(Td2295, "01900100", "64004000");
	CHECK(Te2295, "01900180", "64006000");
	CHECK(Tf2295, "02012c010a01900180", "024b004299001800");
	CHECK(Th2295, "200180", "201800");
	CHECK(Ti2295, "0001900180", "32003000");
	CHECK(Tj2295, "01050160", "01050160");

	/* id 3: no object of S2295 */
	rv = asn_decode(0, ATS_ALIGNED_BASIC_PER, &asn_DEF_Ta2295, (void **)&ta,
					no_object, sizeof(no_object));
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_Ta2295, ta);
	return 0;
}
