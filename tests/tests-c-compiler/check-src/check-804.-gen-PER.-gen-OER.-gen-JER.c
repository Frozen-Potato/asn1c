#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Visible.h>
#include <Ref.h>
#include <Narrow.h>
#include <Ext.h>
#include <ExtAdd.h>
#include <Serial.h>
#include <SerialExt.h>
#include <Union.h>
#include <UnionSame.h>
#include <Inter.h>
#include <Exc.h>
#include <AllExc.h>
#include <Inc.h>
#include <IncPlain.h>
#include <Plain.h>
#include <Dated.h>
#include <DateS.h>
#include <Any.h>
#include <Rec.h>
#include <Chs.h>
#include <Lst.h>
#include <WrapV.h>
#include <WrapA.h>

/* Which settings select the encoding of a TIME subtype. The bytes come from helper types
 * (asn1tools) written from X.691 32 and X.696 29, see the round report. */

static size_t
unhex(const char *h, unsigned char *out) {
	size_t n = 0;
	for(; h[0] && h[1]; h += 2, n++) {
		unsigned int v;
		assert(sscanf(h, "%2x", &v) == 1);
		out[n] = (unsigned char)v;
	}
	return n;
}

static const enum asn_transfer_syntax syns[3] = {ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER};
static const char *const names[3] = {"UPER", "APER", "OER"};

static void
check(const char *what, const asn_TYPE_descriptor_t *td, void *ptr, const char *const want[3]) {
	int k;
	for(k = 0; k < 3; k++) {
		unsigned char buf[512], enc[512];
		size_t size = unhex(want[k], buf);
		asn_enc_rval_t er = asn_encode_to_buffer(0, syns[k], td, ptr, enc, sizeof(enc));
		void *back = 0;
		asn_dec_rval_t dr;
		if(er.encoded < 0 || (size_t)er.encoded != size || memcmp(enc, buf, size)) {
			fprintf(stderr, "%s %s: encoded %ld bytes, not the expected %s\n", what, names[k], (long)er.encoded, want[k]);
			abort();
		}
		dr = asn_decode(0, syns[k], td, &back, buf, size);
		if(dr.code != RC_OK) { fprintf(stderr, "%s %s: decode failed\n", what, names[k]); abort(); }
		assert(asn_check_constraints(td, back, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
}

static void
set(OCTET_STRING_t *s, const char *t) { assert(OCTET_STRING_fromString(s, t) == 0); }

int
main(void) {
	{ Visible_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Visible", &asn_DEF_Visible, &v, w); ASN_STRUCT_RESET(asn_DEF_Visible, &v); }
	{ Ref_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Ref", &asn_DEF_Ref, &v, w); ASN_STRUCT_RESET(asn_DEF_Ref, &v); }
	{ Narrow_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Narrow", &asn_DEF_Narrow, &v, w); ASN_STRUCT_RESET(asn_DEF_Narrow, &v); }
	{ Ext_t v; const char *w[3] = {"1aec3580", "1aec3580", "0a313938352d30342d3132"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Ext", &asn_DEF_Ext, &v, w); ASN_STRUCT_RESET(asn_DEF_Ext, &v); }
	{ ExtAdd_t v; const char *w[3] = {"1aec3580", "1aec3580", "0a313938352d30342d3132"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("ExtAdd", &asn_DEF_ExtAdd, &v, w); ASN_STRUCT_RESET(asn_DEF_ExtAdd, &v); }
	{ Serial_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Serial", &asn_DEF_Serial, &v, w); ASN_STRUCT_RESET(asn_DEF_Serial, &v); }
	{ SerialExt_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("SerialExt", &asn_DEF_SerialExt, &v, w); ASN_STRUCT_RESET(asn_DEF_SerialExt, &v); }
	{ Union_t v; const char *w[3] = {"1aec3580", "1aec3580", "0a313938352d30342d3132"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Union", &asn_DEF_Union, &v, w); ASN_STRUCT_RESET(asn_DEF_Union, &v); }
	{ UnionSame_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("UnionSame", &asn_DEF_UnionSame, &v, w); ASN_STRUCT_RESET(asn_DEF_UnionSame, &v); }
	{ Inter_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Inter", &asn_DEF_Inter, &v, w); ASN_STRUCT_RESET(asn_DEF_Inter, &v); }
	{ Exc_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Exc", &asn_DEF_Exc, &v, w); ASN_STRUCT_RESET(asn_DEF_Exc, &v); }
	{ AllExc_t v; const char *w[3] = {"1aec3580", "1aec3580", "0a313938352d30342d3132"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("AllExc", &asn_DEF_AllExc, &v, w); ASN_STRUCT_RESET(asn_DEF_AllExc, &v); }
	{ Inc_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Inc", &asn_DEF_Inc, &v, w); ASN_STRUCT_RESET(asn_DEF_Inc, &v); }
	{ IncPlain_t v; const char *w[3] = {"1aec3580", "1aec3580", "0a313938352d30342d3132"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("IncPlain", &asn_DEF_IncPlain, &v, w); ASN_STRUCT_RESET(asn_DEF_IncPlain, &v); }
	{ Plain_t v; const char *w[3] = {"1aec3580", "1aec3580", "0a313938352d30342d3132"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Plain", &asn_DEF_Plain, &v, w); ASN_STRUCT_RESET(asn_DEF_Plain, &v); }
	{ Dated_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("Dated", &asn_DEF_Dated, &v, w); ASN_STRUCT_RESET(asn_DEF_Dated, &v); }
	{ DateS_t v; const char *w[3] = {"bb0d60", "80ec3580", "0207c1040c"}; memset(&v, 0, sizeof(v)); set(&v, "1985-04-12"); check("DateS", &asn_DEF_DateS, &v, w); ASN_STRUCT_RESET(asn_DEF_DateS, &v); }
	{ Rec_t v; const char *w[3] = {"bb0d62802ec358d761ac614000", "80ec358a0080ec358d00ec358c2800", "0207c1040c0207da01010207c1040c0a313938352d30342d31320a323031302d30312d3031"}; memset(&v, 0, sizeof(v)); set(&v.d, "1985-04-12"); set(&v.e, "2010-01-01"); set(&v.m, "1985-04-12"); set(&v.a, "1985-04-12"); set(&v.f, "2010-01-01"); check("Rec", &asn_DEF_Rec, &v, w); ASN_STRUCT_RESET(asn_DEF_Rec, &v); }
	{ Chs_t v; const char *w[3] = {"2ec358", "20ec3580", "800207c1040c"}; memset(&v, 0, sizeof(v)); v.present = Chs_PR_a; set(&v.choice.a, "1985-04-12"); check("Chs a", &asn_DEF_Chs, &v, w); ASN_STRUCT_RESET(asn_DEF_Chs, &v); }
	{ Chs_t v; const char *w[3] = {"46bb0d60", "4680ec3580", "810a313938352d30342d3132"}; memset(&v, 0, sizeof(v)); v.present = Chs_PR_b; set(&v.choice.b, "1985-04-12"); check("Chs b", &asn_DEF_Chs, &v, w); ASN_STRUCT_RESET(asn_DEF_Chs, &v); }
	{ Chs_t v; const char *w[3] = {"86bb0d60", "8680ec3580", "820a313938352d30342d3132"}; memset(&v, 0, sizeof(v)); v.present = Chs_PR_c; set(&v.choice.c, "1985-04-12"); check("Chs c", &asn_DEF_Chs, &v, w); ASN_STRUCT_RESET(asn_DEF_Chs, &v); }
	{ Lst_t v; const char *w[3] = {"02bb0d628000", "0280ec358a00", "01020207c1040c0207da0101"}; OCTET_STRING_t *a = calloc(1, sizeof(*a)), *b = calloc(1, sizeof(*b)); memset(&v, 0, sizeof(v)); set(a, "1985-04-12"); set(b, "2010-01-01"); ASN_SEQUENCE_ADD(&v.list, a); ASN_SEQUENCE_ADD(&v.list, b); check("Lst", &asn_DEF_Lst, &v, w); ASN_STRUCT_RESET(asn_DEF_Lst, &v); }
	{ WrapV_t v; const char *w[3] = {"bb0d628000", "80ec358a00", "0207c1040c0207da0101"}; memset(&v, 0, sizeof(v)); set(&v.v, "1985-04-12"); set(&v.w, "2010-01-01"); check("WrapV", &asn_DEF_WrapV, &v, w); ASN_STRUCT_RESET(asn_DEF_WrapV, &v); }
	{ WrapA_t v; const char *w[3] = {"1aec358a00", "1aec358a00", "0a313938352d30342d31320207da0101"}; memset(&v, 0, sizeof(v)); set(&v.v, "1985-04-12"); set(&v.w, "2010-01-01"); check("WrapA", &asn_DEF_WrapA, &v, w); ASN_STRUCT_RESET(asn_DEF_WrapA, &v); }
	printf("PASS\n");
	return 0;
}
