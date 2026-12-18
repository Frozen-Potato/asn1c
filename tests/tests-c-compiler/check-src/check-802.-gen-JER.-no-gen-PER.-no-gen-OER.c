#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <AnyTime.h>
#include <Dates.h>
#include <Hours.h>
#include <Minutes.h>
#include <Spans.h>
#include <Zones.h>
#include <Ends.h>
#include <Open.h>
#include <NotInterval.h>
#include <NotDates.h>
#include <Recur.h>
#include <Points.h>
#include <Early.h>
#include <Late24.h>
#include <Whole.h>
#include <Fixed.h>
#include <Contained.h>
#include <Frame.h>
#include <Pick.h>
#include <Times.h>
#include <Ext.h>
#include <Late.h>
#include <Wrapped.h>
#include <Msg.h>

/* TIME: X.680 38, X.690 8.26.1 and 11.9, X.693 9.13, X.697 40 */

static unsigned char out[4096];

static size_t
encode(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
       const void *ptr) {
	asn_enc_rval_t er =
		asn_encode_to_buffer(0, syn, td, ptr, out, sizeof(out) - 1);
	assert(er.encoded >= 0);
	out[er.encoded] = 0;
	return (size_t)er.encoded;
}

static int
encodes(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
        const void *ptr) {
	asn_enc_rval_t er =
		asn_encode_to_buffer(0, syn, td, ptr, out, sizeof(out));
	return er.encoded >= 0;
}

static enum asn_dec_rval_code_e
decode(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
       void **ptr, const void *buf, size_t size) {
	*ptr = 0;
	return asn_decode(0, syn, td, ptr, buf, size).code;
}

static int
has(const OCTET_STRING_t *st, const char *s) {
	return st->size == strlen(s) && memcmp(st->buf, s, st->size) == 0;
}

static int
contains(const unsigned char *hay, size_t n, const char *needle, size_t m) {
	size_t i;
	for(i = 0; i + m <= n; i++)
		if(memcmp(hay + i, needle, m) == 0) return 1;
	return 0;
}

static void
set(OCTET_STRING_t *st, const char *s) {
	assert(OCTET_STRING_fromString(st, s) == 0);
}

/*
 * A value: its BER encoding is the identifier octets 0x0E, the length, and
 * the notation as it is (X.690 8.26.1.2); its DER encoding has the notation
 * in canonical form (X.690 11.9.1), `canonical`. The decoder keeps the
 * notation it received.
 */
static void
check_value(const asn_TYPE_descriptor_t *td, const char *value,
            const char *canonical) {
	OCTET_STRING_t v;
	OCTET_STRING_t *d = 0;
	unsigned char *ber, *der;
	size_t ber_len, der_len, i;
	int j;

	memset(&v, 0, sizeof(v));
	set(&v, value);

	der_len = encode(ATS_DER, td, &v);
	if(der_len != strlen(canonical) + 2
	   || memcmp(out + 2, canonical, strlen(canonical)))
		fprintf(stderr, "DER of \"%s\" is \"%.*s\", not \"%s\"\n", value,
			(int)der_len - 2, out + 2, canonical);
	assert(der_len == strlen(canonical) + 2 && der_len < 128);
	assert(out[0] == 0x0e && out[1] == strlen(canonical));
	assert(memcmp(out + 2, canonical, strlen(canonical)) == 0);
	der = malloc(der_len);
	memcpy(der, out, der_len);

	ber_len = strlen(value) + 2;
	ber = malloc(ber_len);
	ber[0] = 0x0e;
	ber[1] = (unsigned char)strlen(value);
	memcpy(ber + 2, value, strlen(value));
	assert(decode(ATS_BER, td, (void **)&d, ber, ber_len) == RC_OK);
	assert(has(d, value));
	assert(td->op->compare_struct(td, &v, d) == 0);
	ASN_STRUCT_FREE(*td, d);
	d = 0;
	assert(decode(ATS_BER, td, (void **)&d, der, der_len) == RC_OK);
	assert(has(d, canonical));
	assert(td->op->compare_struct(td, &v, d) == 0);
	ASN_STRUCT_FREE(*td, d);

	/* every truncation asks for more, or fails */
	for(i = 0; i < ber_len; i++) {
		unsigned char *cut = malloc(i ? i : 1);
		memcpy(cut, ber, i);
		d = 0;
		assert(decode(ATS_BER, td, (void **)&d, cut, i) != RC_OK);
		ASN_STRUCT_FREE(*td, d);
		free(cut);
	}
	/* every corruption is refused, or decodes to a value */
	for(i = 0; i < ber_len; i++) {
		static const int alt[] = {0x00, 0x2d, 0x39, 0x41, 0x50, 0x80, 0xff};
		for(j = 0; j < (int)(sizeof(alt) / sizeof(alt[0])); j++) {
			unsigned char *bad = malloc(ber_len);
			memcpy(bad, ber, ber_len);
			bad[i] = (unsigned char)alt[j];
			d = 0;
			if(decode(ATS_BER, td, (void **)&d, bad, ber_len) == RC_OK) {
				assert(asn_check_constraints(td, d, 0, 0) == 0
				       || has(d, value) == 0);
				assert(encodes(ATS_DER, td, d));
			}
			ASN_STRUCT_FREE(*td, d);
			free(bad);
		}
	}
	free(ber);
	free(der);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &v);
}

/* XER, CXER and JER of a value */
static void
check_text(const asn_TYPE_descriptor_t *td, const char *value,
           const char *canonical) {
	OCTET_STRING_t v;
	OCTET_STRING_t *d = 0;
	char expect[512];
	size_t n;

	memset(&v, 0, sizeof(v));
	set(&v, value);

	encode(ATS_BASIC_XER, td, &v);
	snprintf(expect, sizeof(expect), "<%s>%s</%s>\n", td->xml_tag, value,
		td->xml_tag);
	assert(strcmp((char *)out, expect) == 0);
	assert(decode(ATS_BASIC_XER, td, (void **)&d, expect, strlen(expect))
		== RC_OK);
	assert(has(d, value));
	ASN_STRUCT_FREE(*td, d);

	encode(ATS_CANONICAL_XER, td, &v);
	snprintf(expect, sizeof(expect), "<%s>%s</%s>", td->xml_tag, canonical,
		td->xml_tag);
	assert(strcmp((char *)out, expect) == 0);

	n = encode(ATS_JER, td, &v);
	snprintf(expect, sizeof(expect), "\"%s\"", value);
	assert(strcmp((char *)out, expect) == 0);
	d = 0;
	assert(decode(ATS_JER, td, (void **)&d, expect, n) == RC_OK);
	assert(has(d, value));
	ASN_STRUCT_FREE(*td, d);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &v);
}

/* A stored string that is no value of the type */
static void
check_invalid(const asn_TYPE_descriptor_t *td, const char *value) {
	OCTET_STRING_t v;
	OCTET_STRING_t *d = 0;
	char text[512];
	unsigned char ber[512];

	memset(&v, 0, sizeof(v));
	set(&v, value);
	assert(asn_check_constraints(td, &v, 0, 0) != 0);
	assert(!encodes(ATS_DER, td, &v));
	assert(!encodes(ATS_BASIC_XER, td, &v));
	assert(!encodes(ATS_CANONICAL_XER, td, &v));
	assert(!encodes(ATS_JER, td, &v));
	snprintf(text, sizeof(text), "<%s>%s</%s>", td->xml_tag, value,
		td->xml_tag);
	assert(decode(ATS_BASIC_XER, td, (void **)&d, text, strlen(text))
		!= RC_OK);
	ASN_STRUCT_FREE(*td, d);
	d = 0;
	ber[0] = 0x0e;
	ber[1] = (unsigned char)strlen(value);
	memcpy(ber + 2, value, strlen(value));
	assert(decode(ATS_BER, td, (void **)&d, ber, strlen(value) + 2)
		!= RC_OK);
	ASN_STRUCT_FREE(*td, d);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &v);
}

static int
in_type(const asn_TYPE_descriptor_t *td, const char *value) {
	OCTET_STRING_t v;
	int ok;

	memset(&v, 0, sizeof(v));
	set(&v, value);
	ok = asn_check_constraints(td, &v, 0, 0) == 0;
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &v);
	return ok;
}

static void
check_values(void) {
	const asn_TYPE_descriptor_t *td = &asn_DEF_AnyTime;
	static const char *const same[] = {
		"1985-04-12", "1985-102", "1985-W15-5", "1985-W15", "1985-04",
		"1985", "+11985-04-12", "-0002-04-12", "19C", "15:27:46", "15:28",
		"23:20:30Z", "23Z", "15:27:46-05", "1985-04-12T10:15:30",
		"1985-102T23:50:30Z", "1985-W14-5T23:50:30", "24:00:00", "00:00:00",
		"1985-04-12/1985-06-25", "P1Y6M", "PT72H",
		"R15/P2Y10M15DT10H20M30S", "R/P2Y15DT10H20M30S", "R2/P1Y6M",
		"R/P1Y2M15DT12H/1985-04-12T23:20:50", "1985-04-12T23:20:00/P1Y2M15DT12H",
		"P1Y2M15DT12H/1985-04-12T23:20:00", "23:20:50.5Z",
		"+123456789012345678901234567890-04-12", "-99C", "+123C",
		"1985-04-12T12:30:00+01/1985-04-12T13:30:00+02",
		"15:27:46-00:30", "15:27:60",
		"2000-02-29", "2000-366", "2015-W53-7", "-0004-02-29",
		"+10000-W01", "R0/P1D", "R/PT0S",
	};
	static const struct { const char *value, *canonical; } diff[] = {
		/* X.690 11.9.1 a): a comma is a full stop */
		{"15:27:35,5", "15:27:35.5"},
		{"1985-04-12T24:00:00,000", "1985-04-12T24:00:00.000"},
		{"23,5", "23.5"},
		{"23:20,8", "23:20.8"},
		{"1985-04-12T10:15:30,5+02:00", "1985-04-12T10:15:30.5+02"},
		/* b): the minutes of a time difference of whole hours */
		{"15:27:46+01:00", "15:27:46+01"},
		{"15:27:46-05:00", "15:27:46-05"},
		{"15:27:46+00:00", "15:27:46+00"},
		{"15:27:46+01:30", "15:27:46+01:30"},
		{"15:27:46+15:00", "15:27:46+15"},
		{"15:27:46-15:00", "15:27:46-15"},
		/* c): the end point with the time difference of the start point */
		{"1985-04-12T12:30:00+02:00/1985-04-12T13:30:00+02:00",
		 "1985-04-12T12:30:00+02/1985-04-12T13:30:00"},
		{"1985-04-12T12:30:00+02:00/1985-04-12T13:30:00",
		 "1985-04-12T12:30:00+02/1985-04-12T13:30:00"},
		{"1985-04-12T12:30:00+02:00/1985-04-12T13:30:00+03:00",
		 "1985-04-12T12:30:00+02/1985-04-12T13:30:00+03"},
		{"1985-04-12T12:30:00+02:30/1985-04-12T13:30:00+02:30",
		 "1985-04-12T12:30:00+02:30/1985-04-12T13:30:00"},
		/* d): the zero components of a duration */
		{"P0Y29M0DT0H0,00M", "P29MT0.00M"},
		{"P0Y29M0DT0H0.00M", "P29MT0.00M"},
		{"P29M0DT0.00M", "P29MT0.00M"},
		{"P29M0D", "P29M0D"},
		{"P0Y0M0DT0H0M0S", "PT0S"},
		{"P0D", "P0D"},
		{"PT0,5S", "PT0.5S"},
		{"1985-04-12T23:20:00/P0Y2M0DT12H", "1985-04-12T23:20:00/P2MT12H"},
		{"P1Y0M0DT0H0M0,50S/1985-04-12T23:20:00", "P1YT0.50S/1985-04-12T23:20:00"},
		{"R5/P0Y1M0D", "R5/P1M0D"},
		{"R/P1Y/1985-04-12T23:20:50,5", "R/P1Y/1985-04-12T23:20:50.5"},
	};
	size_t i;

	for(i = 0; i < sizeof(same) / sizeof(same[0]); i++) {
		check_value(td, same[i], same[i]);
		check_text(td, same[i], same[i]);
	}
	for(i = 0; i < sizeof(diff) / sizeof(diff[0]); i++) {
		check_value(td, diff[i].value, diff[i].canonical);
		check_text(td, diff[i].value, diff[i].canonical);
	}
}

static void
check_invalid_values(void) {
	static const char *const bad[] = {
		"", "x", "1985-02-29", "1900-02-29", "1985-13-01", "1985-04-31",
		"1985-00-10", "1985-W00", "1985-W54", "1985-W53", "2014-W53",
		"1985-W15-0", "1985-W15-8", "1985-000", "1985-366", "2100-366",
		"19850412", "1985-4-12", "198-04-12", "+1985-04-12", "+01985-04-12",
		"-0000-04-12", "-0001-02-29", "-012C", "1985C", "+19C", "-00C",
		"24:00:01", "25:00:00", "12:60", "12:00:61", "24:00,5", "24:00:00,1",
		"23:20:30z", "15:27:46+16", "15:27:46+15:30", "15:27:46-15:01",
		"15:27:46-00", "15:27:46-00:00", "15:27:46+1", "15:27:46+01:0",
		"15:27:46+01:60", "15:27:46+0100", "15:27:46 ", "15:27:46,",
		"T15:27:46", "1985-04-12T", "1985-04-12t10:15", "1985-04-12 10:15",
		"1985-04-12T10:15:30/10:15:30", "1985-04-12/10:15",
		"1985-04-12T12:30:00+02:00/1985-04-12T13:30:00Z",
		"1985-04-12T12:30:00Z/1985-04-12T13:30:00",
		"1985-04-12T12:30:00/1985-04-12T13:30:00+02:00",
		"1985-04-12/1985-102", "1985-04-12/1985-04-13T10:00",
		"+11985-04-12/1985-04-12", "1985-04-12/",  "/1985-04-12",
		"1985-04-12/P", "P", "PT", "P1DT", "P1W2D", "P1WT1H", "P01Y",
		"P1.5Y2M", "p1d", "P1S", "PT1D", "P1M1Y", "P.5Y", "P1.Y",
		"R", "R/", "R05/P1D", "R/1985-04-12", "R5", "R5/", "R5/1985",
		"RR/P1D", "R/P1D/", "P1D/P1D", "P1D/1985-04-12/1985-04-13",
		"1985-04-12/1985-04-13/1985-04-14",
		"1581-01-01/1582-01-01", "1985-01-01/+11985-01-01", "10:00/10:00:30",
		"10:00:00,5/10:00:00,55", "10:00:00Z/10:00:00", "1985-04T10:15",
		"19CT12", "1985-W15T10:15",
	};
	size_t i;
	for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		check_invalid(&asn_DEF_AnyTime, bad[i]);
}

static void
check_subtypes(void) {
	/* Dates: Basic=Date Date=YMD Year=Basic (X.680 51.10.5) */
	assert(in_type(&asn_DEF_Dates, "1985-04-12"));
	assert(in_type(&asn_DEF_Dates, "9999-12-31"));
	assert(!in_type(&asn_DEF_Dates, "1581-12-31"));
	assert(!in_type(&asn_DEF_Dates, "1985-102"));
	assert(!in_type(&asn_DEF_Dates, "1985-04"));
	assert(!in_type(&asn_DEF_Dates, "+11985-04-12"));
	assert(!in_type(&asn_DEF_Dates, "-0002-04-12"));
	assert(!in_type(&asn_DEF_Dates, "15:27:46"));
	assert(!in_type(&asn_DEF_Dates, "1985-04-12T10:15:30"));
	assert(!in_type(&asn_DEF_Dates, "P1D"));
	/* Hours: a time point range; Basic=Time, one time scale, Midnight free */
	assert(in_type(&asn_DEF_Hours, "00:00"));
	assert(in_type(&asn_DEF_Hours, "04:30"));
	assert(in_type(&asn_DEF_Hours, "09:00"));
	assert(!in_type(&asn_DEF_Hours, "09:01"));
	assert(!in_type(&asn_DEF_Hours, "10:00"));
	assert(!in_type(&asn_DEF_Hours, "24:00"));
	assert(!in_type(&asn_DEF_Hours, "04:30:00"));
	assert(!in_type(&asn_DEF_Hours, "04:30Z"));
	assert(!in_type(&asn_DEF_Hours, "1985-04-12"));
	/* Minutes */
	assert(in_type(&asn_DEF_Minutes, "04:30"));
	assert(!in_type(&asn_DEF_Minutes, "04:30Z"));
	assert(!in_type(&asn_DEF_Minutes, "04:30:15"));
	assert(!in_type(&asn_DEF_Minutes, "10:00"));
	/* Spans: a duration range, or a date */
	assert(in_type(&asn_DEF_Spans, "P1Y"));
	assert(in_type(&asn_DEF_Spans, "P3Y"));
	assert(in_type(&asn_DEF_Spans, "P5Y"));
	assert(!in_type(&asn_DEF_Spans, "P6Y"));
	assert(!in_type(&asn_DEF_Spans, "P0Y"));
	assert(!in_type(&asn_DEF_Spans, "P1Y2M"));
	assert(!in_type(&asn_DEF_Spans, "P1.5Y"));
	assert(!in_type(&asn_DEF_Spans, "P12M"));
	assert(in_type(&asn_DEF_Spans, "1985-04-12"));
	assert(!in_type(&asn_DEF_Spans, "1985-04-13"));
	/* Zones: Local-or-UTC=LD, any difference */
	assert(in_type(&asn_DEF_Zones, "15:27:46+01:00"));
	assert(in_type(&asn_DEF_Zones, "15:27:46-05"));
	assert(in_type(&asn_DEF_Zones, "00:00:00+00:00"));
	assert(!in_type(&asn_DEF_Zones, "15:27:46Z"));
	assert(!in_type(&asn_DEF_Zones, "15:27:46"));
	assert(!in_type(&asn_DEF_Zones, "15:27+01"));
	/* Ends: Midnight=End excludes only the values of Midnight=Start */
	assert(in_type(&asn_DEF_Ends, "24:00"));
	assert(in_type(&asn_DEF_Ends, "1985-04-12"));
	assert(in_type(&asn_DEF_Ends, "15:27:46"));
	assert(in_type(&asn_DEF_Ends, "P1D"));
	assert(!in_type(&asn_DEF_Ends, "00:00"));
	assert(!in_type(&asn_DEF_Ends, "00:00:00Z"));
	assert(in_type(&asn_DEF_Ends, "1985-04-12T24:00:00"));
	assert(!in_type(&asn_DEF_Ends, "1985-04-12T00:00:00"));
	/* Open: extensible, and then any value (X.680 52) */
	assert(in_type(&asn_DEF_Open, "1985-04-12"));
	/* NotInterval: ALL EXCEPT */
	assert(in_type(&asn_DEF_NotInterval, "1985-04-12"));
	assert(in_type(&asn_DEF_NotInterval, "15:27:46"));
	assert(!in_type(&asn_DEF_NotInterval, "P1D"));
	assert(!in_type(&asn_DEF_NotInterval, "1985-04-12/1985-05-12"));
	assert(in_type(&asn_DEF_NotInterval, "R/P1D"));
	/* NotDates: EXCEPT */
	assert(!in_type(&asn_DEF_NotDates, "1985-04-12"));
	assert(!in_type(&asn_DEF_NotDates, "1985-04"));
	assert(!in_type(&asn_DEF_NotDates, "15:27:46"));
	assert(in_type(&asn_DEF_NotDates, "+11985-04"));
	assert(in_type(&asn_DEF_NotDates, "1500-04-12"));
	assert(in_type(&asn_DEF_NotDates, "-0002-04-12"));
	/* Recur: Recurrence=R1 */
	assert(in_type(&asn_DEF_Recur, "R5/P1D"));
	assert(in_type(&asn_DEF_Recur, "R0/P1D"));
	assert(!in_type(&asn_DEF_Recur, "R15/P1D"));
	assert(!in_type(&asn_DEF_Recur, "R/P1D"));
	assert(!in_type(&asn_DEF_Recur, "P1D"));
	/* Points: all the properties */
	assert(in_type(&asn_DEF_Points, "+12345-W15-5T10:15:30,55Z"));
	assert(in_type(&asn_DEF_Points, "-12345-W15-5T10:15:30.25Z"));
	assert(!in_type(&asn_DEF_Points, "+12345-W15-5T10:15:30,5Z"));
	assert(!in_type(&asn_DEF_Points, "+123456-W15-5T10:15:30,55Z"));
	assert(!in_type(&asn_DEF_Points, "+12345-W15T10:15:30,55Z"));
	assert(!in_type(&asn_DEF_Points, "+12345-W15-5T10:15:30,55"));
	assert(in_type(&asn_DEF_Points, "+12345-W15-5T24:00:00,00Z"));
	/* A SETTINGS constraint on a useful type is checked by the type's check */
	assert(in_type(&asn_DEF_Early, "00:00:00"));
	assert(in_type(&asn_DEF_Early, "12:30:00"));
	assert(!in_type(&asn_DEF_Early, "24:00:00"));
	assert(in_type(&asn_DEF_Late24, "1985-04-12T24:00:00"));
	assert(!in_type(&asn_DEF_Late24, "1985-04-12T00:00:00"));
	assert(in_type(&asn_DEF_Late24, "1985-04-12T12:00:00"));
	assert(in_type(&asn_DEF_Whole, "P1Y2M"));
	/* Fixed, Contained */
	assert(in_type(&asn_DEF_Fixed, "2000-01-01"));
	assert(!in_type(&asn_DEF_Fixed, "1500-01-01"));
	assert(in_type(&asn_DEF_Contained, "2000-01-01"));
	assert(!in_type(&asn_DEF_Contained, "2000-01"));
	/* Late: since..MAX with a value parameter */
	assert(in_type(&asn_DEF_Late, "2000-01-01"));
	assert(in_type(&asn_DEF_Late, "2024-02-29"));
	assert(!in_type(&asn_DEF_Late, "1999-12-31"));
	assert(!in_type(&asn_DEF_Late, "2000-01"));
	assert(!in_type(&asn_DEF_Late, "10:00"));
}

static void
check_frame(void) {
	static const char der_min[] = "\x30\x0c\x80\x0a" "1985-04-12";
	static const char der_diff[] = "\x30\x27\x80\x0a" "1985-04-12"
		"\x82\x08" "15:27:46" "\x83\x0b" "00:00:00+01" "\x84\x02" "2D";
	Frame_t *f = 0;
	Frame_t g;
	size_t n;

	/* The default values are not encoded, in any spelling (X.690 11.5) */
	memset(&g, 0, sizeof(g));
	set(&g.a, "1985-04-12");
	set(g.c = calloc(1, sizeof(*g.c)), "15:27:46+01:00");
	set(g.d = calloc(1, sizeof(*g.d)), "00:00:00+00:00");
	set(g.e = calloc(1, sizeof(*g.e)), "P1D");
	n = encode(ATS_DER, &asn_DEF_Frame, &g);
	assert(n == sizeof(der_min) - 1 && memcmp(out, der_min, n) == 0);
	assert(decode(ATS_BER, &asn_DEF_Frame, (void **)&f, out, n) == RC_OK);
	/* a decoder gives the default value back, as written in the module */
	assert(f->c && has(f->c, "15:27:46+01:00"));
	assert(f->d && has(f->d, "00:00:00+00:00"));
	assert(f->e && has(f->e, "P1D"));
	ASN_STRUCT_FREE(asn_DEF_Frame, f);
	f = 0;
	/* other spellings of the same values */
	set(g.c, "15:27:46+01");
	set(g.d, "00:00:00+00");
	set(g.e, "P0Y1D");
	n = encode(ATS_DER, &asn_DEF_Frame, &g);
	assert(n == sizeof(der_min) - 1 && memcmp(out, der_min, n) == 0);
	/* values that are not the default ones */
	set(g.c, "15:27:46");
	set(g.d, "00:00:00+01:00");
	set(g.e, "P2D");
	n = encode(ATS_DER, &asn_DEF_Frame, &g);
	assert(n == sizeof(der_diff) - 1 && memcmp(out, der_diff, n) == 0);
	assert(decode(ATS_BER, &asn_DEF_Frame, (void **)&f, out, n) == RC_OK);
	assert(f->c && has(f->c, "15:27:46"));
	assert(f->d && has(f->d, "00:00:00+01"));
	assert(f->e && has(f->e, "P2D"));
	/* "+00:00" is not "Z", and is not "+01:00" (X.680 Tables 6, 7) */
	ASN_STRUCT_FREE(asn_DEF_Frame, f);
	f = 0;
	set(g.c, "15:27:46Z");
	n = encode(ATS_DER, &asn_DEF_Frame, &g);
	assert(contains(out, n, "\x82\x09" "15:27:46Z", 11));
	set(g.c, "15:27:46+00:00");
	n = encode(ATS_DER, &asn_DEF_Frame, &g);
	assert(contains(out, n, "\x82\x0b" "15:27:46+00", 13));
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Frame, &g);
}

static void
check_constructed(void) {
	Pick_t p, *pd = 0;
	Times_t times, *td = 0;
	OCTET_STRING_t *a;
	Ext_t e, *ed = 0;
	Wrapped_t w;
	size_t n;

	memset(&p, 0, sizeof(p));
	p.present = Pick_PR_d;
	set(&p.choice.d, "1985-04-12");
	n = encode(ATS_DER, &asn_DEF_Pick, &p);
	assert(n == 12 && memcmp(out, "\x81\x0a" "1985-04-12", n) == 0);
	assert(decode(ATS_BER, &asn_DEF_Pick, (void **)&pd, out, n) == RC_OK);
	assert(pd->present == Pick_PR_d && has(&pd->choice.d, "1985-04-12"));
	ASN_STRUCT_FREE(asn_DEF_Pick, pd);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Pick, &p);

	memset(&times, 0, sizeof(times));
	a = calloc(1, sizeof(*a));
	set(a, "P1Y6M");
	assert(ASN_SEQUENCE_ADD(&times.list, a) == 0);
	a = calloc(1, sizeof(*a));
	set(a, "15:27:46+01:00");
	assert(ASN_SEQUENCE_ADD(&times.list, a) == 0);
	n = encode(ATS_DER, &asn_DEF_Times, &times);
	assert(n == 2 + 2 + 5 + 2 + 11
	       && memcmp(out, "\x30\x14\x0e\x05" "P1Y6M\x0e\x0b" "15:27:46+01", n)
	              == 0);
	assert(decode(ATS_BER, &asn_DEF_Times, (void **)&td, out, n) == RC_OK);
	assert(asn_DEF_Times.op->compare_struct(&asn_DEF_Times, &times, td) == 0);
	encode(ATS_BASIC_XER, &asn_DEF_Times, td);
	assert(strstr((char *)out, "<AnyTime>P1Y6M</AnyTime>"));
	ASN_STRUCT_FREE(asn_DEF_Times, td);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Times, &times);

	memset(&e, 0, sizeof(e));
	e.a = 5;
	e.b = calloc(1, sizeof(*e.b));
	set(e.b, "23Z");
	n = encode(ATS_DER, &asn_DEF_Ext, &e);
	assert(decode(ATS_BER, &asn_DEF_Ext, (void **)&ed, out, n) == RC_OK);
	assert(ed->b && has(ed->b, "23Z") && ed->c == 0);
	ASN_STRUCT_FREE(asn_DEF_Ext, ed);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Ext, &e);

	/* a parameter that is a TIME subtype */
	memset(&w, 0, sizeof(w));
	set(&w.v, "1985-04-12");
	set(&w.w, "P1D");
	assert(asn_check_constraints(&asn_DEF_Wrapped, &w, 0, 0) == 0);
	set(&w.v, "1985-04");
	assert(asn_check_constraints(&asn_DEF_Wrapped, &w, 0, 0) != 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Wrapped, &w);
}

/* An identifier of an object set: the equal value in another notation */
static void
check_table(void) {
	static const char msg[] = "\x30\x12\x80\x0b" "15:27:46+01"
		"\xa1\x03\x02\x01\x07";
	static const char other[] = "\x30\x12\x80\x0b" "15:27:46+02"
		"\xa1\x03\x02\x01\x07";
	Msg_t m, *d = 0;
	size_t n;

	memset(&m, 0, sizeof(m));
	set(&m.id, "15:27:46+01:00");
	m.val.present = val_PR_INTEGER;
	m.val.choice.INTEGER = 7;
	assert(asn_check_constraints(&asn_DEF_Msg, &m, 0, 0) == 0);
	n = encode(ATS_DER, &asn_DEF_Msg, &m);
	assert(n == sizeof(msg) - 1 && memcmp(out, msg, n) == 0);
	assert(decode(ATS_BER, &asn_DEF_Msg, (void **)&d, msg, n) == RC_OK);
	assert(d->val.present == val_PR_INTEGER && d->val.choice.INTEGER == 7);
	ASN_STRUCT_FREE(asn_DEF_Msg, d);
	/* no object of the set has this identifier */
	d = 0;
	assert(decode(ATS_BER, &asn_DEF_Msg, (void **)&d, other, n) != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_Msg, d);
	/* a duration identifier, another object */
	set(&m.id, "P0Y1D");
	m.val.present = val_PR_BOOLEAN;
	m.val.choice.BOOLEAN = 1;
	assert(asn_check_constraints(&asn_DEF_Msg, &m, 0, 0) == 0);
	m.val.present = val_PR_INTEGER;
	assert(asn_check_constraints(&asn_DEF_Msg, &m, 0, 0) != 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Msg, &m);
}

static void
check_compare(void) {
	OCTET_STRING_t a, b;
	const asn_TYPE_descriptor_t *td = &asn_DEF_AnyTime;

	memset(&a, 0, sizeof(a));
	memset(&b, 0, sizeof(b));
	/* the same abstract value (X.680 38.3.4 NOTE 1) */
	set(&a, "PT0,5S");
	set(&b, "PT0.5S");
	assert(td->op->compare_struct(td, &a, &b) == 0);
	set(&a, "15:27:46+01:00");
	set(&b, "15:27:46+01");
	assert(td->op->compare_struct(td, &a, &b) == 0);
	set(&a, "1985-04-12T12:30:00+02:00/1985-04-12T13:30:00+02:00");
	set(&b, "1985-04-12T12:30:00+02:00/1985-04-12T13:30:00");
	assert(td->op->compare_struct(td, &a, &b) == 0);
	/* different abstract values (38.2.2, 38.3.6.14) */
	set(&a, "24:00:00");
	set(&b, "00:00:00");
	assert(td->op->compare_struct(td, &a, &b) != 0);
	set(&a, "P29M0D");
	set(&b, "P29M");
	assert(td->op->compare_struct(td, &a, &b) != 0);
	set(&a, "15:27:46Z");
	set(&b, "15:27:46+00:00");
	assert(td->op->compare_struct(td, &a, &b) != 0);
	set(&a, "15:27:35,5");
	set(&b, "15:27:35,50");
	assert(td->op->compare_struct(td, &a, &b) != 0);
	set(&a, "1985-04-12T12:30:00+02:00/1985-04-12T13:30:00+03:00");
	set(&b, "1985-04-12T12:30:00+02:00/1985-04-12T13:30:00");
	assert(td->op->compare_struct(td, &a, &b) != 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &a);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &b);
}

static void
check_random(const asn_TYPE_descriptor_t *td, int least) {
	int i, made = 0;

	for(i = 0; i < 300; i++) {
		void *st = 0;
		if(asn_random_fill(td, &st, 100) == 0) {
			size_t n;
			void *back = 0;
			made++;
			assert(asn_check_constraints(td, st, 0, 0) == 0);
			assert(encodes(ATS_DER, td, st));
			n = encode(ATS_DER, td, st);
			assert(decode(ATS_BER, td, &back, out, n) == RC_OK);
			assert(td->op->compare_struct(td, st, back) == 0);
			ASN_STRUCT_FREE(*td, back);
			assert(encodes(ATS_BASIC_XER, td, st));
			assert(encodes(ATS_JER, td, st));
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(made > least);
}

int
main(void) {
	check_values();
	check_invalid_values();
	check_subtypes();
	check_frame();
	check_constructed();
	check_table();
	check_compare();

	check_random(&asn_DEF_AnyTime, 250);
	check_random(&asn_DEF_Dates, 100);
	check_random(&asn_DEF_Hours, 100);
	check_random(&asn_DEF_Minutes, 100);
	check_random(&asn_DEF_Spans, 100);
	check_random(&asn_DEF_Zones, 100);
	check_random(&asn_DEF_Ends, 100);
	check_random(&asn_DEF_Open, 100);
	check_random(&asn_DEF_NotInterval, 100);
	check_random(&asn_DEF_NotDates, 100);
	check_random(&asn_DEF_Recur, 100);
	check_random(&asn_DEF_Points, 100);
	check_random(&asn_DEF_Early, 100);
	check_random(&asn_DEF_Late24, 100);
	check_random(&asn_DEF_Whole, 100);
	check_random(&asn_DEF_Fixed, 100);
	check_random(&asn_DEF_Contained, 100);
	check_random(&asn_DEF_Late, 100);
	check_random(&asn_DEF_Frame, 100);
	check_random(&asn_DEF_Pick, 100);
	check_random(&asn_DEF_Times, 100);
	check_random(&asn_DEF_Msg, 100);
	return 0;
}
