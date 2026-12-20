/*-
 * See asn_time_parse.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include "asn_time_parse.h"
#include <string.h>
#include <stdlib.h>

static int asn__time_any_canonical(const char *s, size_t len, char *out);


int
asn_time_part_test(const char *canon, int part, const char *bound,
                   int side, int open) {
    asn_time_t t;
    const char *digits = 0;
    char buf[3 * sizeof(size_t) + 1];
    size_t n = 0, len;
    int cmp;

    if(part == 10) {
        if(*canon != 'R') return 0;
        n = strspn(canon + 1, "0123456789");
        if(!bound) return 1;
        if(!n) return side == 1 || (!strcmp(bound, "MAX") && !open);
    } else {
        if(asn_time_parse(ASN_TIME_DURATION, canon, strlen(canon), &t))
            return 0;
        if(part >= ASN_DURATION_PARTS) {
            if(!t.fraction) return 0;
            n = t.fraction_len;
            if(part == 9) digits = t.fraction;
        } else {
            digits = t.part[part].digits;
            if(!digits) return 0;
            n = t.part[part].len;
        }
    }
    if(!bound) return 1;
    if(!strcmp(bound, "MAX")) return 1;
    if(!digits) {
        size_t count = n;
        digits = buf + sizeof(buf);
        n = 0;
        do {
            buf[sizeof(buf) - ++n] = (char)('0' + count % 10);
            count /= 10;
        } while(count);
        digits -= n;
    }
    while(n > 1 && *digits == '0') { digits++; n--; }
    len = strlen(bound);
    cmp = *bound == '-' ? 1 : n < len ? -1 : n > len ? 1
          : memcmp(digits, bound, n);
    if(side < 0) return !cmp;
    return !cmp ? !open : side ? cmp > 0 : cmp < 0;
}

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
    case ASN_TIME_ANY: {
        asn_time_value_t v;
        return asn_time_value_parse(s, len, &v);
    }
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
    if(kind == ASN_TIME_ANY) return asn__time_any_canonical(s, len, out);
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

/* ------------------------------------------------------------------------
 * TIME with any property settings (X.680 38.2, 38.3, Tables 6 and 7)
 * ------------------------------------------------------------------------ */

/* The number of digits at s[pos] */
static size_t
asn__tv_run(const char *s, size_t len, size_t pos) {
    size_t n = 0;
    while(pos + n < len && asn__time_digit(s[pos + n])) n++;
    return n;
}

/* A two digit number at s[pos], or -1 */
static int
asn__tv_two(const char *s, size_t len, size_t pos) {
    if(pos + 2 > len || !asn__time_digit(s[pos])
       || !asn__time_digit(s[pos + 1]))
        return -1;
    return (s[pos] - '0') * 10 + (s[pos + 1] - '0');
}

/*
 * The year as a calendar says: is it a leap year, and which day of the week
 * is 1 January (0 Monday to 6 Sunday). The Gregorian calendar repeats every
 * 400 years, so a residue of the decimal digits is enough, for any number of
 * digits; 1 January 2000 is a Saturday.
 */
static void
asn__tv_yearinfo(const char *s, char sign, size_t y, size_t ylen, int *leap,
                 int *jan1) {
    int r = 0;
    int days;
    size_t i;

    for(i = 0; i < ylen; i++) r = (r * 10 + (s[y + i] - '0')) % 400;
    if(sign == '-') r = (400 - r) % 400;
    *leap = r % 4 == 0 && (r % 100 != 0 || r % 400 == 0);
    days = 365 * r;
    if(r > 0) days += (r - 1) / 4 - (r - 1) / 100 + (r - 1) / 400 + 1;
    *jan1 = (5 + days) % 7;
}

/* The date part of a point (X.680 Table 7, ISO 8601 4.1) */
static int
asn__tp_date(const char *s, size_t len, size_t *pp, asn_time_point_t *p) {
    static const int mdays[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    size_t pos = *pp;
    size_t run;
    char sign = 0;
    int leap, jan1;
    int v;

    if(pos < len && (s[pos] == '+' || s[pos] == '-')) sign = s[pos++];
    run = asn__tv_run(s, len, pos);
    if(!run) return -1;
    p->century = pos + run < len && s[pos + run] == 'C';
    p->ysign = sign;
    p->year = pos;
    p->ylen = run;
    if(!p->century) {
        if(!sign && run == 4) {
            v = asn__time_number(s + pos, 4);
            p->ystyle = 1;
            p->ykind = v < 1582 ? ASN_TIMEY_PROLEPTIC : ASN_TIMEY_BASIC;
        } else if(sign == '-' && run == 4) {
            if(asn__time_number(s + pos, 4) == 0) return -1;
            p->ystyle = 2;
            p->ykind = ASN_TIMEY_NEGATIVE;
        } else if(sign && run >= 5 && s[pos] != '0') {
            p->ystyle = 3;
            p->ykind = ASN_TIMEY_L;
        } else {
            return -1;
        }
    } else {
        if(!sign && run == 2) {
            v = asn__time_number(s + pos, 2);
            p->ystyle = 1;
            p->ykind = v < 15 ? ASN_TIMEY_PROLEPTIC : ASN_TIMEY_BASIC;
        } else if(sign == '-' && run == 2) {
            if(asn__time_number(s + pos, 2) == 0) return -1;
            p->ystyle = 2;
            p->ykind = ASN_TIMEY_NEGATIVE;
        } else if(sign && run >= 3 && s[pos] != '0') {
            p->ystyle = 3;
            p->ykind = ASN_TIMEY_L;
        } else {
            return -1;
        }
        p->date = ASN_TIMED_C;
        *pp = pos + run + 1;
        return 0;
    }
    pos += run;
    asn__tv_yearinfo(s, sign, p->year, p->ylen, &leap, &jan1);
    if(pos >= len || s[pos] != '-') {
        p->date = ASN_TIMED_Y;
        *pp = pos;
        return 0;
    }
    pos++;
    if(pos < len && s[pos] == 'W') {
        int weeks = (jan1 == 3 || (leap && jan1 == 2)) ? 53 : 52;
        int w = asn__tv_two(s, len, pos + 1);
        if(w < 1 || w > weeks) return -1;
        pos += 3;
        if(pos < len && s[pos] == '-') {
            if(pos + 1 >= len || s[pos + 1] < '1' || s[pos + 1] > '7')
                return -1;
            pos += 2;
            p->date = ASN_TIMED_YWD;
        } else {
            p->date = ASN_TIMED_YW;
        }
        *pp = pos;
        return 0;
    }
    run = asn__tv_run(s, len, pos);
    if(run == 3) {
        v = asn__time_number(s + pos, 3);
        if(v < 1 || v > 365 + leap) return -1;
        p->date = ASN_TIMED_YD;
        *pp = pos + 3;
        return 0;
    }
    if(run == 2) {
        int m = asn__tv_two(s, len, pos);
        if(m < 1 || m > 12) return -1;
        pos += 2;
        if(pos < len && s[pos] == '-') {
            int d = asn__tv_two(s, len, pos + 1);
            if(d < 1 || d > mdays[m - 1] + (m == 2 && leap)) return -1;
            pos += 3;
            p->date = ASN_TIMED_YMD;
        } else {
            p->date = ASN_TIMED_YM;
        }
        *pp = pos;
        return 0;
    }
    return -1;
}

/* The time of day of a point and its zone (ISO 8601 4.2) */
static int
asn__tp_time(const char *s, size_t len, size_t *pp, asn_time_point_t *p) {
    size_t pos = *pp;
    int hour = asn__tv_two(s, len, pos);
    int minute = 0, second = 0;
    int zero_tail;

    p->tstart = pos;

    if(hour < 0 || hour > 24) return -1;
    pos += 2;
    p->time = ASN_TIMET_H;
    if(pos < len && s[pos] == ':') {
        minute = asn__tv_two(s, len, pos + 1);
        if(minute < 0 || minute > 59) return -1;
        pos += 3;
        p->time = ASN_TIMET_HM;
        if(pos < len && s[pos] == ':') {
            second = asn__tv_two(s, len, pos + 1);
            if(second < 0 || second > 60) return -1;
            pos += 3;
            p->time = ASN_TIMET_HMS;
        }
    }
    zero_tail = !minute && !second;
    if(pos < len && (s[pos] == ',' || s[pos] == '.')) {
        size_t run = asn__tv_run(s, len, pos + 1);
        size_t i;
        if(!run) return -1;
        for(i = 0; i < run; i++)
            if(s[pos + 1 + i] != '0') zero_tail = 0;
        p->flen = run;
        pos += 1 + run;
    }
    if(hour == 24) {
        if(!zero_tail) return -1;
        p->midnight = ASN_TIMEM_END;
    } else if(hour == 0 && zero_tail) {
        p->midnight = ASN_TIMEM_START;
    }
    /* UTC or the difference from it (4.2.4, 4.2.5.2; Table 6: -15 to +15) */
    p->local = ASN_TIMEL_L;
    p->zpos = p->zend = pos;
    if(pos < len && s[pos] == 'Z') {
        p->local = ASN_TIMEL_Z;
        pos++;
    } else if(pos < len && (s[pos] == '+' || s[pos] == '-')) {
        int hh = asn__tv_two(s, len, pos + 1);
        int mm = 0;
        p->zsign = s[pos];
        p->zpos = pos;
        pos += 3;
        if(hh < 0) return -1;
        if(pos < len && s[pos] == ':') {
            mm = asn__tv_two(s, len, pos + 1);
            if(mm < 0) return -1;
            pos += 3;
        }
        if(hh > 15 || mm > 59 || hh * 60 + mm > 900) return -1;
        /* ISO 8601 4.2.5.1: "+" if ahead of or equal to UTC */
        if(p->zsign == '-' && !hh && !mm) return -1;
        p->zhh = hh;
        p->zmm = mm;
        p->local = ASN_TIMEL_LD;
        p->zend = pos;
    }
    *pp = pos;
    return 0;
}

/* One point: a date, a time of day, or both (Table 7) */
static int
asn__tp_parse(const char *s, size_t len, size_t *pp, asn_time_point_t *p) {
    size_t pos = *pp;
    size_t run;

    memset(p, 0, sizeof(*p));
    p->start = pos;
    if(pos >= len) return -1;
    run = asn__tv_run(s, len, pos);
    if(s[pos] == '+' || s[pos] == '-' || run == 4
       || (run == 2 && pos + 2 < len && s[pos + 2] == 'C')) {
        if(asn__tp_date(s, len, &pos, p)) return -1;
        if(pos < len && s[pos] == 'T') {
            /* ISO 8601 4.3.3 c): no time after a date of reduced accuracy */
            if(p->date != ASN_TIMED_YMD && p->date != ASN_TIMED_YD
               && p->date != ASN_TIMED_YWD)
                return -1;
            pos++;
            p->has_t = 1;
            if(asn__tp_time(s, len, &pos, p)) return -1;
        }
    } else if(run == 2) {
        if(asn__tp_time(s, len, &pos, p)) return -1;
    } else {
        return -1;
    }
    p->end = pos;
    *pp = pos;
    return 0;
}

static int
asn__tp_basic(const asn_time_point_t *p) {
    return p->date && p->time ? ASN_TIMEB_DATE_TIME
           : p->date ? ASN_TIMEB_DATE : ASN_TIMEB_TIME;
}

/* The end point has the notation of the start point (Table 6, SE-point) */
static int
asn__tp_same_shape(const asn_time_point_t *a, asn_time_point_t *b) {
    if(a->date != b->date || a->time != b->time || a->has_t != b->has_t
       || a->flen != b->flen || a->century != b->century
       || a->ystyle != b->ystyle || a->ykind != b->ykind
       || a->date != b->date)
        return 0;       /* one setting for both points (Table 6 NOTEs) */
    if(a->ystyle == 3 && a->ylen != b->ylen) return 0;
    if(a->local != b->local) {
        /* The time difference of the end point may be left out */
        if(a->local == ASN_TIMEL_LD && b->local == ASN_TIMEL_L
           && b->zpos == b->zend && b->time) {
            b->local = ASN_TIMEL_LD;
            b->zsign = a->zsign;
            b->zhh = a->zhh;
            b->zmm = a->zmm;
            b->zomitted = 1;
            return 1;
        }
        return 0;
    }
    return 1;
}

int
asn_time_value_parse(const char *s, size_t len, asn_time_value_t *v) {
    size_t pos = 0;
    size_t e;
    asn_time_t t;

    memset(v, 0, sizeof(*v));
    if(!s || !len) return -1;
    if(s[0] == 'R') {
        size_t run = asn__tv_run(s, len, 1);
        if(run > 1 && s[1] == '0') return -1;
        v->recur = run ? ASN_TIMER_N : ASN_TIMER_UNLIMITED;
        v->rlen = run;
        pos = 1 + run;
        if(pos >= len || s[pos] != '/') return -1;
        pos++;
    }
    v->body = pos;
    if(pos >= len) return -1;
    if(s[pos] == 'P') {
        /* A duration, or a duration and an end point */
        for(e = pos; e < len && s[e] != '/'; e++) continue;
        memset(&t, 0, sizeof(t));
        t.fraction_part = -1;
        if(asn__time_duration(s + pos, e - pos, &t)) return -1;
        v->dstart = pos;
        v->dlen = e - pos;
        v->item_is_duration[v->nitems++] = 1;
        v->itype = ASN_TIMEI_D;
        pos = e;
        if(pos < len) {
            pos++;
            if(asn__tp_parse(s, len, &pos, &v->point[0]) || pos != len)
                return -1;
            v->npoints = 1;
            v->item_is_duration[v->nitems++] = 0;
            v->itype = ASN_TIMEI_DE;
        }
    } else {
        if(asn__tp_parse(s, len, &pos, &v->point[0])) return -1;
        v->npoints = 1;
        v->item_is_duration[v->nitems++] = 0;
        if(pos < len) {
            if(s[pos] != '/') return -1;
            pos++;
            if(pos < len && s[pos] == 'P') {
                for(e = pos; e < len && s[e] != '/'; e++) continue;
                if(e != len) return -1;
                memset(&t, 0, sizeof(t));
                t.fraction_part = -1;
                if(asn__time_duration(s + pos, e - pos, &t)) return -1;
                v->dstart = pos;
                v->dlen = e - pos;
                v->item_is_duration[v->nitems++] = 1;
                v->itype = ASN_TIMEI_SD;
            } else {
                if(asn__tp_parse(s, len, &pos, &v->point[1]) || pos != len)
                    return -1;
                if(!asn__tp_same_shape(&v->point[0], &v->point[1]))
                    return -1;
                v->npoints = 2;
                v->item_is_duration[v->nitems++] = 0;
                v->itype = ASN_TIMEI_SE;
            }
        } else if(v->recur) {
            return -1;      /* a recurrence of a point is no interval */
        }
    }
    if(v->recur) v->basic = ASN_TIMEB_REC_INTERVAL;
    else if(v->itype) v->basic = ASN_TIMEB_INTERVAL;
    else v->basic = asn__tp_basic(&v->point[0]);
    return 0;
}

void
asn_time_value_settings(const asn_time_value_t *v, asn_time_settings_t *st) {
    const asn_time_point_t *p = &v->point[0];
    int i;
    int m = 0;

    memset(st, 0, sizeof(*st));
    st->v[ASN_TIMEP_BASIC] = (unsigned char)v->basic;
    if(v->itype) st->v[ASN_TIMEP_ITYPE] = (unsigned char)v->itype;
    if(v->recur) {
        st->v[ASN_TIMEP_RECUR] = (unsigned char)v->recur;
        st->n[ASN_TIMEP_RECUR] = v->rlen;
    }
    if(!v->npoints) return;
    if(v->itype) st->v[ASN_TIMEP_SEPOINT] = (unsigned char)asn__tp_basic(p);
    if(p->date) st->v[ASN_TIMEP_DATE] = (unsigned char)p->date;
    if(p->ykind) {
        int k = p->ykind;
        if(k) {
            st->v[ASN_TIMEP_YEAR] = (unsigned char)k;
            if(k == ASN_TIMEY_L)
                st->n[ASN_TIMEP_YEAR] = p->ylen + (p->century ? 2 : 0);
        }
    }
    if(p->time) {
        st->v[ASN_TIMEP_TIME] = (unsigned char)(p->flen ? p->time + 3
                                                         : p->time);
        st->n[ASN_TIMEP_TIME] = p->flen;
        st->v[ASN_TIMEP_LOCAL] = (unsigned char)p->local;
    }
    for(i = 0; i < v->npoints; i++) {
        int pm = v->point[i].midnight;
        if(!pm) continue;
        if(!m) m = pm;
        else if(m != pm) m = ASN_TIMEM_BOTH;
    }
    /* Both midnights: the value has both settings (X.680 51.10.5 b) */
    if(m > 0) st->v[ASN_TIMEP_MIDNIGHT] = (unsigned char)m;
}

/* The notation of a point with the transformations of X.690 11.9.1 a), b) */
static size_t
asn__tv_point_canon(const char *s, const asn_time_point_t *p, int drop_zone,
                    char *out) {
    size_t n = 0;
    size_t i;
    size_t stop = p->zomitted ? p->end : p->local == ASN_TIMEL_LD ? p->zpos
                                                                  : p->end;

    for(i = p->start; i < stop; i++)
        out[n++] = s[i] == ',' ? '.' : s[i];
    if(p->local == ASN_TIMEL_LD && !p->zomitted && !drop_zone) {
        out[n++] = p->zsign;
        out[n++] = (char)('0' + p->zhh / 10);
        out[n++] = (char)('0' + p->zhh % 10);
        if(p->zmm) {
            out[n++] = ':';
            out[n++] = (char)('0' + p->zmm / 10);
            out[n++] = (char)('0' + p->zmm % 10);
        }
    }
    return n;
}

static int
asn__time_any_canonical(const char *s, size_t len, char *out) {
    asn_time_value_t v;
    size_t n;
    size_t i;
    int pt = 0;

    if(asn_time_value_parse(s, len, &v)) return -1;
    memcpy(out, s, v.body);
    n = v.body;
    for(i = 0; i < (size_t)v.nitems; i++) {
        if(i) out[n++] = '/';
        if(v.item_is_duration[i]) {
            int d = asn_time_canonical(ASN_TIME_DURATION, s + v.dstart,
                                       v.dlen, out + n);
            if(d < 0) return -1;
            n += (size_t)d;
        } else {
            const asn_time_point_t *p = &v.point[pt++];
            /* X.690 11.9.1 c): the end point repeats the time difference */
            int drop = pt == 2 && v.point[0].local == ASN_TIMEL_LD
                       && p->zsign == v.point[0].zsign
                       && p->zhh == v.point[0].zhh
                       && p->zmm == v.point[0].zmm;
            n += asn__tv_point_canon(s, p, drop, out + n);
        }
    }
    return (int)n;
}

/* ---- the SETTINGS of a subtype (X.680 51.10) ---- */

static int
asn__ps_char(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')
           || asn__time_digit(c) || c == '-';
}

/* A decimal number of at least one digit, no leading zero; huge: SIZE_MAX */
static int
asn__ps_number(const char *s, size_t len, size_t *n) {
    size_t i;
    size_t v = 0;

    if(!len || s[0] == '0') return -1;
    for(i = 0; i < len; i++) {
        size_t d;
        if(!asn__time_digit(s[i])) return -1;
        d = (size_t)(s[i] - '0');
        if(v > (((size_t)-1) - d) / 10) v = (size_t)-1;
        else v = v * 10 + d;
    }
    *n = v;
    return 0;
}

static int
asn__ps_name_eq(const char *a, size_t alen, const char *b) {
    return strlen(b) == alen && memcmp(a, b, alen) == 0;
}

static const char *const asn__ps_props[ASN_TIMEP_COUNT] = {
    "Basic", "Date", "Year", "Time", "Local-or-UTC", "Interval-type",
    "SE-point", "Recurrence", "Midnight"
};

/* The setting `name` of property `prop` */
static int
asn__ps_setting(int prop, const char *name, size_t nlen, unsigned char *v,
                size_t *n) {
    static const char *const names[ASN_TIMEP_COUNT][8] = {
        {"Date", "Time", "Date-Time", "Interval", "Rec-Interval", 0},
        {"C", "Y", "YM", "YMD", "YD", "YW", "YWD", 0},
        {"Basic", "Proleptic", "Negative", 0},
        {"H", "HM", "HMS", 0},
        {"L", "Z", "LD", 0},
        {"SE", "D", "SD", "DE", 0},
        {"Date", "Time", "Date-Time", 0},
        {"Unlimited", 0},
        {"Start", "End", 0}
    };
    int i;

    *n = 0;
    for(i = 0; names[prop][i]; i++) {
        if(asn__ps_name_eq(name, nlen, names[prop][i])) {
            *v = (unsigned char)(i + 1);
            return 0;
        }
    }
    if(prop == ASN_TIMEP_YEAR && nlen > 1 && name[0] == 'L'
       && !asn__ps_number(name + 1, nlen - 1, n) && *n >= 5) {
        *v = ASN_TIMEY_L;
        return 0;
    }
    if(prop == ASN_TIMEP_RECUR && nlen > 1 && name[0] == 'R'
       && !asn__ps_number(name + 1, nlen - 1, n)) {
        *v = ASN_TIMER_N;
        return 0;
    }
    if(prop == ASN_TIMEP_TIME) {
        static const struct { const char *p; unsigned char v; } f[] = {
            {"HMSF", ASN_TIMET_HMSF}, {"HMF", ASN_TIMET_HMF},
            {"HF", ASN_TIMET_HF}};
        for(i = 0; i < 3; i++) {
            size_t pl = strlen(f[i].p);
            if(nlen > pl && !memcmp(name, f[i].p, pl)
               && !asn__ps_number(name + pl, nlen - pl, n)) {
                *v = f[i].v;
                return 0;
            }
        }
    }
    return -1;
}

/* X.680 Table 13: the properties that a Basic setting prohibits */
static int
asn__ps_prohibited(int basic, int prop) {
    switch(basic) {
    case ASN_TIMEB_DATE:
        return prop == ASN_TIMEP_TIME || prop == ASN_TIMEP_LOCAL
               || prop == ASN_TIMEP_MIDNIGHT || prop == ASN_TIMEP_ITYPE
               || prop == ASN_TIMEP_SEPOINT || prop == ASN_TIMEP_RECUR;
    case ASN_TIMEB_TIME:
        return prop == ASN_TIMEP_DATE || prop == ASN_TIMEP_YEAR
               || prop == ASN_TIMEP_ITYPE || prop == ASN_TIMEP_SEPOINT
               || prop == ASN_TIMEP_RECUR;
    case ASN_TIMEB_DATE_TIME:
        return prop == ASN_TIMEP_ITYPE || prop == ASN_TIMEP_SEPOINT
               || prop == ASN_TIMEP_RECUR;
    case ASN_TIMEB_INTERVAL:
        return prop == ASN_TIMEP_RECUR;
    default:
        return 0;
    }
}

int
asn_time_settings_parse(const char *s, size_t len, asn_time_settings_t *st,
                        const char **why) {
    static const char *const basics[] = {"Date", "Time", "Date-Time",
                                         "Interval", "Rec-Interval"};
    size_t pos = 0;
    int pairs = 0;
    int i;

    memset(st, 0, sizeof(*st));
    *why = 0;
    for(;;) {
        size_t a, alen, b, blen;
        int prop;
        unsigned char v = 0;
        size_t n = 0;

        while(pos < len && s[pos] == ' ') pos++;
        if(pos >= len) break;
        a = pos;
        while(pos < len && asn__ps_char(s[pos])) pos++;
        alen = pos - a;
        while(pos < len && s[pos] == ' ') pos++;
        if(!alen || pos >= len || s[pos] != '=') goto syntax;
        pos++;
        while(pos < len && s[pos] == ' ') pos++;
        b = pos;
        while(pos < len && asn__ps_char(s[pos])) pos++;
        blen = pos - b;
        if(!blen) goto syntax;
        /* psname, X.680 12.19 */
        if(s[a] < 'A' || s[a] > 'Z' || s[a + alen - 1] == '-'
           || s[b] < 'A' || s[b] > 'Z' || s[b + blen - 1] == '-')
            goto syntax;
        for(i = 1; (size_t)i < alen; i++)
            if(s[a + i] == '-' && s[a + i - 1] == '-') goto syntax;
        for(i = 1; (size_t)i < blen; i++)
            if(s[b + i] == '-' && s[b + i - 1] == '-') goto syntax;
        for(prop = 0; prop < ASN_TIMEP_COUNT; prop++)
            if(asn__ps_name_eq(s + a, alen, asn__ps_props[prop])) break;
        if(prop == ASN_TIMEP_COUNT) {
            *why = "unknown property name (X.680 51.10.3, Table 6)";
            return -1;
        }
        if(st->v[prop]) {
            *why = "a property appears twice (X.680 51.10.3)";
            return -1;
        }
        if(asn__ps_setting(prop, s + b, blen, &v, &n)) {
            *why = "unknown setting name for the property (X.680 51.10.4, "
                   "Table 6)";
            return -1;
        }
        st->v[prop] = v;
        st->n[prop] = n;
        pairs++;
    }
    if(!pairs) goto syntax;
    if(st->v[ASN_TIMEP_BASIC]) {
        for(i = 0; i < ASN_TIMEP_COUNT; i++) {
            if(st->v[i] && asn__ps_prohibited(st->v[ASN_TIMEP_BASIC], i)) {
                *why = "this property name is prohibited with this Basic "
                       "setting (X.680 51.10.6, Table 13)";
                return -1;
            }
        }
    }
    (void)basics;
    return 0;
syntax:
    *why = "the text is not a list of Property=Setting pairs separated by "
           "spaces (X.680 51.10.2)";
    return -1;
}

int
asn_time_settings_match(const asn_time_settings_t *set,
                        const asn_time_settings_t *val) {
    int i;
    for(i = 0; i < ASN_TIMEP_COUNT; i++) {
        if(!set->v[i] || !val->v[i]) continue;     /* 51.10.5 a) */
        if(i == ASN_TIMEP_MIDNIGHT && val->v[i] == ASN_TIMEM_BOTH) continue;
        if(set->v[i] != val->v[i]) return 0;
        if(set->n[i] != val->n[i]) return 0;
    }
    return 1;
}

void
asn_time_kind_settings(asn_time_kind_e kind, asn_time_settings_t *st) {
    memset(st, 0, sizeof(*st));
    switch(kind) {
    case ASN_TIME_DATE:
        st->v[ASN_TIMEP_BASIC] = ASN_TIMEB_DATE;
        st->v[ASN_TIMEP_DATE] = ASN_TIMED_YMD;
        st->v[ASN_TIMEP_YEAR] = ASN_TIMEY_BASIC;
        break;
    case ASN_TIME_TIME_OF_DAY:
        st->v[ASN_TIMEP_BASIC] = ASN_TIMEB_TIME;
        st->v[ASN_TIMEP_TIME] = ASN_TIMET_HMS;
        st->v[ASN_TIMEP_LOCAL] = ASN_TIMEL_L;
        break;
    case ASN_TIME_DATE_TIME:
        st->v[ASN_TIMEP_BASIC] = ASN_TIMEB_DATE_TIME;
        st->v[ASN_TIMEP_DATE] = ASN_TIMED_YMD;
        st->v[ASN_TIMEP_YEAR] = ASN_TIMEY_BASIC;
        st->v[ASN_TIMEP_TIME] = ASN_TIMET_HMS;
        st->v[ASN_TIMEP_LOCAL] = ASN_TIMEL_L;
        break;
    case ASN_TIME_DURATION:
        st->v[ASN_TIMEP_BASIC] = ASN_TIMEB_INTERVAL;
        st->v[ASN_TIMEP_ITYPE] = ASN_TIMEI_D;
        break;
    default:
        break;
    }
}

int
asn_time_text_in_settings(const char *s, size_t len, const char *set,
                          size_t setlen) {
    asn_time_value_t v;
    asn_time_settings_t a, b;
    const char *why;

    if(asn_time_value_parse(s, len, &v)) return 0;
    if(asn_time_settings_parse(set, setlen, &a, &why)) return 1;
    asn_time_value_settings(&v, &b);
    return asn_time_settings_match(&a, &b);
}

/* ---- time points in order (X.680 51.12) ---- */

int
asn_time_point_order(const char *a, size_t alen, const char *b, size_t blen,
                     int *order) {
    asn_time_value_t x, y;
    asn_time_settings_t sx, sy;
    char *ca, *cb;
    const asn_time_point_t *px, *py;
    size_t na, nb;
    int cmp = 0;
    int ret = -1;

    if(asn_time_value_parse(a, alen, &x) || asn_time_value_parse(b, blen, &y))
        return -1;
    if(x.npoints != 1 || y.npoints != 1 || x.itype || y.itype || x.recur
       || y.recur)
        return -1;
    asn_time_value_settings(&x, &sx);
    asn_time_value_settings(&y, &sy);
    sx.v[ASN_TIMEP_MIDNIGHT] = sy.v[ASN_TIMEP_MIDNIGHT] = 0;
    if(memcmp(sx.v, sy.v, sizeof(sx.v)) || memcmp(sx.n, sy.n, sizeof(sx.n)))
        return -1;
    px = &x.point[0];
    py = &y.point[0];
    if(px->local == ASN_TIMEL_LD
       && (px->zsign != py->zsign || px->zhh != py->zhh || px->zmm != py->zmm))
        return -1;
    if(px->date && px->ylen != py->ylen) return -1;
    ca = (char *)malloc(alen + 1);
    cb = (char *)malloc(blen + 1);
    if(ca && cb) {
        int ia = asn_time_canonical(ASN_TIME_ANY, a, alen, ca);
        int ib = asn_time_canonical(ASN_TIME_ANY, b, blen, cb);
        if(ia >= 0 && ib >= 0) {
            na = (size_t)ia;
            nb = (size_t)ib;
            if(px->date) {
                /* the year first: a negative year is earlier the larger it is */
                int xs = px->ysign == '-', ys = py->ysign == '-';
                if(xs != ys) {
                    cmp = xs ? -1 : 1;
                } else {
                    cmp = memcmp(ca + px->year - px->start,
                                 cb + py->year - py->start, px->ylen);
                    if(xs) cmp = -cmp;
                }
            }
            if(!cmp) {
                size_t off = px->date ? px->year - px->start + px->ylen : 0;
                size_t rx = na - off, ry = nb - off;
                size_t m = rx < ry ? rx : ry;
                cmp = memcmp(ca + off, cb + off, m);
                if(!cmp && rx != ry) cmp = rx < ry ? -1 : 1;
            }
            *order = cmp < 0 ? -1 : cmp > 0 ? 1 : 0;
            ret = 0;
        }
    }
    free(ca);
    free(cb);
    return ret;
}

/* ---- a value with given settings ---- */

struct asn__sw {
    char *out;
    size_t cap;
    size_t n;
    int err;
    unsigned seed;
};

static void
asn__sw_c(struct asn__sw *w, char c) {
    if(w->n + 1 >= w->cap) { w->err = 1; return; }
    w->out[w->n++] = c;
}

/* A number below `bound` taken from the seed (no wrap around) */
static unsigned
asn__sw_rand(struct asn__sw *w, unsigned bound) {
    w->seed = (w->seed * 75u + 74u) % 65537u;
    return bound ? w->seed % bound : 0;
}

static void
asn__sw_num(struct asn__sw *w, unsigned v, int digits) {
    int i;
    char b[12];
    for(i = digits - 1; i >= 0; i--) {
        b[i] = (char)('0' + v % 10);
        v /= 10;
    }
    for(i = 0; i < digits; i++) asn__sw_c(w, b[i]);
}

static void
asn__sw_digits(struct asn__sw *w, size_t count, int nonzero_first, int zero) {
    size_t i;
    for(i = 0; i < count && !w->err; i++)
        asn__sw_c(w, zero ? '0'
                   : (char)('0' + (i == 0 && nonzero_first
                                       ? 1 + asn__sw_rand(w, 9)
                                       : asn__sw_rand(w, 10))));
}

static unsigned
asn__sw_pick(struct asn__sw *w, unsigned char given, unsigned bound) {
    return given ? (unsigned)given : 1 + asn__sw_rand(w, bound);
}

/* One point of the interval, or the value */
static void
asn__sw_point(struct asn__sw *w, const asn_time_settings_t *st, int basic,
              const unsigned *keep) {
    int has_date = basic == ASN_TIMEB_DATE || basic == ASN_TIMEB_DATE_TIME;
    int has_time = basic == ASN_TIMEB_TIME || basic == ASN_TIMEB_DATE_TIME;

    if(has_date) {
        unsigned date = keep[0], ykind = keep[1];
        size_t yn = (size_t)keep[2];
        int century = date == ASN_TIMED_C;

        if(ykind == ASN_TIMEY_NEGATIVE) asn__sw_c(w, '-');
        if(ykind == ASN_TIMEY_L) asn__sw_c(w, asn__sw_rand(w, 2) ? '+' : '-');
        if(ykind == ASN_TIMEY_L) {
            asn__sw_digits(w, century ? yn - 2 : yn, 1, 0);
        } else if(ykind == ASN_TIMEY_NEGATIVE) {
            asn__sw_num(w, 1 + asn__sw_rand(w, century ? 99 : 9999),
                        century ? 2 : 4);
        } else if(ykind == ASN_TIMEY_PROLEPTIC) {
            asn__sw_num(w, asn__sw_rand(w, century ? 15 : 1582),
                        century ? 2 : 4);
        } else {
            asn__sw_num(w, (century ? 15 : 1582)
                        + asn__sw_rand(w, century ? 85 : 8418),
                        century ? 2 : 4);
        }
        if(century) {
            asn__sw_c(w, 'C');
        } else if(date == ASN_TIMED_YM || date == ASN_TIMED_YMD) {
            asn__sw_c(w, '-');
            asn__sw_num(w, 1 + asn__sw_rand(w, 12), 2);
            if(date == ASN_TIMED_YMD) {
                asn__sw_c(w, '-');
                asn__sw_num(w, 1 + asn__sw_rand(w, 28), 2);
            }
        } else if(date == ASN_TIMED_YD) {
            asn__sw_c(w, '-');
            asn__sw_num(w, 1 + asn__sw_rand(w, 365), 3);
        } else if(date == ASN_TIMED_YW || date == ASN_TIMED_YWD) {
            asn__sw_c(w, '-');
            asn__sw_c(w, 'W');
            asn__sw_num(w, 1 + asn__sw_rand(w, 52), 2);
            if(date == ASN_TIMED_YWD) {
                asn__sw_c(w, '-');
                asn__sw_num(w, 1 + asn__sw_rand(w, 7), 1);
            }
        }
        if(has_time) asn__sw_c(w, 'T');
    }
    if(has_time) {
        unsigned tk = keep[3], midnight = keep[4], local = keep[5];
        size_t fn = (size_t)keep[6];
        unsigned unit = tk > 3 ? tk - 3 : tk;
        unsigned hour;

        if(midnight == ASN_TIMEM_START) hour = 0;
        else if(midnight == ASN_TIMEM_END) hour = 24;
        else hour = 1 + asn__sw_rand(w, 23);
        asn__sw_num(w, hour, 2);
        if(unit >= 2) {
            asn__sw_c(w, ':');
            asn__sw_num(w, midnight ? 0 : asn__sw_rand(w, 60), 2);
        }
        if(unit >= 3) {
            asn__sw_c(w, ':');
            asn__sw_num(w, midnight ? 0 : asn__sw_rand(w, 61), 2);
        }
        if(tk > 3) {
            asn__sw_c(w, asn__sw_rand(w, 2) ? ',' : '.');
            asn__sw_digits(w, fn, 0, midnight != 0);
        }
        if(local == ASN_TIMEL_Z) {
            asn__sw_c(w, 'Z');
        } else if(local == ASN_TIMEL_LD) {
            unsigned hh = asn__sw_rand(w, 15);
            unsigned neg = asn__sw_rand(w, 2);
            unsigned half = asn__sw_rand(w, 2);
            if(neg && !hh && !half) neg = 0;
            asn__sw_c(w, neg ? '-' : '+');
            asn__sw_num(w, hh, 2);
            if(half) {
                asn__sw_c(w, ':');
                asn__sw_num(w, 30, 2);
            }
        }
    }
    (void)st;
}

int
asn_time_sample(const asn_time_settings_t *st, unsigned seed, char *out,
                size_t cap) {
    struct asn__sw w;
    int basic = st->v[ASN_TIMEP_BASIC];
    unsigned keep[7];
    unsigned itype, sepoint = 0;
    static const char *const durs[] = {"P1Y2M3DT4H5M6S", "PT0.5S", "P2W",
                                        "P1DT0H", "PT36H", "P3M", "P0D"};
    int i;

    w.out = out;
    w.cap = cap;
    w.n = 0;
    w.err = 0;
    w.seed = seed % 65537u;
    if(!basic) {
        int cand[5];
        int count = 0;
        for(i = ASN_TIMEB_DATE; i <= ASN_TIMEB_REC_INTERVAL; i++) {
            int p, ok = 1;
            for(p = 0; p < ASN_TIMEP_COUNT; p++)
                if(st->v[p] && asn__ps_prohibited(i, p)) ok = 0;
            if(i == ASN_TIMEB_DATE_TIME && st->v[ASN_TIMEP_DATE]
               && st->v[ASN_TIMEP_DATE] != ASN_TIMED_YMD
               && st->v[ASN_TIMEP_DATE] != ASN_TIMED_YD
               && st->v[ASN_TIMEP_DATE] != ASN_TIMED_YWD)
                ok = 0;
            if(ok) cand[count++] = i;
        }
        if(!count) return -1;
        basic = cand[asn__sw_rand(&w, (unsigned)count)];
    }
    if(basic == ASN_TIMEB_INTERVAL || basic == ASN_TIMEB_REC_INTERVAL) {
        itype = asn__sw_pick(&w, st->v[ASN_TIMEP_ITYPE], 4);
        if(st->v[ASN_TIMEP_SEPOINT]) {
            sepoint = st->v[ASN_TIMEP_SEPOINT];
        } else if(st->v[ASN_TIMEP_DATE] || st->v[ASN_TIMEP_YEAR]) {
            sepoint = st->v[ASN_TIMEP_TIME] || st->v[ASN_TIMEP_LOCAL]
                      ? ASN_TIMEB_DATE_TIME : ASN_TIMEB_DATE;
        } else if(st->v[ASN_TIMEP_TIME] || st->v[ASN_TIMEP_LOCAL]
                  || st->v[ASN_TIMEP_MIDNIGHT]) {
            sepoint = ASN_TIMEB_TIME;
        } else {
            sepoint = 1 + asn__sw_rand(&w, 3);
        }
        if(basic == ASN_TIMEB_REC_INTERVAL) {
            asn__sw_c(&w, 'R');
            if(st->v[ASN_TIMEP_RECUR] == ASN_TIMER_N)
                asn__sw_digits(&w, st->n[ASN_TIMEP_RECUR], 1, 0);
            else if(!st->v[ASN_TIMEP_RECUR] && asn__sw_rand(&w, 2))
                asn__sw_digits(&w, 1 + asn__sw_rand(&w, 3), 1, 0);
            asn__sw_c(&w, '/');
        }
    } else {
        itype = 0;
        sepoint = (unsigned)basic;
    }
    /* the settings of a point */
    keep[0] = asn__sw_pick(&w, st->v[ASN_TIMEP_DATE], 7);
    if(sepoint == ASN_TIMEB_DATE_TIME && !st->v[ASN_TIMEP_DATE]) {
        static const unsigned ok[3] = {ASN_TIMED_YMD, ASN_TIMED_YD,
                                       ASN_TIMED_YWD};
        keep[0] = ok[asn__sw_rand(&w, 3)];
    }
    /* A date of reduced accuracy is not followed by a time (ISO 8601 4.3.3 c) */
    if(sepoint == ASN_TIMEB_DATE_TIME && keep[0] != ASN_TIMED_YMD
       && keep[0] != ASN_TIMED_YD && keep[0] != ASN_TIMED_YWD)
        return -1;
    keep[1] = asn__sw_pick(&w, st->v[ASN_TIMEP_YEAR], 4);
    keep[2] = (unsigned)(st->v[ASN_TIMEP_YEAR] == ASN_TIMEY_L
                         && st->n[ASN_TIMEP_YEAR] < 1000
                         ? st->n[ASN_TIMEP_YEAR] : 5);
    if(keep[1] == ASN_TIMEY_L && st->v[ASN_TIMEP_YEAR] == ASN_TIMEY_L
       && st->n[ASN_TIMEP_YEAR] >= 1000)
        return -1;
    if(keep[1] == ASN_TIMEY_L && keep[0] == ASN_TIMED_C && keep[2] < 5)
        keep[2] = 5;
    keep[3] = asn__sw_pick(&w, st->v[ASN_TIMEP_TIME], 6);
    keep[4] = st->v[ASN_TIMEP_MIDNIGHT];
    keep[5] = asn__sw_pick(&w, st->v[ASN_TIMEP_LOCAL], 3);
    keep[6] = keep[3] > 3 ? (st->v[ASN_TIMEP_TIME] ? (unsigned)st->n[ASN_TIMEP_TIME]
                                                    : 1 + asn__sw_rand(&w, 3))
                          : 0;
    if(st->v[ASN_TIMEP_TIME] > 3 && st->n[ASN_TIMEP_TIME] >= 1000) return -1;
    if(basic == ASN_TIMEB_INTERVAL || basic == ASN_TIMEB_REC_INTERVAL) {
        const char *dur = durs[asn__sw_rand(&w, 7)];
        if(itype == ASN_TIMEI_D) {
            for(; *dur; dur++) asn__sw_c(&w, *dur);
        } else if(itype == ASN_TIMEI_SE) {
            asn__sw_point(&w, st, (int)sepoint, keep);
            asn__sw_c(&w, '/');
            asn__sw_point(&w, st, (int)sepoint, keep);
        } else if(itype == ASN_TIMEI_SD) {
            asn__sw_point(&w, st, (int)sepoint, keep);
            asn__sw_c(&w, '/');
            for(; *dur; dur++) asn__sw_c(&w, *dur);
        } else {
            for(; *dur; dur++) asn__sw_c(&w, *dur);
            asn__sw_c(&w, '/');
            asn__sw_point(&w, st, (int)sepoint, keep);
        }
    } else {
        asn__sw_point(&w, st, basic, keep);
    }
    if(w.err) return -1;
    w.out[w.n] = '\0';
    return (int)w.n;
}

/* ---- the encodings chosen by the settings (X.691 32.1, X.696 29.1) ---- */

struct asn__rows {
    int main, drow, trow;
    size_t n;
};

/* The row 1 to 14 of X.691 Table 2 for Date and Year; -1 if not known */
static int
asn__row_date(const asn_time_settings_t *st) {
    static const unsigned char first[] = {0, 1, 3, 5, 7, 9, 11, 13};
    unsigned d = st->v[ASN_TIMEP_DATE], y = st->v[ASN_TIMEP_YEAR];
    if(!d || !y) return -1;
    return first[d] + (y == ASN_TIMEY_NEGATIVE || y == ASN_TIMEY_L ? 1 : 0);
}

/* The row 15 to 32 for Time and Local-or-UTC; -1 if not known */
static int
asn__row_time(const asn_time_settings_t *st, size_t *n) {
    unsigned t = st->v[ASN_TIMEP_TIME], l = st->v[ASN_TIMEP_LOCAL];
    int frac;
    if(!t || !l) return -1;
    frac = t > ASN_TIMET_HMS;
    if(frac) *n = st->n[ASN_TIMEP_TIME];
    return (frac ? 24 : 15) + 3 * (int)((frac ? t - 3 : t) - 1) + (int)(l - 1);
}

static int
asn__date_in_datetime(unsigned d) {
    return d == ASN_TIMED_YMD || d == ASN_TIMED_YD || d == ASN_TIMED_YWD;
}

/* 0: rows known, 1: no value has these settings, -1: not known */
static int
asn__rows_of(const asn_time_settings_t *st, struct asn__rows *r) {
    int basic = st->v[ASN_TIMEP_BASIC];
    int rec = basic == ASN_TIMEB_REC_INTERVAL;
    unsigned it, sp;

    memset(r, 0, sizeof(*r));
    switch(basic) {
    case ASN_TIMEB_DATE:
        r->drow = asn__row_date(st);
        r->main = r->drow;
        return r->drow < 0 ? -1 : 0;
    case ASN_TIMEB_TIME:
        r->trow = asn__row_time(st, &r->n);
        r->main = r->trow;
        return r->trow < 0 ? -1 : 0;
    case ASN_TIMEB_DATE_TIME:
        sp = ASN_TIMEB_DATE_TIME;
        r->main = 33;
        break;
    case ASN_TIMEB_INTERVAL:
    case ASN_TIMEB_REC_INTERVAL:
        it = st->v[ASN_TIMEP_ITYPE];
        if(!it) return -1;
        if(it == ASN_TIMEI_D) {
            r->main = rec ? 47 : 37;
            return 0;
        }
        sp = st->v[ASN_TIMEP_SEPOINT];
        if(!sp) return -1;
        r->main = (it == ASN_TIMEI_SE ? (rec ? 44 : 34)
                   : it == ASN_TIMEI_SD ? (rec ? 48 : 38) : (rec ? 51 : 41))
                  + (int)sp - 1;
        break;
    default:
        return -1;
    }
    if(sp == ASN_TIMEB_DATE || sp == ASN_TIMEB_DATE_TIME) {
        r->drow = asn__row_date(st);
        if(r->drow < 0) return -1;
        /* ISO 8601 4.3.3 c): rows 7, 8, 9, 10, 13 and 14 only */
        if(sp == ASN_TIMEB_DATE_TIME
           && !asn__date_in_datetime(st->v[ASN_TIMEP_DATE]))
            return 1;
    }
    if(sp == ASN_TIMEB_TIME || sp == ASN_TIMEB_DATE_TIME) {
        r->trow = asn__row_time(st, &r->n);
        if(r->trow < 0) return -1;
    }
    return 0;
}

struct asn__oer {
    int form, date, time, local;
    size_t n;
};

/* 0: the form is known (it may be the string), 1: no value */
static int
asn__oer_of(const asn_time_settings_t *st, struct asn__oer *o) {
    unsigned d = st->v[ASN_TIMEP_DATE], t = st->v[ASN_TIMEP_TIME];
    unsigned l = st->v[ASN_TIMEP_LOCAL];
    int date_ok = d == ASN_TIMED_Y || d == ASN_TIMED_YM || d == ASN_TIMED_YMD;
    int time_ok = l && (t == ASN_TIMET_H || t == ASN_TIMET_HM
                        || t == ASN_TIMET_HMS || t == ASN_TIMET_HMSF);

    memset(o, 0, sizeof(*o));
    switch(st->v[ASN_TIMEP_BASIC]) {
    case ASN_TIMEB_DATE:
        if(date_ok) {
            o->form = ASN_OERF_DATE;
            o->date = (int)d;
        }
        break;
    case ASN_TIMEB_TIME:
        if(time_ok) {
            o->form = ASN_OERF_TIME;
            o->time = t == ASN_TIMET_HMSF ? 4 : (int)t;
            o->local = (int)l;
            o->n = t == ASN_TIMET_HMSF ? st->n[ASN_TIMEP_TIME] : 0;
        }
        break;
    case ASN_TIMEB_DATE_TIME:
        if(d && !asn__date_in_datetime(d)) return 1;
        if(d == ASN_TIMED_YMD && time_ok) {
            o->form = ASN_OERF_DATE_TIME;
            o->date = (int)d;
            o->time = t == ASN_TIMET_HMSF ? 4 : (int)t;
            o->local = (int)l;
            o->n = t == ASN_TIMET_HMSF ? st->n[ASN_TIMEP_TIME] : 0;
        }
        break;
    case ASN_TIMEB_INTERVAL:
        if(st->v[ASN_TIMEP_ITYPE] == ASN_TIMEI_D) o->form = ASN_OERF_DURATION;
        break;
    default:
        break;
    }
    return 0;
}

int
asn_time_box_merge(const asn_time_settings_t *a, const asn_time_settings_t *b,
                   asn_time_settings_t *out) {
    int i;
    for(i = 0; i < ASN_TIMEP_COUNT; i++) {
        if(a->v[i] && b->v[i]) {
            if(a->v[i] != b->v[i] || a->n[i] != b->n[i]) return -1;
            out->v[i] = a->v[i];
            out->n[i] = a->n[i];
        } else if(a->v[i]) {
            out->v[i] = a->v[i];
            out->n[i] = a->n[i];
        } else {
            out->v[i] = b->v[i];
            out->n[i] = b->n[i];
        }
    }
    /* Table 13: a property that the Basic setting prohibits has no value */
    if(out->v[ASN_TIMEP_BASIC]) {
        for(i = 0; i < ASN_TIMEP_COUNT; i++) {
            if(out->v[i] && asn__ps_prohibited(out->v[ASN_TIMEP_BASIC], i))
                return -1;
        }
    }
    return 0;
}

void
asn_time_rows_select(const asn_time_settings_t *boxes, size_t count,
                     asn_time_rowsel_t *out) {
    struct asn__rows first, r;
    struct asn__oer ofirst, o;
    int have = 0, per_ok = 1, oer_ok = 1;
    size_t i;

    memset(out, 0, sizeof(*out));
    memset(&first, 0, sizeof(first));
    memset(&ofirst, 0, sizeof(ofirst));
    for(i = 0; i < count; i++) {
        int pr = asn__rows_of(&boxes[i], &r);
        int orr = asn__oer_of(&boxes[i], &o);
        if(pr == 1 || orr == 1) continue;   /* no value in this box */
        if(!have) {
            first = r;
            ofirst = o;
            have = 1;
            if(pr < 0) per_ok = 0;
            continue;
        }
        if(pr < 0 || r.main != first.main || r.drow != first.drow
           || r.trow != first.trow || r.n != first.n)
            per_ok = 0;
        if(o.form != ofirst.form || o.date != ofirst.date
           || o.time != ofirst.time || o.local != ofirst.local
           || o.n != ofirst.n)
            oer_ok = 0;
    }
    if(!have) return;
    if(per_ok) {
        out->per_row = (unsigned char)first.main;
        out->per_drow = (unsigned char)first.drow;
        out->per_trow = (unsigned char)first.trow;
        out->per_n = first.n;
    }
    if(oer_ok) {
        out->oer_form = (unsigned char)ofirst.form;
        out->oer_date = (unsigned char)ofirst.date;
        out->oer_time = (unsigned char)ofirst.time;
        out->oer_local = (unsigned char)ofirst.local;
        out->oer_n = ofirst.n;
    }
}

void
asn_time_value_rows(const asn_time_settings_t *st, asn_time_rowsel_t *out) {
    asn_time_rowsel_t sel;
    asn_time_rows_select(st, 1, &sel);
    *out = sel;
}
