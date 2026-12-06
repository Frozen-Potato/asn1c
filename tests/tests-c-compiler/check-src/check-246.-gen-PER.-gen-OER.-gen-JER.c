/*
 * A float-narrowed REAL holds exactly the binary32 (binary64) values, X.680
 * 21.5, X.696 12.2, 12.3. The decoders (XER, JER, BER, PER) refuse a value
 * that does not convert exactly instead of rounding it. The test is at double
 * precision, see NativeReal__set(). The JER encoder of a binary32 REAL writes
 * the digits of its double, like XER. See 246-real-float-exact-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Fx32.h>
#include <Fx64.h>

static int
dec(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
    const void *buf, size_t len, void **st) {
	asn_dec_rval_t rv;
	*st = 0;
	rv = asn_decode(0, ats, td, st, buf, len);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, *st);
		*st = 0;
		return 0;
	}
	return 1;
}

static int
text_ok(const asn_TYPE_descriptor_t *td, const char *text) {
	char buf[256];
	void *st;
	int xer, jer;

	snprintf(buf, sizeof(buf), "<%s>%s</%s>", td->xml_tag, text, td->xml_tag);
	xer = dec(td, ATS_BASIC_XER, buf, strlen(buf), &st);
	ASN_STRUCT_FREE(*td, st);
	jer = dec(td, ATS_JER, text, strlen(text), &st);
	ASN_STRUCT_FREE(*td, st);
	if(xer != jer) {
		fprintf(stderr, "XER and JER disagree on %s: %d %d\n", text, xer, jer);
		exit(EXIT_FAILURE);
	}
	return xer;
}

#define	CHECK(td, text, exp)						\
	do {								\
		if(text_ok(&asn_DEF_##td, text) != (exp)) {		\
			fprintf(stderr, "%s %s: expected %d\n", #td, text, exp); \
			exit(EXIT_FAILURE);				\
		}							\
	} while(0)

static int
bin_ok(const asn_TYPE_descriptor_t *td, const unsigned char *body, size_t n) {
	unsigned char ber[32], per[32];
	void *st;
	int a, b;

	ber[0] = 0x09; ber[1] = (unsigned char)n;
	memcpy(ber + 2, body, n);
	a = dec(td, ATS_BER, ber, n + 2, &st);
	ASN_STRUCT_FREE(*td, st);
	per[0] = (unsigned char)n;	/* unaligned PER: length octet, content */
	memcpy(per + 1, body, n);
	b = dec(td, ATS_UNALIGNED_BASIC_PER, per, n + 1, &st);
	ASN_STRUCT_FREE(*td, st);
	if(a != b) {
		fprintf(stderr, "BER and PER disagree\n");
		exit(EXIT_FAILURE);
	}
	return a;
}

static void
jer_text(const asn_TYPE_descriptor_t *td, const void *st, const char *exp) {
	char buf[64];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_JER, td, st, buf,
						 sizeof(buf) - 1);
	assert(er.encoded > 0 && (size_t)er.encoded < sizeof(buf));
	buf[er.encoded] = '\0';
	if(strcmp(buf, exp)) {
		fprintf(stderr, "JER %s, expected %s\n", buf, exp);
		exit(EXIT_FAILURE);
	}
}

int
main(void) {
	/* binary32 */
	CHECK(Fx32, "0", 1);
	CHECK(Fx32, "-0", 1);
	CHECK(Fx32, "0.5", 1);
	CHECK(Fx32, "-0.25", 1);
	CHECK(Fx32, "16777216", 1);
	CHECK(Fx32, "3.4028234663852886E38", 1);
	CHECK(Fx32, "3.402823466385288598117041834316086e38", 1);
	CHECK(Fx32, "1.1754943508222875E-38", 1);	/* smallest normal */
	CHECK(Fx32, "1.401298464324817E-45", 1);	/* smallest subnormal */
	CHECK(Fx32, "3.141590118408203", 1);	/* the double of 3.14159f */
	CHECK(Fx32, "3.14159", 0);
	CHECK(Fx32, "16777217", 0);
	CHECK(Fx32, "0.1", 0);
	CHECK(Fx32, "1E50", 0);
	CHECK(Fx32, "-16777217", 0);
	/* binary64 is unchanged: the text is read as a double */
	CHECK(Fx64, "0.5", 1);
	CHECK(Fx64, "3.14159", 1);
	CHECK(Fx64, "16777217", 1);
	CHECK(Fx64, "9007199254740992", 1);
	CHECK(Fx64, "4.9406564584124654E-324", 1);

	{	/* Binary encodings: 0x80 base 2, exponent 0, mantissa octets */
		static const unsigned char m24[] = {0x80, 0x00, 0x01, 0x00, 0x00, 0x00};
		static const unsigned char m25[] = {0x80, 0x00, 0x01, 0x00, 0x00, 0x01};
		static const unsigned char half[] = {0x80, 0xff, 0x01};
		assert(bin_ok(&asn_DEF_Fx32, m24, sizeof(m24)) == 1);
		assert(bin_ok(&asn_DEF_Fx32, m25, sizeof(m25)) == 0);
		assert(bin_ok(&asn_DEF_Fx32, half, sizeof(half)) == 1);
		assert(bin_ok(&asn_DEF_Fx64, m25, sizeof(m25)) == 1);
	}

	{	/* The JER encoder writes the digits of the double */
		void *st = 0;
		assert(dec(&asn_DEF_Fx32, ATS_BASIC_XER,
			   "<Fx32>3.141590118408203</Fx32>", 30, &st));
		jer_text(&asn_DEF_Fx32, st, "3.141590118408203");
		ASN_STRUCT_FREE(asn_DEF_Fx32, st);
		assert(dec(&asn_DEF_Fx32, ATS_BASIC_XER,
			   "<Fx32>3.4028234663852886E38</Fx32>", 34, &st));
		jer_text(&asn_DEF_Fx32, st, "3.4028234663852886e38");
		ASN_STRUCT_FREE(asn_DEF_Fx32, st);
	}
	printf("PASS: check-246\n");
	return 0;
}
