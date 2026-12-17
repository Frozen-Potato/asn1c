#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <H1.h>
#include <H2.h>
#include <H3.h>
#include <H4.h>
#include <H5.h>
#include <H6.h>
#include <H7.h>

/* The value given as XER encodes as `der`: DEFAULT members are omitted */
static void
check(asn_TYPE_descriptor_t *td, const char *xer, const uint8_t *der,
      size_t der_size) {
	void *st = 0;
	uint8_t buf[256];
	asn_dec_rval_t dr;
	asn_enc_rval_t er;

	fprintf(stderr, "%s %s\n", td->name, xer);
	dr = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
	assert(dr.code == RC_OK);
	er = der_encode_to_buffer(td, st, buf, sizeof(buf));
	assert(er.encoded >= 0);
	assert((size_t)er.encoded == der_size);
	assert(memcmp(buf, der, der_size) == 0);
	ASN_STRUCT_FREE(*td, st);
}

/* A SEQUENCE with nothing but its omitted DEFAULT members */
#define OMITTED(T, xer) do {						\
		static const uint8_t v_[] = { 0x30, 0 };		\
		check(&asn_DEF_##T, xer, v_, sizeof(v_));		\
	} while(0)

int
main(int ac, char **av) {
	(void)ac;	/* Unused argument */
	(void)av;	/* Unused argument */

	OMITTED(H1, "<H1><a><x>ab</x></a></H1>");
	{	/* the module's value of the same name is not the default */
		static const uint8_t v_[] = { 0x30, 7, 0xa0, 5,
			0x80, 3, 'z', 'z', 'z' };
		check(&asn_DEF_H1, "<H1><a><x>zzz</x></a></H1>", v_, sizeof(v_));
	}
	OMITTED(H2, "<H2><a><x>cd</x></a></H2>");
	{	/* two instances have their own values */
		static const uint8_t v_[] = { 0x30, 6, 0xa0, 4,
			0x80, 2, 'a', 'b' };
		check(&asn_DEF_H2, "<H2><a><x>ab</x></a></H2>", v_, sizeof(v_));
	}
	OMITTED(H3, "<H3><a><x>qq</x></a></H3>");
	OMITTED(H4, "<H4>"
		"<a><UTF8String>ab</UTF8String><UTF8String>k</UTF8String>"
		"<UTF8String>ab</UTF8String></a>"
		"<b><c>ab</c></b>"
		"<d><t><x>ab</x><p><true/></p></t><u><T><x>ab</x></T></u></d>"
		"</H4>");
	OMITTED(H5, "<H5><a><i>5</i><e><green/></e><o>1.2.3</o>"
		"<o2>1.3.5</o2></a><l><d>5</d></l></H5>");
	{	/* m is no DEFAULT member; its own a is */
		static const uint8_t v_[] = { 0x30, 2, 0xa0, 0 };
		check(&asn_DEF_H6, "<H6><m><a><x>ef</x></a></m></H6>", v_, sizeof(v_));
	}
	OMITTED(H7, "<H7><a><x>gh</x></a></H7>");

	return 0;
}
