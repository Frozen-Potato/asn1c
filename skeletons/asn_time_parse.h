/*-
 * The character form of the values of the time types of X.680 clause 38
 * (the useful types DATE, TIME-OF-DAY, DATE-TIME and DURATION). This file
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
    ASN_TIME_DURATION       /* P... (X.680 38.3.6) */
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

#ifdef __cplusplus
}
#endif

#endif	/* ASN_TIME_PARSE_H */
