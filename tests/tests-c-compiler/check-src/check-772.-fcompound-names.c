#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <N.h>
#include <H.h>

/* The value given as XER is the DEFAULT of the only member: DER omits it */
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
	ASN_STRUCT_FREE(*td, st);
}

int
main(int ac, char **av) {
	(void)ac;	/* Unused argument */
	(void)av;	/* Unused argument */

	check(&asn_DEF_A, "<A><a><x>abx</x></a></A>", 1);
	check(&asn_DEF_A, "<A><a><x>ab</x></a></A>", 0);
	check(&asn_DEF_B, "<B><a><i>aAs</i><t><x>sy</x></t></a></B>", 1);
	check(&asn_DEF_B, "<B><a><i>aAs</i><t><x>s</x></t></a></B>", 0);
	check(&asn_DEF_C, "<C><a><UTF8String>cA</UTF8String>"
		"<UTF8String>d</UTF8String></a></C>", 1);
	check(&asn_DEF_C, "<C><a><UTF8String>c</UTF8String></a></C>", 0);
	check(&asn_DEF_D, "<D><a><c>pq</c></a></D>", 1);
	check(&asn_DEF_D, "<D><a><c>p</c></a></D>", 0);
	check(&asn_DEF_N, "<N><a><NumericString>12</NumericString></a></N>", 1);
	check(&asn_DEF_H, "<H><a><x>gh-gh</x></a></H>", 1);
	check(&asn_DEF_H, "<H><a><x>p-p</x></a></H>", 0);

	return 0;
}
