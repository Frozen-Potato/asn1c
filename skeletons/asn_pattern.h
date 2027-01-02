/*
 * ASN.1 regular expressions (X.680 Annex A), as PATTERN uses them.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_PATTERN_H
#define ASN_PATTERN_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Is the entire string in the set of the entire expression (X.680 51.9.2)?
 * The expression is UTF-8; `width` is the number of octets of a character of
 * the string: 1, 2 or 4 (big endian), or 0 for UTF-8.
 * Returns 1 (yes), 0 (no, or the string is malformed) or -1 where this is not
 * decided: \N{..}, a malformed or very large expression, no memory.
 * The time is proportional to the lengths of both: nothing is tried again.
 */
int asn_pattern_match(const char *pattern, size_t pattern_size,
                      const void *str, size_t str_size, int width);

#ifdef __cplusplus
}
#endif

#endif /* ASN_PATTERN_H */
