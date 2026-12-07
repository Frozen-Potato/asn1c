/*
 * asn1cgo shared Flat primitives.
 * Hand-authored; included by every unit's _flat.h.
 */
#ifndef ASN1CGO_RT_TYPES_H
#define ASN1CGO_RT_TYPES_H

#include <stddef.h>
#include <stdint.h>

/*
 * Bytes-shaped Flat member, used for OCTET STRING, all the character string
 * types (PrintableString/UTF8String/...), OBJECT IDENTIFIER, REAL-as-
 * bytes, and the big INTEGER_t row. `buf` points into the owning arena for
 * `_from_tree` output, or into the Go-side malloc'd block for encode (Flat
 * is read-only to the C side). Owned by the enclosing block's
 * lifetime either way.
 *
 * `len` is in bytes. There is intentionally no NUL terminator carried: the
 * codec layer copies the exact `len` bytes.
 */
typedef struct asn1cgo_bytes_flat {
    uint8_t *buf;
    size_t   len;
} asn1cgo_bytes_flat;

/*
 * BIT STRING Flat: {buf, len, bits_unused}.
 */
typedef struct asn1cgo_bits_flat {
    uint8_t *buf;
    size_t   len;          /* byte length of buf */
    int32_t  bits_unused;  /* 0..7 in the final byte */
} asn1cgo_bits_flat;

/*
 * The unknown alternative of an open type (asn1c -fopen-type-unknown): the
 * value of an id the extensible object set does not know, as received.
 * codec is OPEN_TYPE_raw_codec_e (OPEN_TYPE_raw.h), raw the octets.
 */
typedef struct asn1cgo_raw_flat {
    int64_t            codec;
    asn1cgo_bytes_flat raw;
} asn1cgo_raw_flat;

/*
 * The unknown alternative of an extensible CHOICE (asn1c
 * -fopen-type-unknown): an alternative a later version of the module added,
 * as received. codec is CHOICE_unknown_codec_e (CHOICE_unknown.h), index the
 * extension addition number (PER only), raw the octets.
 */
typedef struct asn1cgo_cu_flat {
    int64_t            codec;
    int64_t            index;
    asn1cgo_bytes_flat raw;
} asn1cgo_cu_flat;

/* The Flat layout needs 8-byte pointers and size_t (amd64 and arm64, on
 * Linux and on Windows); the width of long does not matter. Anything else
 * fails here, not in a layout.go constant check. */
_Static_assert(sizeof(size_t) == 8, "sizeof(size_t)");
_Static_assert(sizeof(void *) == 8, "sizeof(void *)");

/* The Go glue writes the two members at these offsets. */
_Static_assert(sizeof(asn1cgo_raw_flat) == 24, "sizeofRawFlat");
_Static_assert(offsetof(asn1cgo_raw_flat, raw) == 8, "offRawFlatRaw");
_Static_assert(sizeof(asn1cgo_cu_flat) == 32, "sizeofCuFlat");
_Static_assert(offsetof(asn1cgo_cu_flat, index) == 8, "offCuFlatIndex");
_Static_assert(offsetof(asn1cgo_cu_flat, raw) == 16, "offCuFlatRaw");

#endif /* ASN1CGO_RT_TYPES_H */
