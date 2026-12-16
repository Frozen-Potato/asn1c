/*-
 * See asn_time_parse.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include "asn_time_parse.h"
#include <string.h>

static int
asn__time_digit(char c) {
    return c >= '0' && c <= '9';
}

/* `n` digits at s[0..n-1] as a number, or -1 */
static int
asn__time_number(const char *s, int n) {
    int v = 0;
    int i;
    for(i = 0; i < n; i++) {
        if(!asn__time_digit(s[i])) return -1;
        v = v * 10 + (s[i] - '0');
    }
    return v;
}

/* X.680 38.4.1 Year=Basic, ISO 8601:2004 3.2.1: a calendar date */
static int
asn__time_date(const char *s, asn_time_t *t) {
    static const int mdays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int leap, max;

    t->year = asn__time_number(s, 4);
    t->month = asn__time_number(s + 5, 2);
    t->day = asn__time_number(s + 8, 2);
    if(t->year < 1582 || s[4] != '-' || s[7] != '-') return -1;
    if(t->month < 1 || t->month > 12) return -1;
    leap = (t->year % 4 == 0 && t->year % 100 != 0) || t->year % 400 == 0;
    max = mdays[t->month - 1] + (t->month == 2 && leap);
    if(t->day < 1 || t->day > max) return -1;
    return 0;
}

/* ISO 8601:2004 4.2: second 60 is a leap second; 24:00:00 ends a day */
static int
asn__time_of_day(const char *s, asn_time_t *t) {
    t->hour = asn__time_number(s, 2);
    t->minute = asn__time_number(s + 3, 2);
    t->second = asn__time_number(s + 6, 2);
    if(s[2] != ':' || s[5] != ':') return -1;
    if(t->hour < 0 || t->minute < 0 || t->minute > 59
       || t->second < 0 || t->second > 60)
        return -1;
    if(t->hour > 24 || (t->hour == 24 && (t->minute || t->second)))
        return -1;
    return 0;
}

/* X.680 38.3.6 */
static int
asn__time_duration(const char *s, size_t len, asn_time_t *t) {
    size_t i = 1;
    int in_time = 0;        /* after "T" */
    int last = -1;          /* the last part read */
    int after_t = 0;        /* parts read after "T" */
    int count = 0;

    if(len < 2 || s[0] != 'P') return -1;
    while(i < len) {
        size_t start, ilen, fstart = 0, flen = 0;
        int part;

        if(s[i] == 'T') {
            if(in_time || last == ASN_DURATION_WEEKS) return -1;
            in_time = 1;
            i++;
            continue;
        }
        if(t->fraction_part >= 0) return -1;    /* 38.3.6.13 */
        start = i;
        while(i < len && asn__time_digit(s[i])) i++;
        ilen = i - start;
        if(!ilen || (ilen > 1 && s[start] == '0')) return -1; /* 38.3.6.11 */
        if(i < len && (s[i] == '.' || s[i] == ',')) {       /* 38.3.6.12 */
            fstart = ++i;
            while(i < len && asn__time_digit(s[i])) i++;
            flen = i - fstart;
            if(!flen) return -1;
        }
        if(i >= len) return -1;
        switch(s[i++]) {
        case 'Y': part = in_time ? -1 : ASN_DURATION_YEARS; break;
        case 'M':
            part = in_time ? ASN_DURATION_MINUTES : ASN_DURATION_MONTHS;
            break;
        case 'W': part = in_time ? -1 : ASN_DURATION_WEEKS; break;
        case 'D': part = in_time ? -1 : ASN_DURATION_DAYS; break;
        case 'H': part = in_time ? ASN_DURATION_HOURS : -1; break;
        case 'S': part = in_time ? ASN_DURATION_SECONDS : -1; break;
        default: part = -1; break;
        }
        if(part < 0 || part <= last) return -1;
        /* A week designation stands alone (38.3.6.1 b) */
        if(last == ASN_DURATION_WEEKS
           || (part == ASN_DURATION_WEEKS && (count || in_time)))
            return -1;
        last = part;
        count++;
        if(in_time) after_t++;
        t->part[part].digits = s + start;
        t->part[part].len = ilen;
        if(flen) {
            t->fraction_part = part;
            t->fraction = s + fstart;
            t->fraction_len = flen;
        }
    }
    if(!count || (in_time && !after_t)) return -1;
    return 0;
}

int
asn_time_parse(asn_time_kind_e kind, const char *s, size_t len,
               asn_time_t *t) {
    memset(t, 0, sizeof(*t));
    t->fraction_part = -1;
    if(!s) return -1;
    switch(kind) {
    case ASN_TIME_DATE:
        return len == 10 ? asn__time_date(s, t) : -1;
    case ASN_TIME_TIME_OF_DAY:
        return len == 8 ? asn__time_of_day(s, t) : -1;
    case ASN_TIME_DATE_TIME:
        if(len != 19 || s[10] != 'T' || asn__time_date(s, t)) return -1;
        return asn__time_of_day(s + 11, t);
    case ASN_TIME_DURATION:
        return asn__time_duration(s, len, t);
    }
    return -1;
}

int
asn_time_canonical(asn_time_kind_e kind, const char *s, size_t len,
                   char *out) {
    static const char letter[ASN_DURATION_PARTS] = {
        'Y', 'M', 'W', 'D', 'H', 'M', 'S'
    };
    asn_time_t t;
    size_t n = 0;
    int last = -1;
    int in_time = 0;
    int i;

    if(asn_time_parse(kind, s, len, &t)) return -1;
    if(kind != ASN_TIME_DURATION) {
        memcpy(out, s, len);
        return (int)len;
    }
    for(i = 0; i < ASN_DURATION_PARTS; i++)
        if(t.part[i].digits) last = i;
    out[n++] = 'P';
    for(i = 0; i <= last; i++) {
        if(!t.part[i].digits) continue;
        /* X.690 11.9.1 d): the zero components but the least significant */
        if(i != last && t.part[i].len == 1 && t.part[i].digits[0] == '0')
            continue;
        if(i >= ASN_DURATION_HOURS && !in_time) {
            out[n++] = 'T';
            in_time = 1;
        }
        memcpy(out + n, t.part[i].digits, t.part[i].len);
        n += t.part[i].len;
        if(i == t.fraction_part) {
            out[n++] = '.';         /* 11.9.1 a) */
            memcpy(out + n, t.fraction, t.fraction_len);
            n += t.fraction_len;
        }
        out[n++] = letter[i];
    }
    return (int)n;
}

int
asn_duration_order(const char *a, size_t alen, const char *b, size_t blen,
                   int *order) {
    asn_time_t x, y;
    int last = -1;
    int cmp = 0;
    int i;

    if(asn_time_parse(ASN_TIME_DURATION, a, alen, &x)
       || asn_time_parse(ASN_TIME_DURATION, b, blen, &y))
        return -1;
    for(i = 0; i < ASN_DURATION_PARTS; i++) {
        if((x.part[i].digits != 0) != (y.part[i].digits != 0)) return -1;
        if(x.part[i].digits) last = i;
    }
    if(x.fraction_part != y.fraction_part || x.fraction_len != y.fraction_len)
        return -1;
    for(i = 0; i <= last; i++) {
        if(!x.part[i].digits) continue;
        if(x.part[i].len != y.part[i].len)
            cmp = x.part[i].len < y.part[i].len ? -1 : 1;
        else
            cmp = memcmp(x.part[i].digits, y.part[i].digits, x.part[i].len);
        if(i != last && cmp) return -1;
    }
    if(!cmp && x.fraction_len)
        cmp = memcmp(x.fraction, y.fraction, x.fraction_len);
    *order = cmp < 0 ? -1 : cmp > 0 ? 1 : 0;
    return 0;
}
