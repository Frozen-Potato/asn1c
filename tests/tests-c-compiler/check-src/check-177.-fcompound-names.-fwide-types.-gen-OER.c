/*
 * OER of a float-narrowed REAL (X.696 12.2: the 4 octet IEEE binary32 form)
 * as a named type, as an inline member of a SEQUENCE, an OPTIONAL member, a
 * CHOICE alternative and as the element of a SEQUENCE OF.  An inline member
 * must be written exactly like the named type; the double REAL member keeps
 * the length-prefixed form.  The values are read from XER text, so the test
 * does not depend on how the member is stored.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <string.h>
#include <assert.h>

#include <Fl.h>
#include <N.h>
#include <M.h>
#include <O.h>
#include <C.h>
#include <L.h>
#include <LF.h>
#include <M2.h>

static void check(const asn_TYPE_descriptor_t *td, const char *xer,
		const uint8_t *want, size_t want_len) {
	void *s = 0, *back = 0;
	uint8_t buf[64];
	asn_dec_rval_t dr;
	asn_enc_rval_t er;

	dr = xer_decode(0, td, &s, xer, strlen(xer));
	assert(dr.code == RC_OK);

	er = oer_encode_to_buffer(td, 0, s, buf, sizeof(buf));
	assert(er.encoded >= 0 && (size_t)er.encoded == want_len);
	assert(memcmp(buf, want, want_len) == 0);

	dr = oer_decode(0, td, &back, buf, want_len);
	assert(dr.code == RC_OK && dr.consumed == want_len);
	assert(xer_equivalent(td, s, back, stderr) == XEQ_SUCCESS);

	ASN_STRUCT_FREE(*td, s);
	ASN_STRUCT_FREE(*td, back);
}

int main() {
	/* -0.25 as binary32 is be 80 00 00; 1.5 is 3f c0 00 00 */
	static const uint8_t fl[] = {0xbe, 0x80, 0x00, 0x00};
	static const uint8_t n[] = {0xff, 0xbe, 0x80, 0x00, 0x00};
	static const uint8_t o[] = {0x80, 0xff, 0xbe, 0x80, 0x00, 0x00};
	static const uint8_t c[] = {0x81, 0xbe, 0x80, 0x00, 0x00};
	static const uint8_t l[] = {0x01, 0x02, 0xbe, 0x80, 0x00, 0x00,
				    0x3f, 0xc0, 0x00, 0x00};
	/* a REAL_t member: the length-prefixed X.690 contents. The XER text
	 * -0.25 is a base 10 value (X.680 21.8), the NR3 form "-25.E-2"
	 * (X.690 8.5.8, 11.3.2) */
	static const uint8_t m2[] = {0xff, 0x08, 0x03, 0x2d, 0x32, 0x35,
				     0x2e, 0x45, 0x2d, 0x32};

	check(&asn_DEF_Fl, "<Fl>-0.25</Fl>", fl, sizeof(fl));
	check(&asn_DEF_N, "<N><a><true/></a><f>-0.25</f></N>", n, sizeof(n));
	check(&asn_DEF_M, "<M><a><true/></a><r>-0.25</r></M>", n, sizeof(n));
	check(&asn_DEF_O, "<O><a><true/></a><r>-0.25</r></O>", o, sizeof(o));
	check(&asn_DEF_C, "<C><r>-0.25</r></C>", c, sizeof(c));
	check(&asn_DEF_L, "<L><REAL>-0.25</REAL><REAL>1.5</REAL></L>",
		l, sizeof(l));
	check(&asn_DEF_LF, "<LF><Fl>-0.25</Fl><Fl>1.5</Fl></LF>",
		l, sizeof(l));
	check(&asn_DEF_M2, "<M2><a><true/></a><r>-0.25</r></M2>",
		m2, sizeof(m2));
	return 0;
}
