/*
 * A number given for a REAL type that is constrained to base 2 is the base 2
 * value (X.680 21.8), also where it is used through a value reference or as
 * the actual of a dummy value; the same number written elsewhere is the base
 * 10 value (KNOWN-ISSUES rows 590 and 593).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <ByRef.h>
#include <ByRefRef.h>
#include <ByDummy.h>
#include <Lit.h>
#include <Dflt.h>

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
		ByRef_t *p = DEC(asn_DEF_ByRef, ATS_DER, "\x09\x03\x80\xff\x09");
		assert(p && check(&asn_DEF_ByRef, p));
		ENC(asn_DEF_ByRef, p, ATS_DER, "\x09\x03\x80\xff\x09");
		ASN_STRUCT_FREE(asn_DEF_ByRef, p);
	}
	{
		ByRefRef_t *p = DEC(asn_DEF_ByRefRef, ATS_DER,
			"\x09\x03\x80\xfe\x05");
		assert(p && check(&asn_DEF_ByRefRef, p));
		ASN_STRUCT_FREE(asn_DEF_ByRefRef, p);
	}
	{
		ByDummy_t *p = DEC(asn_DEF_ByDummy, ATS_DER,
			"\x09\x03\x80\xff\x09");
		assert(p && check(&asn_DEF_ByDummy, p));
		ASN_STRUCT_FREE(asn_DEF_ByDummy, p);
	}
	{	/* row 593: yv and zv do not make this a base 2 value */
		Lit_t *p = dec_text(&asn_DEF_Lit, ATS_BASIC_XER, "<Lit>1.25</Lit>");
		assert(p && check(&asn_DEF_Lit, p));
		ENC(asn_DEF_Lit, p, ATS_DER, "\x09\x08\x03" "125.E-2");
		ASN_STRUCT_FREE(asn_DEF_Lit, p);
	}
	{
		Dflt_t *p = DEC(asn_DEF_Dflt, ATS_DER, "\x30\x00");
		assert(p && p->m && check(&asn_DEF_Dflt, p));
		ENC(asn_DEF_Dflt, p, ATS_DER, "\x30\x00");
		ASN_STRUCT_FREE(asn_DEF_Dflt, p);
	}
	{	/* the base 10 value 4.5 is not xv */
		ByRef_t *p = DEC(asn_DEF_ByRef, ATS_DER, "\x09\x07\x03" "45.E-1");
		assert(p && !check(&asn_DEF_ByRef, p));
		ASN_STRUCT_FREE(asn_DEF_ByRef, p);
	}
	return 0;
}
