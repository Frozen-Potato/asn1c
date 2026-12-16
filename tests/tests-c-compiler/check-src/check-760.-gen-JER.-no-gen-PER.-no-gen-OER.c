#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Day.h>
#include <Clock.h>
#include <Stamp.h>
#include <Span.h>
#include <Implicit.h>
#include <Explicit.h>
#include <Times.h>
#include <Pick.h>
#include <Days.h>
#include <Record.h>
#include <Holidays.h>
#include <Holiday2.h>
#include <Morning.h>
#include <NotNewYear.h>
#include <Extensible.h>
#include <Weeks.h>
#include <Far.h>
#include <Frame.h>
#include <Inner.h>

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

static void
set(OCTET_STRING_t *st, const char *s) {
	assert(OCTET_STRING_fromString(st, s) == 0);
}

/*
 * A primitive value: BER of the notation `value` is `ber` (X.690 8.26), its
 * decoding is the notation `decoded`, DER is `der`.
 */
static void
check_value(const asn_TYPE_descriptor_t *td, const char *value,
            const char *ber, size_t ber_len, const char *decoded) {
	OCTET_STRING_t v;
	OCTET_STRING_t *d = 0;
	size_t n, i;
	int j;

	memset(&v, 0, sizeof(v));
	set(&v, value);
	n = encode(ATS_DER, td, &v);
	assert(n == ber_len && memcmp(out, ber, n) == 0);

	assert(decode(ATS_BER, td, (void **)&d, ber, ber_len) == RC_OK);
	assert(has(d, decoded));
	assert(td->op->compare_struct(td, &v, d) == 0);
	ASN_STRUCT_FREE(*td, d);

	/* every truncation asks for more, or fails */
	for(i = 0; i < ber_len; i++) {
		unsigned char *cut = malloc(i ? i : 1);
		memcpy(cut, ber, i);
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
			if(decode(ATS_BER, td, (void **)&d, bad, ber_len) == RC_OK)
				assert(encodes(ATS_DER, td, d));
			ASN_STRUCT_FREE(*td, d);
			free(bad);
		}
	}
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &v);
}

static void
check_refused(const asn_TYPE_descriptor_t *td, const char *ber,
              size_t ber_len) {
	OCTET_STRING_t *d = 0;
	assert(decode(ATS_BER, td, (void **)&d, ber, ber_len) == RC_FAIL);
	ASN_STRUCT_FREE(*td, d);
}

/* XER, CXER and JER of a value */
static void
check_text(const asn_TYPE_descriptor_t *td, const char *value,
           const char *canonical) {
	OCTET_STRING_t v;
	OCTET_STRING_t *d = 0;
	char expect[256];
	size_t n;

	memset(&v, 0, sizeof(v));
	set(&v, value);

	n = encode(ATS_BASIC_XER, td, &v);
	snprintf(expect, sizeof(expect), "<%s>%s</%s>\n", td->xml_tag, value,
		td->xml_tag);
	assert(strcmp((char *)out, expect) == 0);
	assert(decode(ATS_BASIC_XER, td, (void **)&d, expect, strlen(expect))
		== RC_OK);
	assert(has(d, value));
	ASN_STRUCT_FREE(*td, d);

	n = encode(ATS_CANONICAL_XER, td, &v);
	snprintf(expect, sizeof(expect), "<%s>%s</%s>", td->xml_tag, canonical,
		td->xml_tag);
	assert(strcmp((char *)out, expect) == 0);

	n = encode(ATS_JER, td, &v);
	snprintf(expect, sizeof(expect), "\"%s\"", value);
	assert(strcmp((char *)out, expect) == 0);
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
	char text[256];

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
	snprintf(text, sizeof(text), "\"%s\"", value);
	assert(decode(ATS_JER, td, (void **)&d, text, strlen(text)) != RC_OK);
	ASN_STRUCT_FREE(*td, d);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &v);
}

static int
in_subtype(const asn_TYPE_descriptor_t *td, const char *value) {
	OCTET_STRING_t v;
	int ok;

	memset(&v, 0, sizeof(v));
	set(&v, value);
	ok = asn_check_constraints(td, &v, 0, 0) == 0;
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &v);
	return ok;
}

#define	BYTES(s)	s, sizeof(s) - 1

static void
check_values(void) {
	/* X.690 8.26.2 - 8.26.5 and the UNIVERSAL tags 31 to 34 */
	check_value(&asn_DEF_Day, "1985-04-12",
		BYTES("\x1f\x1f\x08" "19850412"), "1985-04-12");
	check_value(&asn_DEF_Clock, "15:27:46",
		BYTES("\x1f\x20\x06" "152746"), "15:27:46");
	check_value(&asn_DEF_Clock, "24:00:00",
		BYTES("\x1f\x20\x06" "240000"), "24:00:00");
	check_value(&asn_DEF_Clock, "23:59:60",
		BYTES("\x1f\x20\x06" "235960"), "23:59:60");
	check_value(&asn_DEF_Stamp, "1985-04-12T10:15:30",
		BYTES("\x1f\x21\x0e" "19850412101530"), "1985-04-12T10:15:30");
	check_value(&asn_DEF_Span, "P1Y6M",
		BYTES("\x1f\x22\x04" "1Y6M"), "P1Y6M");
	/* X.690 11.9.1 d): DER leaves out the zero components but the last */
	check_value(&asn_DEF_Span, "P0Y29M0DT0H0M0S",
		BYTES("\x1f\x22\x06" "29MT0S"), "P29MT0S");
	/* X.690 11.9.1 a) */
	check_value(&asn_DEF_Span, "PT0,5S",
		BYTES("\x1f\x22\x05" "T0.5S"), "PT0.5S");
	check_value(&asn_DEF_Span, "P29M0D",
		BYTES("\x1f\x22\x05" "29M0D"), "P29M0D");
	check_value(&asn_DEF_Span, "P2W", BYTES("\x1f\x22\x02" "2W"), "P2W");
	check_value(&asn_DEF_Implicit, "1985-04-12",
		BYTES("\x80\x08" "19850412"), "1985-04-12");
	check_value(&asn_DEF_Explicit, "P1Y6M",
		BYTES("\xa1\x07\x1f\x22\x04" "1Y6M"), "P1Y6M");

	/* contents as written are accepted by BER */
	{
		OCTET_STRING_t *d = 0;
		assert(decode(ATS_BER, &asn_DEF_Span, (void **)&d,
			BYTES("\x1f\x22\x06" "0Y1,5M")) == RC_OK);
		assert(has(d, "P0Y1,5M"));
		ASN_STRUCT_FREE(asn_DEF_Span, d);
	}
	/* too short, too long, not the characters, not a date */
	check_refused(&asn_DEF_Day, BYTES("\x1f\x1f\x07" "1985041"));
	check_refused(&asn_DEF_Day, BYTES("\x1f\x1f\x09" "198504120"));
	check_refused(&asn_DEF_Day, BYTES("\x1f\x1f\x0a" "1985-04-12"));
	check_refused(&asn_DEF_Day, BYTES("\x1f\x1f\x08" "19850230"));
	check_refused(&asn_DEF_Day, BYTES("\x1f\x1f\x00"));
	check_refused(&asn_DEF_Clock, BYTES("\x1f\x20\x06" "240001"));
	check_refused(&asn_DEF_Stamp, BYTES("\x1f\x21\x08" "19850412"));
	check_refused(&asn_DEF_Span, BYTES("\x1f\x22\x00"));
	check_refused(&asn_DEF_Span, BYTES("\x1f\x22\x01" "T"));
	check_refused(&asn_DEF_Span, BYTES("\x1f\x22\x03" "P1Y"));
	/* the constructed form (X.690 8.26.1) */
	check_refused(&asn_DEF_Day,
		BYTES("\x3f\x1f\x0a\x04\x08" "19850412"));

	check_text(&asn_DEF_Day, "1985-04-12", "1985-04-12");
	check_text(&asn_DEF_Clock, "24:00:00", "24:00:00");
	check_text(&asn_DEF_Stamp, "2024-02-29T23:59:60",
		"2024-02-29T23:59:60");
	/* X.693 9.13 */
	check_text(&asn_DEF_Span, "P0Y29M0DT0,50S", "P29MT0.50S");
	check_text(&asn_DEF_Span, "PT1234567890123456789012345678901234567890S",
		"PT1234567890123456789012345678901234567890S");

	check_invalid(&asn_DEF_Day, "1900-02-29");
	check_invalid(&asn_DEF_Day, "1581-12-31");
	check_invalid(&asn_DEF_Day, "2023-02-29");
	check_invalid(&asn_DEF_Day, "1985-4-12");
	check_invalid(&asn_DEF_Clock, "24:00:01");
	check_invalid(&asn_DEF_Clock, "12:00:61");
	check_invalid(&asn_DEF_Clock, "12:00:00Z");
	check_invalid(&asn_DEF_Stamp, "1985-04-12t10:15:30");
	check_invalid(&asn_DEF_Span, "P");
	check_invalid(&asn_DEF_Span, "PT");
	check_invalid(&asn_DEF_Span, "P1W2D");
	check_invalid(&asn_DEF_Span, "P01Y");
	check_invalid(&asn_DEF_Span, "P1.5Y2M");
	check_invalid(&asn_DEF_Span, "P1D1Y");
	check_invalid(&asn_DEF_Span, "p1y");
	assert(in_subtype(&asn_DEF_Day, "2000-02-29"));
	assert(in_subtype(&asn_DEF_Day, "2024-02-29"));
	assert(in_subtype(&asn_DEF_Span, "P0D"));
	assert(in_subtype(&asn_DEF_Span, "P1Y2M3DT4H5M6,7S"));
}

static void
check_subtypes(void) {
	assert(in_subtype(&asn_DEF_Holidays, "2000-02-29"));
	assert(in_subtype(&asn_DEF_Holidays, "1582-01-01"));
	assert(in_subtype(&asn_DEF_Holidays, "1900-12-31"));
	assert(!in_subtype(&asn_DEF_Holidays, "1901-01-01"));
	assert(!in_subtype(&asn_DEF_Holidays, "2000-03-01"));
	assert(in_subtype(&asn_DEF_Holiday2, "2024-02-29"));
	assert(!in_subtype(&asn_DEF_Holiday2, "1600-01-01"));
	assert(!in_subtype(&asn_DEF_Holiday2, "2001-01-01"));
	assert(!in_subtype(&asn_DEF_Morning, "09:00:00"));
	assert(in_subtype(&asn_DEF_Morning, "09:00:01"));
	assert(in_subtype(&asn_DEF_Morning, "09:59:60"));
	assert(!in_subtype(&asn_DEF_Morning, "10:00:00"));
	assert(!in_subtype(&asn_DEF_NotNewYear, "2000-01-01"));
	assert(in_subtype(&asn_DEF_NotNewYear, "2000-01-02"));
	assert(!in_subtype(&asn_DEF_NotNewYear, "2000-02-30"));
	/* an extensible subtype: a decoder may get any value of the type */
	assert(in_subtype(&asn_DEF_Extensible, "2001-01-01"));
	assert(!in_subtype(&asn_DEF_Extensible, "2001-13-01"));
	assert(in_subtype(&asn_DEF_Weeks, "P1W"));
	assert(in_subtype(&asn_DEF_Weeks, "P4W"));
	assert(!in_subtype(&asn_DEF_Weeks, "P5W"));
	assert(!in_subtype(&asn_DEF_Weeks, "P7D"));
	assert(!in_subtype(&asn_DEF_Weeks, "P1,0W"));
	assert(in_subtype(&asn_DEF_Far, "1999-01-01T00:00:00"));
	assert(in_subtype(&asn_DEF_Far, "2000-01-01T24:00:00"));
	assert(!in_subtype(&asn_DEF_Far, "2000-01-02T00:00:00"));
	assert(in_subtype(&asn_DEF_Far, "2100-01-01T00:00:00"));
}

static void
check_record(void) {
	Record_t r;
	Record_t *d = 0;
	static const char empty[] = "\x30\x00";
	size_t n;

	memset(&r, 0, sizeof(r));
	r.a = calloc(1, sizeof(*r.a));
	r.b = calloc(1, sizeof(*r.b));
	set(r.a, "2000-02-29");
	set(r.b, "P0Y29M0D");	/* the DEFAULT "P29M0D" in other words */
	assert(asn_check_constraints(&asn_DEF_Record, &r, 0, 0) == 0);
	n = encode(ATS_DER, &asn_DEF_Record, &r);
	assert(n == 2 && memcmp(out, empty, 2) == 0);

	set(r.b, "P29M");	/* another abstract value (X.680 38.3.6.14) */
	n = encode(ATS_DER, &asn_DEF_Record, &r);
	assert(n == 10
	       && memcmp(out, "\x30\x08\xa1\x06\x1f\x22\x03" "29M", n) == 0);

	assert(decode(ATS_BER, &asn_DEF_Record, (void **)&d, empty, 2)
		== RC_OK);
	assert(asn_DEF_Record.op->compare_struct(&asn_DEF_Record, d, d) == 0);
	encode(ATS_BASIC_XER, &asn_DEF_Record, d);
	assert(strstr((char *)out, "<a>2000-02-29</a>"));
	assert(strstr((char *)out, "<b>P29M0D</b>"));
	ASN_STRUCT_FREE(asn_DEF_Record, d);

	r.s = calloc(1, sizeof(*r.s));
	set(r.s, "PT2M0.000S");
	assert(asn_check_constraints(&asn_DEF_Record, &r, 0, 0) == 0);
	set(r.s, "PT2M59,000S");
	assert(asn_check_constraints(&asn_DEF_Record, &r, 0, 0) == 0);
	set(r.s, "PT2M59.001S");
	assert(asn_check_constraints(&asn_DEF_Record, &r, 0, 0) != 0);
	set(r.s, "PT3M1.000S");
	assert(asn_check_constraints(&asn_DEF_Record, &r, 0, 0) != 0);
	set(r.s, "PT2M1.00S");
	assert(asn_check_constraints(&asn_DEF_Record, &r, 0, 0) != 0);
	set(r.s, "PT2M1.000S");
	r.r = calloc(1, sizeof(*r.r));
	set(r.r, "2001-01-01");
	assert(asn_check_constraints(&asn_DEF_Record, &r, 0, 0) != 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Record, &r);
}

static void
check_constructed(void) {
	Times_t t;
	Times_t *td = 0;
	Pick_t p;
	Pick_t *pd = 0;
	Days_t days;
	Days_t *dd = 0;
	Day_t *day;
	static const char times[] = "\x31\x2f\x01\x01\xff"
		"\x1f\x1f\x08" "19850412"
		"\x1f\x20\x06" "152746"
		"\x1f\x21\x0e" "19850412101530"
		"\x1f\x22\x04" "1Y6M";
	static const char list[] = "\x30\x16\x1f\x1f\x08" "19850412"
		"\x1f\x1f\x08" "20000229";
	size_t n;

	/* X.680 8.6: BOOLEAN (1), then the tags 31 to 34 */
	memset(&t, 0, sizeof(t));
	t.b = 1;
	set(&t.d, "1985-04-12");
	set(&t.t, "15:27:46");
	set(&t.dt, "1985-04-12T10:15:30");
	set(&t.du, "P1Y6M");
	n = encode(ATS_DER, &asn_DEF_Times, &t);
	assert(n == sizeof(times) - 1 && memcmp(out, times, n) == 0);
	assert(decode(ATS_BER, &asn_DEF_Times, (void **)&td, times, n)
		== RC_OK);
	assert(asn_DEF_Times.op->compare_struct(&asn_DEF_Times, &t, td) == 0);
	encode(ATS_JER, &asn_DEF_Times, td);
	n = strlen((char *)out);
	{
		char *copy = strdup((char *)out);
		Times_t *j = 0;
		assert(decode(ATS_JER, &asn_DEF_Times, (void **)&j, copy, n)
			== RC_OK);
		assert(asn_DEF_Times.op->compare_struct(&asn_DEF_Times, &t, j)
			== 0);
		ASN_STRUCT_FREE(asn_DEF_Times, j);
		free(copy);
	}
	ASN_STRUCT_FREE(asn_DEF_Times, td);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Times, &t);

	memset(&p, 0, sizeof(p));
	p.present = Pick_PR_d;
	set(&p.choice.d, "1985-04-12");
	n = encode(ATS_DER, &asn_DEF_Pick, &p);
	assert(n == 11 && memcmp(out, "\x1f\x1f\x08" "19850412", n) == 0);
	assert(decode(ATS_BER, &asn_DEF_Pick, (void **)&pd,
		"\x1f\x22\x02" "2W", 5) == RC_OK);
	assert(pd->present == Pick_PR_du && has(&pd->choice.du, "P2W"));
	ASN_STRUCT_FREE(asn_DEF_Pick, pd);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Pick, &p);

	memset(&days, 0, sizeof(days));
	day = calloc(1, sizeof(*day));
	set(day, "1985-04-12");
	assert(ASN_SEQUENCE_ADD(&days.list, day) == 0);
	day = calloc(1, sizeof(*day));
	set(day, "2000-02-29");
	assert(ASN_SEQUENCE_ADD(&days.list, day) == 0);
	n = encode(ATS_DER, &asn_DEF_Days, &days);
	assert(n == sizeof(list) - 1 && memcmp(out, list, n) == 0);
	assert(decode(ATS_BER, &asn_DEF_Days, (void **)&dd, list, n) == RC_OK);
	assert(asn_DEF_Days.op->compare_struct(&asn_DEF_Days, &days, dd) == 0);
	encode(ATS_BASIC_XER, &asn_DEF_Days, dd);
	assert(strstr((char *)out, "<DATE>2000-02-29</DATE>"));
	asn_fprint(stderr, &asn_DEF_Days, dd);
	ASN_STRUCT_FREE(asn_DEF_Days, dd);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Days, &days);
}

/* A DATE identifier of an object set */
static void
check_table(void) {
	static const char frame[] = "\x30\x12\xa0\x0b\x1f\x1f\x08" "20000229"
		"\xa1\x03\x02\x01\x07";
	Frame_t *f = 0;
	static const char other[] = "\x30\x12\xa0\x0b\x1f\x1f\x08" "20000301"
		"\xa1\x03\x02\x01\x07";
	size_t n;

	n = sizeof(frame) - 1;
	frame[1] == 0x12 ? (void)0 : abort();
	assert(decode(ATS_BER, &asn_DEF_Frame, (void **)&f, frame, n) == RC_OK);
	assert(f->body.present != 0);
	assert(asn_check_constraints(&asn_DEF_Frame, f, 0, 0) == 0);
	assert(encode(ATS_DER, &asn_DEF_Frame, f) == n
	       && memcmp(out, frame, n) == 0);
	ASN_STRUCT_FREE(asn_DEF_Frame, f);
	/* no object of the set has this identifier */
	f = 0;
	assert(decode(ATS_BER, &asn_DEF_Frame, (void **)&f, other, n) != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_Frame, f);
}

static void
check_compare(void) {
	OCTET_STRING_t a, b;
	const asn_TYPE_descriptor_t *td = &asn_DEF_Span;

	memset(&a, 0, sizeof(a));
	memset(&b, 0, sizeof(b));
	set(&a, "PT0,5S");
	set(&b, "PT0.5S");
	assert(td->op->compare_struct(td, &a, &b) == 0);
	set(&a, "P29M0D");
	set(&b, "P29M");
	assert(td->op->compare_struct(td, &a, &b) != 0);
	set(&a, "P0Y29M0DT0H0.00M");
	set(&b, "P29MT0.00M");
	assert(td->op->compare_struct(td, &a, &b) == 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &a);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &b);
}

static void
check_random(const asn_TYPE_descriptor_t *td) {
	int i, made = 0;

	for(i = 0; i < 300; i++) {
		void *st = 0;
		if(asn_random_fill(td, &st, 100) == 0) {
			made++;
			assert(asn_check_constraints(td, st, 0, 0) == 0);
			assert(encodes(ATS_DER, td, st));
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(made > 100);
}

static void
check_inner(void) {
    Inner_t v;
    char err[256];
    size_t errlen = sizeof(err);

    memset(&v, 0, sizeof(v));
    assert(OCTET_STRING_fromString(&v.a, "2000-05-05") == 0);
    assert(asn_check_constraints(&asn_DEF_Inner, &v, err, &errlen) == 0);
    assert(OCTET_STRING_fromString(&v.a, "2001-05-05") == 0);
    errlen = sizeof(err);
    assert(asn_check_constraints(&asn_DEF_Inner, &v, err, &errlen) == -1);
    ASN_STRUCT_RESET(asn_DEF_Inner, &v);
}

int
main(void) {
	check_values();
	check_subtypes();
	check_record();
	check_constructed();
	check_table();
	check_compare();

	check_random(&asn_DEF_Day);
	check_random(&asn_DEF_Clock);
	check_random(&asn_DEF_Stamp);
	check_random(&asn_DEF_Span);
	check_random(&asn_DEF_Holidays);
	check_random(&asn_DEF_Holiday2);
	check_random(&asn_DEF_Morning);
	check_random(&asn_DEF_NotNewYear);
	check_random(&asn_DEF_Weeks);
	check_random(&asn_DEF_Far);
	check_random(&asn_DEF_Record);
	check_random(&asn_DEF_Times);
	check_random(&asn_DEF_Frame);
	return 0;
}
