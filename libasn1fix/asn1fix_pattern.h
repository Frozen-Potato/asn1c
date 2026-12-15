#ifndef ASN1FIX_PATTERN_H
#define ASN1FIX_PATTERN_H

#include <stddef.h>
#include <stdint.h>

/* Validate an ASN.1 regular expression per X.680 Annex A.
 * Returns 0 if valid (including patterns with \N{...}), -1 if invalid. */
int asn1f_pattern_validate(const char *pat, size_t plen);

/* Match an entire string against an ASN.1 regular expression (X.680 51.9.2).
 * Returns 1 if matched, 0 if not matched, -1 if undecided (e.g. \N{...}). */
int asn1f_pattern_match(const char *pat, size_t plen,
                        const uint8_t *str, size_t slen, int wide);

#endif /* ASN1FIX_PATTERN_H */
