/*-
 * The character form of the values of the time types of X.680 clause 38
 * (the useful types DATE, TIME-OF-DAY, DATE-TIME and DURATION, and TIME
 * with its property settings, Tables 6 and 7). This file
 * and asn_time_parse.c use nothing but the C library: the compiler and the
 * runtime share them, so that both agree on what a value is.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	ASN_TIME_PARSE_H
#define	ASN_TIME_PARSE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum asn_time_kind {
    ASN_TIME_DATE,          /* YYYY-MM-DD */
    ASN_TIME_TIME_OF_DAY,   /* hh:mm:ss */
    ASN_TIME_DATE_TIME,     /* YYYY-MM-DDThh:mm:ss */
    ASN_TIME_DURATION,      /* P... (X.680 38.3.6) */
    ASN_TIME_ANY            /* TIME: every notation of X.680 Table 7 */
} asn_time_kind_e;

/* The components of a duration, most significant first */
enum asn_duration_part {
    ASN_DURATION_YEARS,
    ASN_DURATION_MONTHS,
    ASN_DURATION_WEEKS,
    ASN_DURATION_DAYS,
    ASN_DURATION_HOURS,
    ASN_DURATION_MINUTES,
    ASN_DURATION_SECONDS,
    ASN_DURATION_PARTS
};

/*
 * A parsed value. The digits of a duration point into the parsed text:
 * they have no limit of length.
 */
typedef struct asn_time_s {
    int year, month, day;           /* DATE, DATE-TIME */
    int hour, minute, second;       /* TIME-OF-DAY, DATE-TIME */
    struct {
        const char *digits;         /* The integral part; 0 if absent */
        size_t len;
    } part[ASN_DURATION_PARTS];
    int fraction_part;              /* The part with a fraction, or -1 */
    const char *fraction;           /* Its digits after the decimal sign */
    size_t fraction_len;
} asn_time_t;

/*
 * Check that the `len` characters of `s` are the notation of a value of the
 * type, and fill *t. Returns 0, or -1 when they are not.
 */
int asn_time_parse(asn_time_kind_e kind, const char *s, size_t len,
                   asn_time_t *t);

/*
 * Write the canonical notation of the value (X.690 11.9, X.693 9.13): for a
 * DURATION the decimal sign is a full stop and no zero component but the
 * least significant is kept; the others are canonical as they stand. It is
 * never longer than the input, so `out` needs `len` bytes. Returns its
 * length, or -1 when the input is no value. Equal abstract values have equal
 * canonical notations, and those of DATE, TIME-OF-DAY and DATE-TIME order
 * as the values do (X.680 38.2.2).
 */
int asn_time_canonical(asn_time_kind_e kind, const char *s, size_t len,
                       char *out);

/*
 * Compare the values written by two canonical DURATION notations for a
 * duration range (X.680 51.11): both must consist of the same components
 * apart from the value of the least significant, which has the same number
 * of fraction digits in both. Stores -1, 0 or 1 for a < b, a == b, a > b in
 * *order and returns 0, or returns -1 when the two are not comparable so.
 * The notations must be canonical (asn_time_canonical()).
 */
int asn_duration_order(const char *a, size_t alen, const char *b, size_t blen,
                       int *order);


/*
 * TIME: the properties and settings of X.680 Table 6, and the notation of
 * Table 7. A value is its notation without the quotes; the digits of years,
 * fractions and recurrences have no limit of length.
 */
enum asn_time_property {
    ASN_TIMEP_BASIC, ASN_TIMEP_DATE, ASN_TIMEP_YEAR, ASN_TIMEP_TIME,
    ASN_TIMEP_LOCAL, ASN_TIMEP_ITYPE, ASN_TIMEP_SEPOINT, ASN_TIMEP_RECUR,
    ASN_TIMEP_MIDNIGHT,
    ASN_TIMEP_COUNT
};
/* The settings; 0 is "no setting" */
enum { ASN_TIMEB_DATE = 1, ASN_TIMEB_TIME, ASN_TIMEB_DATE_TIME,
       ASN_TIMEB_INTERVAL, ASN_TIMEB_REC_INTERVAL };
enum { ASN_TIMED_C = 1, ASN_TIMED_Y, ASN_TIMED_YM, ASN_TIMED_YMD,
       ASN_TIMED_YD, ASN_TIMED_YW, ASN_TIMED_YWD };
enum { ASN_TIMEY_BASIC = 1, ASN_TIMEY_PROLEPTIC, ASN_TIMEY_NEGATIVE,
       ASN_TIMEY_L };   /* L: n digits in the year */
enum { ASN_TIMET_H = 1, ASN_TIMET_HM, ASN_TIMET_HMS, ASN_TIMET_HF,
       ASN_TIMET_HMF, ASN_TIMET_HMSF };  /* the F ones: n decimals */
enum { ASN_TIMEL_L = 1, ASN_TIMEL_Z, ASN_TIMEL_LD };
enum { ASN_TIMEI_SE = 1, ASN_TIMEI_D, ASN_TIMEI_SD, ASN_TIMEI_DE };
enum { ASN_TIMER_UNLIMITED = 1, ASN_TIMER_N };   /* Rn: n digits */
enum { ASN_TIMEM_START = 1, ASN_TIMEM_END, ASN_TIMEM_BOTH };

typedef struct asn_time_settings_s {
    unsigned char v[ASN_TIMEP_COUNT];
    size_t n[ASN_TIMEP_COUNT];  /* of Year=Ln, Time=HFn.., Recurrence=Rn */
} asn_time_settings_t;

typedef struct asn_time_point_s {
    int date;                   /* ASN_TIMED_*, 0 if no date */
    int ystyle;                 /* 1: 4 digits, 2: "-" and 4, 3: sign and n */
    char ysign;                 /* 0, '+' or '-' */
    size_t year, ylen;          /* offset and number of the digits */
    int century;                /* the year is a century (Date=C) */
    int ykind;                  /* ASN_TIMEY_*, 0 if no year */
    int has_t;                  /* "T" before the time */
    int time;                   /* ASN_TIMET_*, 0 if no time */
    size_t flen;                /* digits of the fraction */
    int midnight;               /* ASN_TIMEM_* */
    int local;                  /* ASN_TIMEL_*, 0 if no time */
    char zsign;
    int zhh, zmm;
    size_t zpos, zend;          /* the text of the time difference */
    int zomitted;               /* taken from the start point */
    size_t start, end;          /* its text */
    size_t tstart;              /* where the time of day begins */
} asn_time_point_t;

typedef struct asn_time_value_s {
    int basic;                  /* ASN_TIMEB_* */
    int itype;                  /* ASN_TIMEI_*, 0 if no interval */
    int npoints;                /* 0 to 2 */
    asn_time_point_t point[2];
    size_t dstart, dlen;        /* the duration, dlen 0 if none */
    int recur;                  /* ASN_TIMER_* */
    size_t rlen;                /* digits of the number of recurrences */
    size_t body;                /* the interval after "R.../" */
    int item_is_duration[2];    /* order of the parts of an interval */
    int nitems;
} asn_time_value_t;

/* Canonical DURATION components (0..6), fraction (7), its digit
 * count (8) and value (9), or recurrence digit count (10).
 * A null bound tests presence. Otherwise side is -1 for equality,
 * 1 for a lower bound or 0 for an upper bound. */
int asn_time_part_test(const char *canon, int part, const char *bound,
                       int side, int open);
/* Parse `len` characters of TIME notation. Returns 0, or -1. */
int asn_time_value_parse(const char *s, size_t len, asn_time_value_t *v);
/* The settings of Table 6 that the value has */
void asn_time_value_settings(const asn_time_value_t *v,
                             asn_time_settings_t *st);
/*
 * The text of a SETTINGS constraint (X.680 51.10). Returns 0, or -1 and
 * a message in *why. The pairs that Table 13 prohibits are refused.
 */
int asn_time_settings_parse(const char *s, size_t len,
                            asn_time_settings_t *st, const char **why);
/* X.680 51.10.5: is a value with the settings `val` in the subtype `set` */
int asn_time_settings_match(const asn_time_settings_t *set,
                            const asn_time_settings_t *val);
/* The settings that every value of a type has (DATE, ..., ASN_TIME_ANY: none) */
void asn_time_kind_settings(asn_time_kind_e kind, asn_time_settings_t *st);
/*
 * Compare two time points of one time scale for a time point range (X.680
 * 51.12): the settings must be equal but for Midnight, and the time
 * difference. Stores -1, 0 or 1 and returns 0, or returns -1.
 */
int asn_time_point_order(const char *a, size_t alen, const char *b,
                         size_t blen, int *order);
/*
 * Write a value that has the settings (the others are chosen by `seed`).
 * Returns the length, or -1 when it would not fit in `cap`.
 */
int asn_time_sample(const asn_time_settings_t *st, unsigned seed, char *out,
                    size_t cap);
/* Does the value `s` have the settings written `set` (a SETTINGS string)? */
int asn_time_text_in_settings(const char *s, size_t len, const char *set,
                              size_t setlen);


/*
 * The encoding of the values of a TIME subtype is chosen from the property
 * settings that all its abstract values have (X.691 32.1.2, X.696 29.1).
 * A "box" is the set of values that SETTINGS text describes (X.680 51.10.5).
 */
enum { ASN_OERF_STRING = 0, ASN_OERF_DATE, ASN_OERF_TIME,
       ASN_OERF_DATE_TIME, ASN_OERF_DURATION };

typedef struct asn_time_rowsel_s {
    unsigned char per_row;          /* 1 to 53 of X.691 Table 2, 0: 32.11 */
    unsigned char per_drow;         /* the date row 1 to 14 it uses, or 0 */
    unsigned char per_trow;         /* the time row 15 to 32 it uses, or 0 */
    unsigned char oer_form;         /* ASN_OERF_*, 0: X.696 29.1.6 */
    unsigned char oer_date;         /* ASN_TIMED_Y, _YM or _YMD */
    unsigned char oer_time;         /* 1 H, 2 HM, 3 HMS, 4 HMSFn */
    unsigned char oer_local;        /* ASN_TIMEL_* */
    size_t per_n, oer_n;            /* the n of Time=..Fn */
} asn_time_rowsel_t;

/* The intersection of two boxes; -1 if no value is in both */
int asn_time_box_merge(const asn_time_settings_t *a,
                       const asn_time_settings_t *b,
                       asn_time_settings_t *out);
/*
 * The rows for the union of `count` boxes. The result is exact: a row is
 * chosen only if every value of every box belongs to it.
 */
void asn_time_rows_select(const asn_time_settings_t *boxes, size_t count,
                          asn_time_rowsel_t *out);
/* The rows of one abstract value (its settings are all known) */
void asn_time_value_rows(const asn_time_settings_t *st,
                         asn_time_rowsel_t *out);

#ifdef __cplusplus
}
#endif

#endif	/* ASN_TIME_PARSE_H */
