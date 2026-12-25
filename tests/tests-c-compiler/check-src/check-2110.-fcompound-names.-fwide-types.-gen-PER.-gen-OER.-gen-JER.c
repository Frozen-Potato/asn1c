/*
 * A REAL member which its own constraint makes a type of base 2 values: XER
 * reads its realnumber as the base 2 value (X.680 21.8, KNOWN-ISSUES row 605),
 * as the DEFAULT of such a member is (row 604, X.680 25.12, X.690 11.5).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Ref.h>
#include <Own.h>
#include <Named.h>
#include <List.h>
#include <Pick.h>
#include <Tagged.h>
#include <Def.h>
#include <Both.h>

/* the contents octets of 1.25, 1.5, 4.5 and 5 in base 2 (X.690 8.5.7) and in
 * base 10 (8.5.8, 11.3.2) */
static void *
dec(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
    const void *data, size_t len) {
	void *p = 0;
	asn_dec_rval_t rv = asn_decode(0, ats, td, &p, data, len);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, p);
		return 0;
	}
	return p;
}

static int
check(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[256];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el) == 0;
}

/* The encoding of p is exactly these octets (or this text) */
static void
enc_is(const asn_TYPE_descriptor_t *td, const void *p,
       enum asn_transfer_syntax ats, const void *want, size_t len) {
	char out[1024];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, out, sizeof(out));
	if(er.encoded < 0 || (size_t)er.encoded != len
	   || memcmp(out, want, len)) {
		fprintf(stderr, "%s, syntax %d: %zd octets, not the expected %zu\n",
			td->name, (int)ats, er.encoded, len);
		assert(!"encoding");
	}
}
#define	ENC(td, p, ats, lit)	enc_is(&td, p, ats, lit, sizeof(lit) - 1)

static void *
dec_text(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
         const char *text) {
	return dec(td, ats, text, strlen(text));
}
#define	DEC(td, ats, lit)	dec(&td, ats, lit, sizeof(lit) - 1)

int
main(void) {
	{
		Ref_t *p = dec_text(&asn_DEF_Ref, ATS_BASIC_XER, "<Ref><m>1.5</m></Ref>");
		assert(p && check(&asn_DEF_Ref, p));
		ENC(asn_DEF_Ref, p, ATS_DER, "\x30\x05\x80\x03\x80\xff\x03");
		ENC(asn_DEF_Ref, p, ATS_UNALIGNED_BASIC_PER, "\x03\x80\xff\x03");
		ENC(asn_DEF_Ref, p, ATS_CANONICAL_OER, "\x03\x80\xff\x03");
		ASN_STRUCT_FREE(asn_DEF_Ref, p);
	}
	{
		Own_t *p = dec_text(&asn_DEF_Own, ATS_BASIC_XER, "<Own><m>1.5</m></Own>");
		assert(p && check(&asn_DEF_Own, p));
		ENC(asn_DEF_Own, p, ATS_DER, "\x30\x05\x80\x03\x80\xff\x03");
		ENC(asn_DEF_Own, p, ATS_UNALIGNED_BASIC_PER, "\x03\x80\xff\x03");
		ENC(asn_DEF_Own, p, ATS_CANONICAL_OER, "\x03\x80\xff\x03");
		ASN_STRUCT_FREE(asn_DEF_Own, p);
	}
	{
		Named_t *p = dec_text(&asn_DEF_Named, ATS_BASIC_XER, "<Named><m>1.5</m></Named>");
		assert(p && check(&asn_DEF_Named, p));
		ENC(asn_DEF_Named, p, ATS_DER, "\x30\x05\x80\x03\x80\xff\x03");
		ENC(asn_DEF_Named, p, ATS_UNALIGNED_BASIC_PER, "\x03\x80\xff\x03");
		ENC(asn_DEF_Named, p, ATS_CANONICAL_OER, "\x03\x80\xff\x03");
		ASN_STRUCT_FREE(asn_DEF_Named, p);
	}
	{
		List_t *p = dec_text(&asn_DEF_List, ATS_BASIC_XER, "<List><Pl>1.5</Pl></List>");
		assert(p && check(&asn_DEF_List, p));
		ENC(asn_DEF_List, p, ATS_DER, "\x30\x05\x09\x03\x80\xff\x03");
		ASN_STRUCT_FREE(asn_DEF_List, p);
	}
	{
		Pick_t *p = dec_text(&asn_DEF_Pick, ATS_BASIC_XER, "<Pick><m>1.5</m></Pick>");
		assert(p && check(&asn_DEF_Pick, p));
		ENC(asn_DEF_Pick, p, ATS_DER, "\x80\x03\x80\xff\x03");
		ASN_STRUCT_FREE(asn_DEF_Pick, p);
	}
	{
		Tagged_t *p = dec_text(&asn_DEF_Tagged, ATS_BASIC_XER, "<Tagged><m>1.5</m></Tagged>");
		assert(p && check(&asn_DEF_Tagged, p));
		ENC(asn_DEF_Tagged, p, ATS_DER, "\x30\x07\xa7\x05\x09\x03\x80\xff\x03");
		ASN_STRUCT_FREE(asn_DEF_Tagged, p);
	}
	{	/* an absent member is the base 2 value, which is not written */
		Def_t *p = DEC(asn_DEF_Def, ATS_DER, "\x30\x00");
		assert(p && p->m && check(&asn_DEF_Def, p));
		ENC(asn_DEF_Def, p, ATS_DER, "\x30\x00");
		ASN_STRUCT_FREE(asn_DEF_Def, p);
		p = dec_text(&asn_DEF_Def, ATS_BASIC_XER, "<Def><m>1.5</m></Def>");
		assert(p);
		ENC(asn_DEF_Def, p, ATS_DER, "\x30\x00");
		ASN_STRUCT_FREE(asn_DEF_Def, p);
	}
	{	/* a type that is not constrained reads the base 10 value */
		Both_t *p = dec_text(&asn_DEF_Both, ATS_BASIC_XER,
			"<Both><m>1.5</m></Both>");
		assert(p);
		ENC(asn_DEF_Both, p, ATS_DER,
			"\x30\x09\x80\x07\x03" "15.E-1");
		ASN_STRUCT_FREE(asn_DEF_Both, p);
	}
	return 0;
}
