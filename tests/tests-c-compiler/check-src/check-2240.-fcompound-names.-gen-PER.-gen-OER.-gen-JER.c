#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <U.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <H1.h>
#include <H2.h>
#include <H3.h>

/* v encodes to want */
static void
encodes(const asn_TYPE_descriptor_t *td, const void *v,
        enum asn_transfer_syntax syntax, const uint8_t *want, size_t len) {
	uint8_t buf[64];
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, v, buf, sizeof(buf));
	if(er.encoded != (ssize_t)len || memcmp(buf, want, len)) {
		size_t i;
		fprintf(stderr, "%s syntax %d: %zd:", td->name, (int)syntax, er.encoded);
		for(i = 0; er.encoded > 0 && i < (size_t)er.encoded; i++)
			fprintf(stderr, " %02X", buf[i]);
		fprintf(stderr, "\n");
		assert(!"encoding");
	}
}

#define	UPER	ATS_UNALIGNED_BASIC_PER
#define	OER	ATS_BASIC_OER
#define	O(...)	(const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__})

int
main(void) {
	{
		T1_t v;
		memset(&v, 0, sizeof(v));
		v.a = 60;
		encodes(&asn_DEF_T1, &v, UPER, O(0x74));
		encodes(&asn_DEF_T1, &v, OER, O(0x3C));
	}
	{
		T2_t v;
		memset(&v, 0, sizeof(v));
		v.a = 60;
		encodes(&asn_DEF_T2, &v, UPER, O(0x6E));
		encodes(&asn_DEF_T2, &v, OER, O(0x3C));
	}
	{
		T3_t v;
		C_t nine = 9;
		memset(&v, 0, sizeof(v));
		v.a = 60;	/* a is (2..100) */
		encodes(&asn_DEF_T3, &v, UPER, O(0x3A));
		encodes(&asn_DEF_T3, &v, OER, O(0x00, 0x3C));
		v.b = &nine;
		encodes(&asn_DEF_T3, &v, UPER, O(0xBA, 0x01, 0x09));
		encodes(&asn_DEF_T3, &v, OER, O(0x80, 0x3C, 0x01, 0x09));
	}
	{
		T4_t v;
		C_t a = 5;	/* DEFAULT green */
		memset(&v, 0, sizeof(v));
		v.a = &a;
		encodes(&asn_DEF_T4, &v, UPER, O(0x00));
		encodes(&asn_DEF_T4, &v, OER, O(0x00));
		a = 7;
		encodes(&asn_DEF_T4, &v, UPER, O(0x80, 0x83, 0x80));
		encodes(&asn_DEF_T4, &v, OER, O(0x80, 0x01, 0x07));
	}
	{
		T5_t v;
		memset(&v, 0, sizeof(v));
		v.a = 60;
		encodes(&asn_DEF_T5, &v, UPER, O(0x74));
		encodes(&asn_DEF_T5, &v, OER, O(0x3C));
	}
	{
		T6_t v;
		memset(&v, 0, sizeof(v));
		v.a = 60;
		encodes(&asn_DEF_T6, &v, UPER, O(0x74));
		encodes(&asn_DEF_T6, &v, OER, O(0x3C));
	}
	{
		T7_t v;
		memset(&v, 0, sizeof(v));
		v.s.a = 60;
		encodes(&asn_DEF_T7, &v, UPER, O(0x74));
		encodes(&asn_DEF_T7, &v, OER, O(0x3C));
	}
	/* red(7) of the governor which gets the name: (7..100) */
	{
		T8_t v;
		memset(&v, 0, sizeof(v));
		v.s.a = 60;
		encodes(&asn_DEF_T8, &v, UPER, O(0x6A));
		encodes(&asn_DEF_T8, &v, OER, O(0x3C));
	}
	/* the value 50 handed on: (50..100) */
	{
		H1_t v;
		memset(&v, 0, sizeof(v));
		v.s.a = 60;
		encodes(&asn_DEF_H1, &v, UPER, O(0x28));
		encodes(&asn_DEF_H1, &v, OER, O(0x3C));
	}
	{
		H2_t v;
		memset(&v, 0, sizeof(v));
		v.s.a = 60;
		encodes(&asn_DEF_H2, &v, UPER, O(0x6A));
		encodes(&asn_DEF_H2, &v, OER, O(0x3C));
	}
	{
		H2_t v;
		memset(&v, 0, sizeof(v));
		v.s.a = 7;
		encodes(&asn_DEF_H2, &v, UPER, O(0x00));
		encodes(&asn_DEF_H2, &v, OER, O(0x07));
	}
	{
		H3_t v;
		memset(&v, 0, sizeof(v));
		v.s.a = 60;
		encodes(&asn_DEF_H3, &v, UPER, O(0x28));
		encodes(&asn_DEF_H3, &v, OER, O(0x3C));
	}

	/* id 2 is the row of BOOLEAN */
	{
		U_t v;
		void *d = 0;
		uint8_t uper[] = { 0x01, 0x02, 0x01, 0x80 };
		asn_dec_rval_t rv;
		memset(&v, 0, sizeof(v));
		v.id = 2;
		v.v.present = U__v_PR_BOOLEAN;
		v.v.choice.BOOLEAN = 1;
		encodes(&asn_DEF_U, &v, UPER, O(0x01, 0x02, 0x01, 0x80));
		encodes(&asn_DEF_U, &v, OER, O(0x01, 0x02, 0x01, 0xFF));
		rv = asn_decode(0, UPER, &asn_DEF_U, &d, uper, sizeof(uper));
		assert(rv.code == RC_OK);
		assert(((U_t *)d)->v.present == U__v_PR_BOOLEAN);
		ASN_STRUCT_FREE(asn_DEF_U, d);
	}

	return 0;
}
