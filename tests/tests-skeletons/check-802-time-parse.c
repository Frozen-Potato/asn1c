/*
 * The notation of TIME (X.680 38, Tables 6 and 7), its properties and
 * settings, the SETTINGS constraint (51.10), the order of time points
 * (51.12) and the sample values: asn_time_parse.c
 */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <asn_time_parse.h>

/* An exact copy of the text: a read past the end is seen by the sanitizers */
static char *
copy(const char *s, size_t len) {
    char *c = malloc(len ? len : 1);
    assert(c);
    memcpy(c, s, len);
    return c;
}

static int
parse(const char *s, asn_time_value_t *v) {
    size_t len = strlen(s);
    char *c = copy(s, len);
    int ret = asn_time_value_parse(c, len, v);
    free(c);
    return ret;
}

/* The settings the notation has: "Basic Date Year Time Local Itype SEpoint Recur Midnight" */
static void
valid(const char *s, const char *canonical, const char *settings) {
    asn_time_value_t v;
    asn_time_settings_t st;
    char out[256];
    char text[128] = "";
    size_t len = strlen(s);
    char *c;
    int n, p;

    if(parse(s, &v)) { fprintf(stderr, "%s: refused\n", s); abort(); }
    asn_time_value_settings(&v, &st);
    for(p = 0; p < ASN_TIMEP_COUNT; p++) {
        char one[40];
        if(st.n[p]) sprintf(one, "%s%d.%d", p ? " " : "", st.v[p], (int)st.n[p]);
        else sprintf(one, "%s%d", p ? " " : "", st.v[p]);
        strcat(text, one);
    }
    if(strcmp(text, settings)) {
        fprintf(stderr, "%s: settings %s, not %s\n", s, text, settings);
        abort();
    }
    c = copy(s, len);
    n = asn_time_canonical(ASN_TIME_ANY, c, len, out);
    free(c);
    assert(n >= 0 && (size_t)n <= len);
    out[n] = 0;
    if(strcmp(out, canonical)) {
        fprintf(stderr, "%s: canonical %s, not %s\n", s, out, canonical);
        abort();
    }
    /* the canonical notation is a value, with the same settings */
    {
        asn_time_value_t w;
        asn_time_settings_t sw;
        assert(parse(out, &w) == 0);
        asn_time_value_settings(&w, &sw);
        assert(!memcmp(&st, &sw, sizeof(st)) || st.v[ASN_TIMEP_TIME] != sw.v[ASN_TIMEP_TIME]);
        n = asn_time_canonical(ASN_TIME_ANY, out, strlen(out), text);
        assert(n >= 0 && !memcmp(text, out, (size_t)n) && (size_t)n == strlen(out));
    }
    /* no prefix is a value of its own unless it is one (no read past the end) */
    for(n = 0; (size_t)n < len; n++) {
        c = copy(s, (size_t)n);
        (void)asn_time_value_parse(c, (size_t)n, &v);
        free(c);
    }
}

static void
invalid(const char *s) {
    asn_time_value_t v;
    char out[256];
    if(parse(s, &v) == 0) {
        fprintf(stderr, "%s is accepted\n", s);
        abort();
    }
    assert(asn_time_canonical(ASN_TIME_ANY, s, strlen(s), out) < 0);
}

static void
check_notation(void) {
    /* the settings are, in this order: Basic Date Year Time Local-or-UTC
     * Interval-type SE-point Recurrence Midnight; a number after a dot
     * is the n of Ln, HFn, Rn */
    /* X.680 G.3 */
    valid("1985-04-12", "1985-04-12", "1 4 1 0 0 0 0 0 0");
    valid("1985-102", "1985-102", "1 5 1 0 0 0 0 0 0");
    valid("1985-W15-5", "1985-W15-5", "1 7 1 0 0 0 0 0 0");
    valid("1985-W15", "1985-W15", "1 6 1 0 0 0 0 0 0");
    valid("1985-04", "1985-04", "1 3 1 0 0 0 0 0 0");
    valid("1985", "1985", "1 2 1 0 0 0 0 0 0");
    valid("+11985-04-12", "+11985-04-12", "1 4 4.5 0 0 0 0 0 0");
    valid("-0002-04-12", "-0002-04-12", "1 4 3 0 0 0 0 0 0");
    valid("19C", "19C", "1 1 1 0 0 0 0 0 0");
    valid("14C", "14C", "1 1 2 0 0 0 0 0 0");
    valid("1581-12-31", "1581-12-31", "1 4 2 0 0 0 0 0 0");
    valid("0000-01-01", "0000-01-01", "1 4 2 0 0 0 0 0 0");
    valid("-99C", "-99C", "1 1 3 0 0 0 0 0 0");
    valid("+123C", "+123C", "1 1 4.5 0 0 0 0 0 0");
    valid("-1234567C", "-1234567C", "1 1 4.9 0 0 0 0 0 0");
    valid("15:27:46", "15:27:46", "2 0 0 3 1 0 0 0 0");
    valid("15:28", "15:28", "2 0 0 2 1 0 0 0 0");
    valid("15", "15", "2 0 0 1 1 0 0 0 0");
    valid("15:27:35,5", "15:27:35.5", "2 0 0 6.1 1 0 0 0 0");
    valid("15:27,25", "15:27.25", "2 0 0 5.2 1 0 0 0 0");
    valid("15,125", "15.125", "2 0 0 4.3 1 0 0 0 0");
    valid("23:20:30Z", "23:20:30Z", "2 0 0 3 2 0 0 0 0");
    valid("23Z", "23Z", "2 0 0 1 2 0 0 0 0");
    valid("15:27:46+01:00", "15:27:46+01", "2 0 0 3 3 0 0 0 0");
    valid("15:27:46+01", "15:27:46+01", "2 0 0 3 3 0 0 0 0");
    valid("15:27:46-05:00", "15:27:46-05", "2 0 0 3 3 0 0 0 0");
    valid("15:27:46+05:30", "15:27:46+05:30", "2 0 0 3 3 0 0 0 0");
    valid("15:27:46+00:00", "15:27:46+00", "2 0 0 3 3 0 0 0 0");
    valid("15:27:46-15:00", "15:27:46-15", "2 0 0 3 3 0 0 0 0");
    valid("15:27:46+15:00", "15:27:46+15", "2 0 0 3 3 0 0 0 0");
    valid("23:59:60", "23:59:60", "2 0 0 3 1 0 0 0 0");
    valid("00:00:00", "00:00:00", "2 0 0 3 1 0 0 0 1");
    valid("24:00:00", "24:00:00", "2 0 0 3 1 0 0 0 2");
    valid("24:00", "24:00", "2 0 0 2 1 0 0 0 2");
    valid("24", "24", "2 0 0 1 1 0 0 0 2");
    valid("00,000", "00.000", "2 0 0 4.3 1 0 0 0 1");
    valid("24:00:00Z", "24:00:00Z", "2 0 0 3 2 0 0 0 2");
    valid("00:00:00+01:00", "00:00:00+01", "2 0 0 3 3 0 0 0 1");
    valid("00:01:00", "00:01:00", "2 0 0 3 1 0 0 0 0");
    valid("1985-04-12T10:15:30", "1985-04-12T10:15:30", "3 4 1 3 1 0 0 0 0");
    valid("1985-04-01T01:30:00+02:00", "1985-04-01T01:30:00+02", "3 4 1 3 3 0 0 0 0");
    valid("1985-102T23:50:30Z", "1985-102T23:50:30Z", "3 5 1 3 2 0 0 0 0");
    valid("1985-W14-5T23:50:30", "1985-W14-5T23:50:30", "3 7 1 3 1 0 0 0 0");
    valid("1985-04-12T24:00:00", "1985-04-12T24:00:00", "3 4 1 3 1 0 0 0 2");
    valid("1985-04-12T10", "1985-04-12T10", "3 4 1 1 1 0 0 0 0");
    valid("-0002-04-12T00:00:00", "-0002-04-12T00:00:00", "3 4 3 3 1 0 0 0 1");
    valid("1985-04-12T23:20:50/1985-06-25T10:30:00",
          "1985-04-12T23:20:50/1985-06-25T10:30:00", "4 4 1 3 1 1 3 0 0");
    valid("1985-04-12T12:30:00+02:00/1985-04-12T13:30:00+02:00",
          "1985-04-12T12:30:00+02/1985-04-12T13:30:00", "4 4 1 3 3 1 3 0 0");
    valid("1985-04-12T12:30:00+02:00/1985-04-12T13:30:00",
          "1985-04-12T12:30:00+02/1985-04-12T13:30:00", "4 4 1 3 3 1 3 0 0");
    valid("1985-04-12T12:30:00+02:00/1985-04-12T13:30:00+03:00",
          "1985-04-12T12:30:00+02/1985-04-12T13:30:00+03", "4 4 1 3 3 1 3 0 0");
    valid("1985-04-12/1985-06-25", "1985-04-12/1985-06-25", "4 4 1 0 0 1 1 0 0");
    valid("10:00/24:00", "10:00/24:00", "4 0 0 2 1 1 2 0 2");
    valid("00:00/24:00", "00:00/24:00", "4 0 0 2 1 1 2 0 3");
    valid("1581-01-01/1500-01-01", "1581-01-01/1500-01-01", "4 4 2 0 0 1 1 0 0");
    valid("00:00/12:00", "00:00/12:00", "4 0 0 2 1 1 2 0 1");
    valid("1500-01-01/1501-01-01", "1500-01-01/1501-01-01", "4 4 2 0 0 1 1 0 0");
    valid("P2Y10M15DT10H20M30S", "P2Y10M15DT10H20M30S", "4 0 0 0 0 2 0 0 0");
    valid("P0Y29M0DT0H0,00M", "P29MT0.00M", "4 0 0 0 0 2 0 0 0");
    valid("1985-04-12T23:20:00/P1Y2M15DT12H", "1985-04-12T23:20:00/P1Y2M15DT12H",
          "4 4 1 3 1 3 3 0 0");
    valid("1985-04-12T23:20:00/P0Y2M0DT12H", "1985-04-12T23:20:00/P2MT12H",
          "4 4 1 3 1 3 3 0 0");
    valid("P1Y2M15DT12H/1985-04-12T23:20:00", "P1Y2M15DT12H/1985-04-12T23:20:00",
          "4 4 1 3 1 4 3 0 0");
    valid("R15/P2Y10M15DT10H20M30S", "R15/P2Y10M15DT10H20M30S", "5 0 0 0 0 2 0 2.2 0");
    valid("R/P2Y15DT10H20M30S", "R/P2Y15DT10H20M30S", "5 0 0 0 0 2 0 1 0");
    valid("R2/P1Y6M", "R2/P1Y6M", "5 0 0 0 0 2 0 2.1 0");
    valid("R0/P1Y6M", "R0/P1Y6M", "5 0 0 0 0 2 0 2.1 0");
    valid("R123456789012345678901234567890/P1D",
          "R123456789012345678901234567890/P1D", "5 0 0 0 0 2 0 2.30 0");
    valid("R/P1Y2M15DT12H/1985-04-12T23:20:50", "R/P1Y2M15DT12H/1985-04-12T23:20:50",
          "5 4 1 3 1 4 3 1 0");
    valid("R5/1985-04-12/1985-06-25", "R5/1985-04-12/1985-06-25", "5 4 1 0 0 1 1 2.1 0");
    /* the decimal fraction of a time and of a duration, as long as it is */
    valid("12:00:00,12345678901234567890", "12:00:00.12345678901234567890",
          "2 0 0 6.20 1 0 0 0 0");
    valid("PT0,000000000000000000000000000001S", "PT0.000000000000000000000000000001S",
          "4 0 0 0 0 2 0 0 0");
    valid("+99999999999999999999999999999999-12-31", "+99999999999999999999999999999999-12-31",
          "1 4 4.32 0 0 0 0 0 0");
    /* calendars: leap years of every kind of year, weeks, ordinal days */
    valid("2000-02-29", "2000-02-29", "1 4 1 0 0 0 0 0 0");
    valid("2024-02-29", "2024-02-29", "1 4 1 0 0 0 0 0 0");
    valid("1600-02-29", "1600-02-29", "1 4 1 0 0 0 0 0 0");
    valid("0000-02-29", "0000-02-29", "1 4 2 0 0 0 0 0 0");
    valid("-0004-02-29", "-0004-02-29", "1 4 3 0 0 0 0 0 0");
    valid("-0400-02-29", "-0400-02-29", "1 4 3 0 0 0 0 0 0");
    valid("+10000-02-29", "+10000-02-29", "1 4 4.5 0 0 0 0 0 0");
    valid("-10004-02-29", "-10004-02-29", "1 4 4.5 0 0 0 0 0 0");
    valid("+10400-02-29", "+10400-02-29", "1 4 4.5 0 0 0 0 0 0");
    valid("2000-366", "2000-366", "1 5 1 0 0 0 0 0 0");
    valid("2015-W53", "2015-W53", "1 6 1 0 0 0 0 0 0");
    valid("2020-W53-7", "2020-W53-7", "1 7 1 0 0 0 0 0 0");
    valid("1985-W52-7", "1985-W52-7", "1 7 1 0 0 0 0 0 0");
    valid("0004-W53", "0004-W53", "1 6 2 0 0 0 0 0 0");
    valid("0404-W53", "0404-W53", "1 6 2 0 0 0 0 0 0");
    valid("-0002-W53", "-0002-W53", "1 6 3 0 0 0 0 0 0");
    valid("-0007-W52", "-0007-W52", "1 6 3 0 0 0 0 0 0");
    valid("+10000-W52", "+10000-W52", "1 6 4.5 0 0 0 0 0 0");

    /* ISO 8601 4.3.3 c): no time of day after a date of reduced accuracy */
    invalid("19CT12");
    invalid("1985T10:15");
    invalid("1985-04T10:15");
    invalid("1985-W15T10:15");
    invalid("1985-04-12T10:15/1985-04T10:15");
    /* one setting for both points of an interval (Table 6 NOTEs, 38.2.1) */
    invalid("1500-01-01/1600-01-01");
    invalid("1581-01-01/1582-01-01");     /* Proleptic and Basic */
    invalid("-0002-01-01/1985-01-01");
    invalid("1985-01-01/+11985-01-01");
    invalid("1985-04-12/1985-W15");       /* Date */
    invalid("1985-04-12/1985-04");
    invalid("10:00/10:00:30");            /* Time */
    invalid("10:00:00,5/10:00:00,55");    /* fraction digits */
    invalid("10:00:00Z/10:00:00");        /* Local-or-UTC */
    invalid("10:00:00Z/10:00:00+01");
    invalid("1985-04-12T10:00/1985-04-13");
    invalid("14C/1985-01-01");
    invalid("");
    invalid("x");
    invalid("1985-02-29");
    invalid("1900-02-29");
    invalid("2100-02-29");
    invalid("-0001-02-29");
    invalid("-0100-02-29");
    invalid("+10100-02-29");
    invalid("1985-13-01");
    invalid("1985-04-31");
    invalid("1985-00-10");
    invalid("1985-04-00");
    invalid("1985-W00");
    invalid("1985-W53");
    invalid("1985-W54");
    invalid("-0001-W53");
    invalid("0400-W53");
    invalid("1985-W15-0");
    invalid("1985-W15-8");
    invalid("1985-000");
    invalid("1985-366");
    invalid("2100-366");
    invalid("1985-W5");
    invalid("1985-4-12");
    invalid("19850412");
    invalid("198-04-12");
    invalid("+1985-04-12");
    invalid("+01985-04-12");
    invalid("-0000-04-12");
    invalid("+012345-04-12");
    invalid("-012C");
    invalid("1985C");
    invalid("+19C");
    invalid("-00C");
    invalid("+012C");
    invalid("24:00:01");
    invalid("24:01");
    invalid("24,5");
    invalid("24:00:00,1");
    invalid("25:00:00");
    invalid("12:60");
    invalid("12:00:61");
    invalid("12:00:");
    invalid("12:0");
    invalid("12,");
    invalid("12.");
    invalid("12:00,");
    invalid("23:20:30z");
    invalid("15:27:46+16");
    invalid("15:27:46+15:01");
    invalid("15:27:46-15:30");
    invalid("15:27:46-00");
    invalid("15:27:46-00:00");
    invalid("15:27:46+1");
    invalid("15:27:46+01:");
    invalid("15:27:46+01:0");
    invalid("15:27:46+01:60");
    invalid("15:27:46+0100");
    invalid("15:27:46Z+01");
    invalid("15:27:46+01Z");
    invalid("15:27:46 ");
    invalid("1985-04-12Z");
    invalid("1985-04-12+01");
    invalid("T15:27:46");
    invalid("1985-04-12T");
    invalid("1985-04-12t10:15");
    invalid("1985-04-12 10:15");
    invalid("1985-04-12T10:15:30/10:15:30");
    invalid("1985-04-12/10:15");
    invalid("1985-04-12T12:30:00+02:00/1985-04-12T13:30:00Z");
    invalid("1985-04-12T12:30:00Z/1985-04-12T13:30:00");
    invalid("1985-04-12T12:30:00/1985-04-12T13:30:00+02:00");
    invalid("1985-04-12T12:30:00,5/1985-04-12T13:30:00");
    invalid("1985-04-12/1985-102");
    invalid("1985-04-12/1985-04");
    invalid("+11985-04-12/1985-04-12");
    invalid("+11985-04-12/+111985-04-12");
    invalid("1985-04-12T10:15/1985-04-12T11:15:00");
    invalid("1985-04-12/");
    invalid("/1985-04-12");
    invalid("1985-04-12/P");
    invalid("10:00/");
    invalid("P");
    invalid("PT");
    invalid("P1DT");
    invalid("P1W2D");
    invalid("P1WT1H");
    invalid("P01Y");
    invalid("P1.5Y2M");
    invalid("P1S");
    invalid("PT1D");
    invalid("P1M1Y");
    invalid(".5Y");
    invalid("R");
    invalid("R/");
    invalid("R05/P1D");
    invalid("R/1985-04-12");
    invalid("R5");
    invalid("R5/");
    invalid("R5/1985");
    invalid("RR/P1D");
    invalid("R/P1D/");
    invalid("R/R/P1D");
    invalid("P1D/P1D");
    invalid("P1D/1985-04-12/1985-04-13");
    invalid("1985-04-12/1985-04-13/1985-04-14");
    invalid("1985-04-12/P1D/P1D");
    invalid("R5/P1D/P1D");
    invalid("r5/P1D");
}

static void
check_text_in_settings(void) {
    static const struct { const char *set, *value; int in; } t[] = {
        {"Basic=Date", "1985-04-12", 1},
        {"Basic=Date", "15:27:46", 0},
        {"Basic=Date Date=YMD Year=Basic", "1985-04-12", 1},
        {"Basic=Date Date=YMD Year=Basic", "1985-04", 0},
        {"Basic=Date Date=YMD Year=Basic", "1500-04-12", 0},
        {"Basic=Date Date=YMD Year=Proleptic", "1500-04-12", 1},
        {"Year=Negative", "-0002-04-12", 1},
        {"Year=Negative", "1985-04-12", 0},
        {"Year=Negative", "15:27:46", 1},       /* no setting for Year: 51.10.5 a) */
        {"Year=L5", "+11985-04-12", 1},
        {"Year=L5", "+119850-04-12", 0},
        {"Year=L6", "+119850-04-12", 1},
        {"Year=L5", "123C", 0},
        {"Year=L5", "+123C", 1},
        {"Basic=Time Time=HMS Local-or-UTC=L", "15:27:46", 1},
        {"Basic=Time Time=HMS Local-or-UTC=L", "15:27:46Z", 0},
        {"Basic=Time Time=HMS Local-or-UTC=L", "15:27", 0},
        {"Time=HMSF1", "15:27:35,5", 1},
        {"Time=HMSF1", "15:27:35,55", 0},
        {"Time=HMF2", "15:27,25", 1},
        {"Time=HF3", "15,125", 1},
        {"Time=HF3", "15,12", 0},
        {"Local-or-UTC=LD", "15:27:46+01:00", 1},
        {"Local-or-UTC=LD", "15:27:46Z", 0},
        {"Local-or-UTC=Z", "15:27:46Z", 1},
        {"Local-or-UTC=Z", "1985-04-12", 1},
        {"Midnight=Start", "00:00", 1},
        {"Midnight=Start", "24:00", 0},
        {"Midnight=Start", "12:00", 1},
        {"Midnight=Start", "1985-04-12", 1},
        {"Midnight=End", "00:00", 0},
        {"Midnight=End", "1985-04-12T24:00:00", 1},
        {"Midnight=End", "00:00/24:00", 1},     /* both settings, 51.10.5 b) */
        {"Midnight=End", "00:00/12:00", 0},
        {"Midnight=Start", "00:00/24:00", 1},
        {"Basic=Interval Interval-type=D", "P1D", 1},
        {"Basic=Interval Interval-type=D", "R/P1D", 0},
        {"Basic=Interval Interval-type=D", "1985-04-12/1985-04-13", 0},
        {"Interval-type=SE", "1985-04-12/1985-04-13", 1},
        {"Interval-type=SD", "1985-04-12/P1D", 1},
        {"Interval-type=DE", "P1D/1985-04-12", 1},
        {"Interval-type=DE", "P1D", 0},
        {"Basic=Interval SE-point=Time", "10:00/11:00", 1},
        {"Basic=Interval SE-point=Date", "10:00/11:00", 0},
        {"Basic=Interval SE-point=Date-Time", "1985-04-12T10:00/1985-04-12T11:00", 1},
        {"Basic=Rec-Interval Recurrence=Unlimited", "R/P1D", 1},
        {"Basic=Rec-Interval Recurrence=Unlimited", "R5/P1D", 0},
        {"Basic=Rec-Interval Recurrence=R1", "R5/P1D", 1},
        {"Basic=Rec-Interval Recurrence=R2", "R5/P1D", 0},
        {"Recurrence=R2", "1985-04-12", 1},
        {"Basic=Date-Time Date=YWD Year=L5 Time=HMSF2 Local-or-UTC=Z",
         "+12345-W15-5T10:15:30,55Z", 1},
        {"Basic=Date-Time Date=YWD Year=L5 Time=HMSF2 Local-or-UTC=Z",
         "+12345-W15T10:15:30,55Z", 0},
        {"Basic = Date   Date= YMD", "1985-04-12", 1},
        {"Year=Basic Year", 0, 0},
    };
    size_t i;
    for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        if(!t[i].value) continue;
        if(asn_time_text_in_settings(t[i].value, strlen(t[i].value), t[i].set,
                                     strlen(t[i].set)) != t[i].in) {
            fprintf(stderr, "%s in (%s): not %d\n", t[i].value, t[i].set, t[i].in);
            abort();
        }
    }
}

static void
settings(const char *s, const char *why_part) {
    asn_time_settings_t st;
    const char *why = 0;
    int r = asn_time_settings_parse(s, strlen(s), &st, &why);
    if(why_part) {
        if(r == 0 || !why || !strstr(why, why_part)) {
            fprintf(stderr, "SETTINGS \"%s\": expected \"%s\", got %d \"%s\"\n",
                    s, why_part, r, why ? why : "");
            abort();
        }
    } else if(r) {
        fprintf(stderr, "SETTINGS \"%s\" refused: %s\n", s, why);
        abort();
    }
}

static void
check_settings_text(void) {
    /* X.680 51.10.2 */
    settings("Basic=Date", 0);
    settings("Basic=Date Date=YMD Year=Basic", 0);
    settings("  Basic=Date   Date=YMD  ", 0);
    settings("Basic = Date Date = YMD", 0);
    settings("Basic=Date-Time Date=YWD Year=L123456789012345678901234567890 "
             "Time=HMSF99999999999999999999999 Local-or-UTC=LD Midnight=End", 0);
    settings("Basic=Rec-Interval Recurrence=R99999999999999999999999 Interval-type=SD "
             "SE-point=Date-Time Date=C Year=Negative Time=HF1 Local-or-UTC=Z "
             "Midnight=Start", 0);
    settings("Basic=Date-Time Date=YM", 0);     /* legal text, selects nothing */
    settings("Basic=Date-Time Date=C", 0);
    settings("Recurrence=Unlimited", 0);
    settings("Year=L5", 0);
    settings("", "pairs");
    settings(" ", "pairs");
    settings("Basic", "pairs");
    settings("Basic=", "pairs");
    settings("=Date", "pairs");
    settings("Basic=Date Date", "pairs");
    settings("Basic=Date,Date=YMD", "pairs");
    settings("Basic=DateDate=YMD", "unknown setting");
    settings("Basic==Date", "pairs");
    settings("Basic=-Date", "pairs");
    settings("Basic=Date-", "pairs");
    settings("Basic=Da--te", "pairs");
    settings("basic=Date", "pairs");
    settings("Basic=date", "pairs");
    settings("1Basic=Date", "pairs");
    settings("Basic=Date\t", "pairs");
    /* 51.10.3 */
    settings("Basics=Date", "unknown property");
    settings("Date=YMD Basic=Dat", "unknown setting");
    settings("Basic=Date Basic=Date", "twice");
    settings("Year=Basic Year=Proleptic", "twice");
    /* 51.10.4 */
    settings("Basic=Datetime", "unknown setting");
    settings("Basic=Rec-interval", "unknown setting");
    settings("Date=C2", "unknown setting");
    settings("Date=YMDW", "unknown setting");
    settings("Year=L4", "unknown setting");
    settings("Year=L05", "unknown setting");
    settings("Year=L", "unknown setting");
    settings("Year=L5x", "unknown setting");
    settings("Year=Positive", "unknown setting");
    settings("Time=HF", "unknown setting");
    settings("Time=HF0", "unknown setting");
    settings("Time=HMF01", "unknown setting");
    settings("Time=HMSF1x", "unknown setting");
    settings("Time=HS", "unknown setting");
    settings("Local-or-UTC=UTC", "unknown setting");
    settings("Local-or-UTC=l", "pairs");
    settings("Interval-type=ED", "unknown setting");
    settings("SE-point=Date-time", "unknown setting");
    settings("Recurrence=R0", "unknown setting");
    settings("Recurrence=R", "unknown setting");
    settings("Recurrence=unlimited", "pairs");
    settings("Midnight=Middle", "unknown setting");
    settings("Midnight=Start Local=L", "unknown property");
    /* 51.10.6, Table 13 */
    settings("Basic=Date Time=HMS", "Table 13");
    settings("Basic=Date Local-or-UTC=L", "Table 13");
    settings("Basic=Date Midnight=Start", "Table 13");
    settings("Basic=Date Interval-type=D", "Table 13");
    settings("Basic=Date SE-point=Date", "Table 13");
    settings("Basic=Date Recurrence=Unlimited", "Table 13");
    settings("Basic=Date Date=YMD Year=Basic", 0);
    settings("Basic=Time Date=YMD", "Table 13");
    settings("Basic=Time Year=Basic", "Table 13");
    settings("Basic=Time Interval-type=D", "Table 13");
    settings("Basic=Time SE-point=Time", "Table 13");
    settings("Basic=Time Recurrence=R1", "Table 13");
    settings("Basic=Time Time=HM Local-or-UTC=Z Midnight=End", 0);
    settings("Basic=Date-Time Interval-type=D", "Table 13");
    settings("Basic=Date-Time SE-point=Date", "Table 13");
    settings("Basic=Date-Time Recurrence=R1", "Table 13");
    settings("Basic=Interval Recurrence=R1", "Table 13");
    settings("Basic=Interval Interval-type=SE SE-point=Date Date=YMD Year=Basic", 0);
    settings("Interval-type=D Recurrence=R1", 0);
}

static void
check_order(void) {
    int bad = 0;
    static const struct { const char *a, *b; int order; } t[] = {
        {"00:00", "09:00", -1},
        {"09:00", "09:00", 0},
        {"24:00", "09:00", 1},
        {"21:00", "24:00", -1},
        {"1985-04-12", "1985-04-13", -1},
        {"1985-04-12", "1985-04-12", 0},
        {"1985-05-01", "1985-04-30", 1},
        {"1985-04-12T24:00:00", "1985-04-13T00:00:00", -1},
        {"1985-04-12T10:00:00,5", "1985-04-12T10:00:00,25", 2},
        {"1985-04-12T10:00:00,5", "1985-04-12T10:00:00,3", 1},
        {"1985-04-12T10:00:00,5", "1985-04-12T10:00:00,50", 2},
        {"-0002-04-12", "-0003-04-12", 1},
        {"-0002-04-12", "-0002-05-12", -1},
        {"-0002-04-12", "0001-04-12", 2},
        {"+11985-04-12", "+11986-04-12", -1},
        {"+11985-04-12", "+119850-04-12", 2},
        {"-11985-04-12", "+11985-04-12", -1},
        {"-11986-04-12", "-11985-04-12", -1},
        {"1985-W15-5", "1985-W15-6", -1},
        {"1985-102", "1985-101", 1},
        {"15:27:46+01:00", "15:27:47+01", -1},
        {"15:27:46+01:00", "15:27:47+02", 2},
        {"15:27:46Z", "15:27:46+00", 2},
        {"1985-04-12", "15:27:46", 2},
        {"1985-04-12", "1985-04", 2},
        {"P1D", "P2D", 2},
        {"1985-04-12/1985-04-13", "1985-04-12/1985-04-14", 2},
        {"00:00", "00:00:00", 2},
        {"1985-04-12T10:00:00", "1985-04-12", 2},
    };
    size_t i;
    for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        int order = 9;
        int r = asn_time_point_order(t[i].a, strlen(t[i].a), t[i].b,
                                     strlen(t[i].b), &order);
        if(t[i].order == 2 ? r == 0 : (r != 0 || order != t[i].order)) {
            fprintf(stderr, "order(%s, %s): %d %d, not %d\n", t[i].a, t[i].b,
                    r, order, t[i].order);
            bad = 1;
        }
    }
    assert(!bad);
}

static void
check_samples(void) {
    /* a value for each of the settings (random filling, the generated seeds) */
    static const char *const sets[] = {
        "Basic=Date", "Basic=Time", "Basic=Date-Time", "Basic=Interval",
        "Basic=Rec-Interval", "Date=C", "Date=Y", "Date=YM", "Date=YMD",
        "Date=YD", "Date=YW", "Date=YWD", "Year=Basic", "Year=Proleptic",
        "Year=Negative", "Year=L5", "Year=L9", "Time=H", "Time=HM", "Time=HMS",
        "Time=HF1", "Time=HMF3", "Time=HMSF2", "Local-or-UTC=L",
        "Local-or-UTC=Z", "Local-or-UTC=LD", "Interval-type=SE",
        "Interval-type=D", "Interval-type=SD", "Interval-type=DE",
        "SE-point=Date", "SE-point=Time", "SE-point=Date-Time",
        "Recurrence=Unlimited", "Recurrence=R1", "Recurrence=R4",
        "Midnight=Start", "Midnight=End",
        "Basic=Date-Time Date=YWD Year=L5 Time=HMSF2 Local-or-UTC=Z",
        "Basic=Rec-Interval Recurrence=R3 Interval-type=SE SE-point=Date-Time "
        "Date=YD Year=Negative Time=HMF2 Local-or-UTC=LD",
        "Basic=Interval Interval-type=SE SE-point=Time Time=HM Midnight=End",
        "Basic=Date Date=C Year=L7", "Basic=Date-Time", "SE-point=Date-Time",
        "Basic=Date-Time Date=YD Year=Negative", "Basic=Interval SE-point=Date-Time Time=H", "Basic=Time Time=H Midnight=Start Local-or-UTC=LD",
    };
    size_t i;
    unsigned seed;
    for(i = 0; i < sizeof(sets) / sizeof(sets[0]); i++) {
        asn_time_settings_t st;
        const char *why;
        assert(asn_time_settings_parse(sets[i], strlen(sets[i]), &st, &why) == 0);
        for(seed = 0; seed < 200; seed++) {
            char out[256];
            int n = asn_time_sample(&st, seed, out, sizeof(out));
            asn_time_value_t v;
            asn_time_settings_t has;
            if(n <= 0 || asn_time_value_parse(out, (size_t)n, &v)
               || (asn_time_value_settings(&v, &has),
                   !asn_time_settings_match(&st, &has))) {
                fprintf(stderr, "sample of (%s) seed %u: %d \"%s\"\n", sets[i], seed,
                        n, n > 0 ? out : "");
                abort();
            }
            /* a buffer too small is refused, never overrun */
            {
                char *small = malloc(8);
                assert(small);
                if(n >= 8)
                    assert(asn_time_sample(&st, seed, small, 8) < 0);
                free(small);
            }
        }
    }
}

int
main(void) {
    check_notation();
    check_text_in_settings();
    check_settings_text();
    check_order();
    check_samples();
    printf("PASS: TIME notation, settings and order\n");
    return 0;
}
