#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>
#include <F.h>
#include <G.h>
#include <H.h>
#include <I.h>
#include <J.h>
#include <K.h>
#include <L.h>
#include <M.h>
#include <T.h>

/*
 * The value given as XER is the DEFAULT of the first member: DER and UPER
 * omit it (X.690 11.5, X.691 19.5). A SEQUENCE of one member with a
 * DEFAULT has a preamble of one bit in UPER.
 */
static void
check(asn_TYPE_descriptor_t *td, const char *xer, int omitted) {
	void *st = 0;
	uint8_t buf[128];
	asn_dec_rval_t dr;
	asn_enc_rval_t er;

	fprintf(stderr, "%s %s\n", td->name, xer);
	dr = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
	assert(dr.code == RC_OK);
	er = der_encode_to_buffer(td, st, buf, sizeof(buf));
	assert(er.encoded >= 2);
	assert(buf[0] == 0x30);
	assert((er.encoded == 2) == (omitted != 0));
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, st, buf,
	                          sizeof(buf));
	assert(er.encoded >= 1);
	assert((er.encoded == 1) == (omitted != 0));
	ASN_STRUCT_FREE(*td, st);
}

static void
check_ia5(asn_TYPE_descriptor_t *td, const char *xer, int valid) {
	void *st = 0;
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	asn_dec_rval_t dr;

	fprintf(stderr, "%s %s\n", td->name, xer);
	dr = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
	assert(dr.code == RC_OK);
	assert((asn_check_constraints(td, st, errbuf, &errlen) == 0) == (valid != 0));
	ASN_STRUCT_FREE(*td, st);
}

int
main(int ac, char **av) {
	(void)ac;	/* Unused argument */
	(void)av;	/* Unused argument */

	/* The DEFAULT is "ab" in A to E, I, J and L: only the text counts */
	check(&asn_DEF_A, "<A><a>ab</a></A>", 1);
	check(&asn_DEF_A, "<A><a>ac</a></A>", 0);
	check(&asn_DEF_B, "<B><a>ab</a></B>", 1);
	check(&asn_DEF_B, "<B><a>ba</a></B>", 0);
	check(&asn_DEF_C, "<C><a>ab</a></C>", 1);
	check(&asn_DEF_D, "<D><a>ab</a></D>", 1);
	check(&asn_DEF_E, "<E><a>ab</a></E>", 1);
	check(&asn_DEF_I, "<I><a>ab</a></I>", 1);
	check(&asn_DEF_J, "<J><a>ab</a></J>", 1);
	check(&asn_DEF_L, "<L><a>ab</a></L>", 1);
	check(&asn_DEF_L, "<L><a>ba</a></L>", 0);
	/* "a", NO-BREAK SPACE, "b" with no end of line next to it is kept (G) */
	check(&asn_DEF_F, "<F><a>ab</a></F>", 1);
	check(&asn_DEF_F, "<F><a>ba</a></F>", 0);
	check(&asn_DEF_G, "<G><a>a\xc2\xa0" "b</a></G>", 1);
	check(&asn_DEF_G, "<G><a>abc</a></G>", 0);
	/* A pair of quotes is one quote, the empty lines vanish (H) */
	check(&asn_DEF_H, "<H><a>a&quot;b</a></H>", 1);
	check(&asn_DEF_H, "<H><a>a\nb</a></H>", 0);
	check(&asn_DEF_K, "<K><a>\xc3\xa9\xc3\xa9</a></K>", 1);
	check(&asn_DEF_M, "<M><a>ba</a><b>ab</b><c>ab</c></M>", 1);
	check(&asn_DEF_M, "<M><a>ab</a><b>ab</b><c>ab</c></M>", 0);
	check(&asn_DEF_M, "<M><a>ba</a><b>ab</b><c>ba</c></M>", 0);

	/* FROM("a<end of line> b"): the alphabet is a and b */
	check_ia5(&asn_DEF_T, "<T>ba</T>", 1);
	check_ia5(&asn_DEF_T, "<T>a b</T>", 0);
	check_ia5(&asn_DEF_T, "<T>a\nb</T>", 0);

	return 0;
}
