#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <PEnum.h>
#include <PInt.h>
#include <PBool.h>
#include <POid.h>
#include <PStr.h>
#include <PSet.h>
#include <POuter.h>
#include <PPath.h>
#include <POpt.h>

static void
roundtrip(const char *name, const asn_TYPE_descriptor_t *td, const void *src) {
	static const enum asn_transfer_syntax codecs[] = {
		ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER,
		ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
	};
	size_t i;
	assert(asn_check_constraints(td, src, NULL, NULL) == 0);
	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(NULL, codecs[i], td, src);
		void *dec = NULL;
		asn_dec_rval_t dr;
		if(er.result.encoded < 0 || !er.buffer) {
			fprintf(stderr, "%s codec %zu encode failed\n", name, i);
			abort();
		}
		dr = asn_decode(NULL, codecs[i], td, &dec, er.buffer,
				(size_t)er.result.encoded);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s codec %zu decode code=%d\n", name, i, dr.code);
			abort();
		}
		assert(asn_check_constraints(td, dec, NULL, NULL) == 0);
		ASN_STRUCT_FREE(*td, dec);
		free(er.buffer);
	}
}

int
main(void) {
	/* ENUMERATED DEFAULT q -> BOOLEAN, omitted in DER (30 05 a1 03 01 01 ff) */
	{
		PEnum_t s;
		Color_t id_q = Color_q, id_p = Color_p;
		unsigned char buf[32];
		asn_enc_rval_t er;
		void *dec = NULL;
		asn_dec_rval_t dr;
		static const unsigned char exp_der[] = {
			0x30, 0x05, 0xa1, 0x03, 0x01, 0x01, 0xff
		};
		memset(&s, 0, sizeof(s));
		s.val.present = PEnum__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		er = der_encode_to_buffer(&asn_DEF_PEnum, &s, buf, sizeof(buf));
		assert(er.encoded == (ssize_t)sizeof(exp_der));
		assert(memcmp(buf, exp_der, sizeof(exp_der)) == 0);
		dr = ber_decode(NULL, &asn_DEF_PEnum, &dec, buf, (size_t)er.encoded);
		assert(dr.code == RC_OK && dr.consumed == sizeof(exp_der));
		assert(asn_check_constraints(&asn_DEF_PEnum, dec, NULL, NULL) == 0);
		ASN_STRUCT_FREE(asn_DEF_PEnum, dec);

		roundtrip("PEnum-null", &asn_DEF_PEnum, &s);
		s.id = &id_q;
		roundtrip("PEnum-dflt", &asn_DEF_PEnum, &s);
		s.id = &id_p;
		s.val.present = PEnum__val_PR_INTEGER;
		s.val.choice.INTEGER = 42;
		roundtrip("PEnum-other", &asn_DEF_PEnum, &s);
	}
	/* INTEGER DEFAULT 2 */
	{
		PInt_t s;
		asn_int_t id_2 = 2, id_1 = 1;
		memset(&s, 0, sizeof(s));
		s.val.present = PInt__val_PR_INTEGER;
		s.val.choice.INTEGER = 99;
		roundtrip("PInt-null", &asn_DEF_PInt, &s);
		s.id = &id_2;
		roundtrip("PInt-dflt", &asn_DEF_PInt, &s);
		s.id = &id_1;
		s.val.present = PInt__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		roundtrip("PInt-other", &asn_DEF_PInt, &s);
	}
	/* BOOLEAN DEFAULT TRUE */
	{
		PBool_t s;
		memset(&s, 0, sizeof(s));
		s.val.present = PBool__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		roundtrip("PBool-null", &asn_DEF_PBool, &s);
	}
	/* OBJECT IDENTIFIER DEFAULT { 1 2 3 } */
	{
		POid_t s;
		memset(&s, 0, sizeof(s));
		s.val.present = POid__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		roundtrip("POid-null", &asn_DEF_POid, &s);
	}
	/* IA5String DEFAULT "a" */
	{
		PStr_t s;
		memset(&s, 0, sizeof(s));
		s.val.present = PStr__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		roundtrip("PStr-null", &asn_DEF_PStr, &s);
	}
	/* SET DEFAULT q (both omitted and val-before-key) */
	{
		PSet_t s;
		static const unsigned char rev_ber[] = {
			0x31, 0x08, 0xa1, 0x03, 0x02, 0x01, 0x2a, 0x80, 0x01, 0x00
		};
		void *dec = NULL;
		asn_dec_rval_t dr;
		memset(&s, 0, sizeof(s));
		s.val.present = PSet__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		roundtrip("PSet-null", &asn_DEF_PSet, &s);
		dr = ber_decode(NULL, &asn_DEF_PSet, &dec, rev_ber, sizeof(rev_ber));
		assert(dr.code == RC_OK && dr.consumed == sizeof(rev_ber));
		assert(asn_check_constraints(&asn_DEF_PSet, dec, NULL, NULL) == 0);
		ASN_STRUCT_FREE(asn_DEF_PSet, dec);
	}
	/* Outer SEQUENCE (@..id) */
	{
		POuter_t s;
		memset(&s, 0, sizeof(s));
		s.inner.val.present = POuter__inner__val_PR_BOOLEAN;
		s.inner.val.choice.BOOLEAN = 1;
		s.inner._asn_outer = &s;
		roundtrip("POuter-null", &asn_DEF_POuter, &s);
	}
	/* Path (@a.id) */
	{
		PPath_t s;
		memset(&s, 0, sizeof(s));
		s.val.present = PPath__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		roundtrip("PPath-null", &asn_DEF_PPath, &s);
	}
	/* OPTIONAL missing key stays id_absent (X.682 10.18) */
	{
		POpt_t s;
		memset(&s, 0, sizeof(s));
		s.val.present = POpt__val_PR_BOOLEAN;
		s.val.choice.BOOLEAN = 1;
		assert(asn_check_constraints(&asn_DEF_POpt, &s, NULL, NULL) != 0);
	}
	return 0;
}
