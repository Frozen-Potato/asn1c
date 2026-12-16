/* The notation of the values of the time types (X.680 38), asn_time_parse.c */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <asn_time_parse.h>

static int
parse(asn_time_kind_e kind, const char *s, size_t len) {
    /* An exact copy: a read past the end is seen by the sanitizers */
    char *copy = malloc(len ? len : 1);
    asn_time_t t;
    int ret;

    assert(copy);
    memcpy(copy, s, len);
    ret = asn_time_parse(kind, copy, len, &t);
    free(copy);
    return ret;
}

static void
valid(asn_time_kind_e kind, const char *s, const char *canonical) {
    char out[128];
    size_t len = strlen(s);
    size_t i;
    int n;

    assert(len < sizeof(out));
    if(parse(kind, s, len)) {
        fprintf(stderr, "refused: %s\n", s);
        abort();
    }
    n = asn_time_canonical(kind, s, len, out);
    if(n != (int)strlen(canonical) || memcmp(out, canonical, n)) {
        fprintf(stderr, "%s: canonical %.*s, not %s\n", s, n < 0 ? 0 : n, out,
                canonical);
        abort();
    }
    /* Every prefix is either a value or refused, without a read past it */
    for(i = 0; i < len; i++) (void)parse(kind, s, i);
}

static void
invalid(asn_time_kind_e kind, const char *s) {
    if(!parse(kind, s, strlen(s))) {
        fprintf(stderr, "accepted: %s\n", s);
        abort();
    }
}

static void
order(const char *a, const char *b, int expected) {
    int got = 99;
    int ret = asn_duration_order(a, strlen(a), b, strlen(b), &got);

    if(expected == 99) {
        assert(ret == -1);
    } else if(ret || got != expected) {
        fprintf(stderr, "%s, %s: %d %d\n", a, b, ret, got);
        abort();
    }
}

int
main(void) {
    valid(ASN_TIME_DATE, "1582-01-01", "1582-01-01");
    valid(ASN_TIME_DATE, "9999-12-31", "9999-12-31");
    valid(ASN_TIME_DATE, "2000-02-29", "2000-02-29");
    valid(ASN_TIME_DATE, "2024-02-29", "2024-02-29");
    invalid(ASN_TIME_DATE, "1581-12-31");
    invalid(ASN_TIME_DATE, "1900-02-29");
    invalid(ASN_TIME_DATE, "2023-02-29");
    invalid(ASN_TIME_DATE, "1985-04-31");
    invalid(ASN_TIME_DATE, "1985-00-01");
    invalid(ASN_TIME_DATE, "1985-13-01");
    invalid(ASN_TIME_DATE, "1985-01-00");
    invalid(ASN_TIME_DATE, "19850412");
    invalid(ASN_TIME_DATE, "1985-4-12");
    invalid(ASN_TIME_DATE, "");

    valid(ASN_TIME_TIME_OF_DAY, "00:00:00", "00:00:00");
    valid(ASN_TIME_TIME_OF_DAY, "24:00:00", "24:00:00");
    valid(ASN_TIME_TIME_OF_DAY, "23:59:60", "23:59:60");
    invalid(ASN_TIME_TIME_OF_DAY, "24:00:01");
    invalid(ASN_TIME_TIME_OF_DAY, "24:01:00");
    invalid(ASN_TIME_TIME_OF_DAY, "23:59:61");
    invalid(ASN_TIME_TIME_OF_DAY, "23:60:00");
    invalid(ASN_TIME_TIME_OF_DAY, "23:59");
    invalid(ASN_TIME_TIME_OF_DAY, "23:59:59Z");

    valid(ASN_TIME_DATE_TIME, "1985-04-12T10:15:30", "1985-04-12T10:15:30");
    invalid(ASN_TIME_DATE_TIME, "1985-04-12 10:15:30");
    invalid(ASN_TIME_DATE_TIME, "1985-04-12t10:15:30");
    invalid(ASN_TIME_DATE_TIME, "1985-02-30T10:15:30");

    valid(ASN_TIME_DURATION, "P0D", "P0D");
    valid(ASN_TIME_DURATION, "PT0,5S", "PT0.5S");
    valid(ASN_TIME_DURATION, "P0Y29M0DT0H0.00M", "P29MT0.00M");
    valid(ASN_TIME_DURATION, "P29M0D", "P29M0D");
    valid(ASN_TIME_DURATION, "P0Y0M", "P0M");
    valid(ASN_TIME_DURATION, "P1Y2M3DT4H5M6,7S", "P1Y2M3DT4H5M6.7S");
    valid(ASN_TIME_DURATION, "P1W", "P1W");
    valid(ASN_TIME_DURATION,
          "PT1234567890123456789012345678901234567890S",
          "PT1234567890123456789012345678901234567890S");
    invalid(ASN_TIME_DURATION, "P");
    invalid(ASN_TIME_DURATION, "PT");
    invalid(ASN_TIME_DURATION, "P1DT");
    invalid(ASN_TIME_DURATION, "P1W2D");
    invalid(ASN_TIME_DURATION, "P01Y");
    invalid(ASN_TIME_DURATION, "P1.5Y2M");
    invalid(ASN_TIME_DURATION, "P1S");
    invalid(ASN_TIME_DURATION, "P1M1Y");
    invalid(ASN_TIME_DURATION, "P.5Y");
    invalid(ASN_TIME_DURATION, "P1.Y");
    invalid(ASN_TIME_DURATION, "p1d");

    /* X.680 51.11.3: ends that differ in the least significant part only */
    order("P1Y0M", "P1Y11M", -1);
    order("P1Y9M", "P1Y10M", -1);
    order("PT2M1.500S", "PT2M1.400S", 1);
    order("P5D", "P5D", 0);
    order("P1Y0M", "P2Y1M", 99);
    order("PT1M", "PT1S", 99);
    order("PT1.0S", "PT1.00S", 99);

    printf("OK\n");
    return 0;
}
