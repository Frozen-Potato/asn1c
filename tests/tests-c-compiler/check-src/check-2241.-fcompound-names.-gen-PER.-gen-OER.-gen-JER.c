#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <W.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>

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
		memset(&v, 0, sizeof(v));
		v.a = 60;
		encodes(&asn_DEF_T3, &v, UPER, O(0x74));
		encodes(&asn_DEF_T3, &v, OER, O(0x3C));
	}
	/* no NamedNumberList, and a value handed on: the value, (50..100) */
	{
		T4_t v;
		memset(&v, 0, sizeof(v));
		v.a = 60;
		encodes(&asn_DEF_T4, &v, UPER, O(0x28));
		encodes(&asn_DEF_T4, &v, OER, O(0x3C));
	}
	{
		T5_t v;
		memset(&v, 0, sizeof(v));
		v.s.a = 60;
		encodes(&asn_DEF_T5, &v, UPER, O(0x28));
		encodes(&asn_DEF_T5, &v, OER, O(0x3C));
	}
	{
		T6_t v;
		S_t s;
		memset(&v, 0, sizeof(v));
		memset(&s, 0, sizeof(s));
		v.b = &s;
		s.a = 2;	/* DEFAULT { a red } */
		encodes(&asn_DEF_T6, &v, UPER, O(0x00));
		encodes(&asn_DEF_T6, &v, OER, O(0x00));
		s.a = 50;
		encodes(&asn_DEF_T6, &v, UPER, O(0x80, 0x99, 0x00));
		encodes(&asn_DEF_T6, &v, OER, O(0x80, 0x01, 0x32));
	}

	/* id 2 is the row of BOOLEAN */
	{
		W_t v;
		void *d = 0;
		uint8_t uper[] = { 0x01, 0x02, 0x01, 0x80 };
		asn_dec_rval_t rv;
		memset(&v, 0, sizeof(v));
		v.id = 2;
		v.v.present = W__v_PR_BOOLEAN;
		v.v.choice.BOOLEAN = 1;
		encodes(&asn_DEF_W, &v, UPER, O(0x01, 0x02, 0x01, 0x80));
		encodes(&asn_DEF_W, &v, OER, O(0x01, 0x02, 0x01, 0xFF));
		rv = asn_decode(0, UPER, &asn_DEF_W, &d, uper, sizeof(uper));
		assert(rv.code == RC_OK);
		assert(((W_t *)d)->v.present == W__v_PR_BOOLEAN);
		ASN_STRUCT_FREE(asn_DEF_W, d);
	}

	return 0;
}
