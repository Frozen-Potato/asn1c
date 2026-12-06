/*
 * A REAL text that is not a double is refused by every decoder (XER, JER,
 * BER, PER and OER base 10), not turned into PLUS-INFINITY, MINUS-INFINITY or
 * zero, which are values distinct from every number (X.680 21; X.690 8.5.7;
 * X.697 JER REAL). 1E400 is refused, the largest double is accepted, a value
 * that rounds into a subnormal is accepted, a nonzero value that underflows to
 * zero is refused, and the special values are unchanged.
 * See 249-real-out-of-range-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Plain.h>
#include <Dbl.h>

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

/* Returns 1 if every decoder accepts, 0 if every decoder refuses */
static int
text_ok(const asn_TYPE_descriptor_t *td, const char *text, int quoted,
    int use_oer) {
	char buf[256];
	unsigned char bin[256];
	size_t n = strlen(text);
	void *st;
	int xer, jer, ber, per, oer;

	snprintf(buf, sizeof(buf), "<%s>%s</%s>", td->xml_tag, text, td->xml_tag);
	xer = dec(td, ATS_BASIC_XER, buf, strlen(buf), &st);
	ASN_STRUCT_FREE(*td, st);
	if(quoted) snprintf(buf, sizeof(buf), "\"%s\"", text);
	else snprintf(buf, sizeof(buf), "%s", text);
	jer = dec(td, ATS_JER, buf, strlen(buf), &st);
	ASN_STRUCT_FREE(*td, st);
	/* X.690 8.5.7: first content octet 0x03 is NR3; ISO 6093 text follows */
	assert(n + 3 < sizeof(bin));
	bin[0] = 0x09; bin[1] = (unsigned char)(n + 1); bin[2] = 0x03;
	memcpy(bin + 3, text, n);
	ber = dec(td, ATS_BER, bin, n + 3, &st);
	ASN_STRUCT_FREE(*td, st);
	/* The ISO 6093 text is read by the double conversion, as for BER */
	bin[0] = (unsigned char)(n + 1); bin[1] = 0x03;
	memcpy(bin + 2, text, n);
	per = dec(td, ATS_UNALIGNED_BASIC_PER, bin, n + 2, &st);
	ASN_STRUCT_FREE(*td, st);
	if(use_oer) {
		oer = dec(td, ATS_BASIC_OER, bin, n + 2, &st);
		ASN_STRUCT_FREE(*td, st);
	} else {
		/* A binary64 type is 8 IEEE octets in OER (X.696 12.3) */
		oer = per;
	}
	if(xer != jer || ber != per || per != oer || xer != ber) {
		fprintf(stderr, "decoders disagree on %s: xer %d jer %d ber %d "
			"per %d oer %d\n", text, xer, jer, ber, per, oer);
		exit(EXIT_FAILURE);
	}
	return xer;
}

#define	CHECK(td, text, exp, oer)						\
	do {								\
		if(text_ok(&asn_DEF_##td, text, 0, oer) != (exp)) {		\
			fprintf(stderr, "%s %s: expected %d\n", #td, text, exp); \
			exit(EXIT_FAILURE);				\
		}							\
	} while(0)

static int
special_ok(const asn_TYPE_descriptor_t *td, const char *xml, const char *json) {
	char buf[128];
	void *st;
	int a, b;
	snprintf(buf, sizeof(buf), "<%s>%s</%s>", td->xml_tag, xml, td->xml_tag);
	a = dec(td, ATS_BASIC_XER, buf, strlen(buf), &st);
	ASN_STRUCT_FREE(*td, st);
	b = dec(td, ATS_JER, json, strlen(json), &st);
	ASN_STRUCT_FREE(*td, st);
	return a && b;
}

#define	BOTH(text, exp)							\
	do {								\
		CHECK(Plain, text, exp, 1);				\
		CHECK(Dbl, text, exp, 0);					\
	} while(0)

int
main(void) {
	BOTH("1E400", 0);
	BOTH("-1E400", 0);
	BOTH("1.0E400", 0);
	BOTH("1.8E308", 0);
	BOTH("-1.8E308", 0);
	BOTH("1.7976931348623157E308", 1);
	BOTH("-1.7976931348623157E308", 1);
	BOTH("1.5", 1);
	BOTH("0.1", 1);
	BOTH("0.0", 1);
	BOTH("0.0E5", 1);
	/* Rounds into a subnormal: accepted, like 0.1 rounding to a double */
	BOTH("1.0E-320", 1);
	BOTH("4.9406564584124654E-324", 1);
	/* A nonzero value that underflows to zero is lost: refused */
	BOTH("1E-400", 0);
	BOTH("-1E-400", 0);
	BOTH("1.5E-999", 0);

	/* Special values are unchanged */
	assert(special_ok(&asn_DEF_Plain, "<PLUS-INFINITY/>", "\"INF\""));
	assert(special_ok(&asn_DEF_Plain, "<MINUS-INFINITY/>", "\"-INF\""));
	assert(special_ok(&asn_DEF_Plain, "<NOT-A-NUMBER/>", "\"NaN\""));
	assert(special_ok(&asn_DEF_Plain, "-0", "\"-0\""));
	assert(special_ok(&asn_DEF_Plain, "0", "0"));
	printf("PASS: check-249\n");
	return 0;
}
