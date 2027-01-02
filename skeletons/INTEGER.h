/*-
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_INTEGER_H_
#define	_INTEGER_H_

#include <asn_application.h>
#include <asn_codecs_prim.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef ASN__PRIMITIVE_TYPE_t INTEGER_t;

extern asn_TYPE_descriptor_t asn_DEF_INTEGER;
extern asn_TYPE_operation_t asn_OP_INTEGER;

/* Map with <tag> to integer value association */
typedef struct asn_INTEGER_enum_map_s {
	asn_int_t		 nat_value;	/* associated native integer value */
	size_t		 enum_len;	/* strlen("tag") */
	const char	*enum_name;	/* "tag" */
} asn_INTEGER_enum_map_t;

/* This type describes an enumeration for INTEGER and ENUMERATED types */
typedef struct asn_INTEGER_specifics_s {
	const asn_INTEGER_enum_map_t *value2enum;	/* N -> "tag"; sorted by N */
	const unsigned int *enum2value;		/* "tag" => N; sorted by tag */
	int map_count;				/* Elements in either map */
	int extension;				/* This map is extensible */
	int strict_enumeration;			/* Enumeration set is fixed */
	int field_width;			/* Size of native integer */
	int field_unsigned;			/* Signed=0, unsigned=1 */
} asn_INTEGER_specifics_t;

#define INTEGER_free    ASN__PRIMITIVE_TYPE_free
ber_type_decoder_f INTEGER_decode_ber;
/* Nonzero when the contents have a redundant first octet (X.690 8.3.2) */
int INTEGER__redundant_octet(const uint8_t *buf, size_t size);
#define INTEGER_constraint	asn_generic_no_constraint
asn_struct_print_f INTEGER_print;
asn_struct_compare_f INTEGER_compare;
der_type_encoder_f INTEGER_encode_der;
xer_type_decoder_f INTEGER_decode_xer;
xer_type_encoder_f INTEGER_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f INTEGER_decode_jer;
jer_type_encoder_f INTEGER_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
oer_type_decoder_f INTEGER_decode_oer;
oer_type_encoder_f INTEGER_encode_oer;
per_type_decoder_f INTEGER_decode_uper;
per_type_encoder_f INTEGER_encode_uper;
per_type_decoder_f INTEGER_decode_aper;
per_type_encoder_f INTEGER_encode_aper;
asn_random_fill_f  INTEGER_random_fill;
/* For the random fill of INTEGER and of NativeInteger */
void INTEGER__random_permitted(const asn_TYPE_descriptor_t *td,
                               const asn_encoding_constraints_t *constraints,
                               void *st, int (*put)(void *st, intmax_t v),
                               intmax_t value, int nonnegative);

/***********************************
 * Some handy conversion routines. *
 ***********************************/

/*
 * Natiwe size-independent conversion of native integers to/from INTEGER.
 * (l_size) is in bytes.
 * Returns 0 if it was possible to convert, -1 otherwise.
 * -1/EINVAL: Mandatory argument missing
 * -1/ERANGE: Value encoded is out of range for long representation
 * -1/ENOMEM: Memory allocation failed (in asn_*2INTEGER()).
 */
int asn_INTEGER2imax(const INTEGER_t *i, intmax_t *l);
int asn_INTEGER2umax(const INTEGER_t *i, uintmax_t *l);
int asn_imax2INTEGER(INTEGER_t *i, intmax_t l);
int asn_umax2INTEGER(INTEGER_t *i, uintmax_t l);

/*
 * Write the exact decimal text of an INTEGER of any length through the
 * callback. Returns the bytes written, or -1.
 */
ssize_t INTEGER__print_decimal(const INTEGER_t *i, asn_app_consume_bytes_f *cb,
                               void *app_key);

/*
 * Set an INTEGER from decimal digits (at least one) of any length with an
 * optional negative sign. Returns 0, or -1 on memory shortage.
 */
int INTEGER__set_decimal(INTEGER_t *st, const char *digits, size_t ndigits,
                         int negative);

/*
 * Size-specific conversion helpers.
 */
int asn_INTEGER2long(const INTEGER_t *i, long *l);
int asn_INTEGER2ulong(const INTEGER_t *i, unsigned long *l);
int asn_long2INTEGER(INTEGER_t *i, long l);
int asn_ulong2INTEGER(INTEGER_t *i, unsigned long l);
int asn_int642INTEGER(INTEGER_t *i, int64_t l);
int asn_uint642INTEGER(INTEGER_t *i, uint64_t l);
/*
 * Fixed-width 64-bit readers, independent of the width of long/intmax_t.
 * -1/ERANGE if the value does not fit; asn_INTEGER2uint64() also rejects
 * every negative INTEGER with -1/ERANGE.
 */
int asn_INTEGER2int64(const INTEGER_t *i, int64_t *l);
int asn_INTEGER2uint64(const INTEGER_t *i, uint64_t *l);

/*
 * Compare an INTEGER with a constant of any size, by value. The bound is a
 * big-endian two's complement number of bound_size octets (the generated
 * constraint checks use it for bounds that no C integer type holds).
 * Returns a negative number if (i) is less than the bound, zero if they are
 * equal and a positive number if (i) is greater. Redundant leading 0x00 or
 * 0xFF octets in either operand are allowed; an INTEGER with no octets (or
 * a NULL (i)) is zero, and so is a bound of zero octets.
 */
int asn_INTEGER_cmp_bound(const INTEGER_t *i, const uint8_t *bound,
                          size_t bound_size);

/* A version of strtol/strtoimax(3) with nicer error reporting. */
enum asn_strtox_result_e {
    ASN_STRTOX_ERROR_RANGE = -3,  /* Input outside of supported numeric range */
    ASN_STRTOX_ERROR_INVAL = -2,  /* Invalid data encountered (e.g., "+-") */
    ASN_STRTOX_EXPECT_MORE = -1,  /* More data expected (e.g. "+") */
    ASN_STRTOX_OK          =  0,  /* Conversion succeded, number ends at (*end) */
    ASN_STRTOX_EXTRA_DATA  =  1   /* Conversion succeded, but the string has extra stuff */
};
enum asn_strtox_result_e asn_strtol_lim(const char *str, const char **end,
                                        long *l);
enum asn_strtox_result_e asn_strtoul_lim(const char *str, const char **end,
                                         unsigned long *l);
enum asn_strtox_result_e asn_strtoimax_lim(const char *str, const char **end,
                                           intmax_t *l);
enum asn_strtox_result_e asn_strtoumax_lim(const char *str, const char **end,
                                           uintmax_t *l);

/* X.680 7.2: an extensible ENUMERATED which may hold ASN_ENUMERATED_UNKNOWN */
int INTEGER_takes_unknown(const asn_INTEGER_specifics_t *specs);
/* X.680 12.3: whether name is an identifier, which a newer version may add */
int INTEGER_is_identifier(const char *name, size_t size);

/*
 * Convert the integer value into the corresponding enumeration map entry.
 */
const asn_INTEGER_enum_map_t *INTEGER_map_value2enum(
    const asn_INTEGER_specifics_t *specs, asn_int_t value);

/*
 * Find the enumeration element by its identifier [name, name_end).
 * Returns NULL if there is none.
 */
const asn_INTEGER_enum_map_t *INTEGER_map_name2enum(
    const asn_INTEGER_specifics_t *specs, const char *name,
    const char *name_end);

#ifdef __cplusplus
}
#endif

#endif	/* _INTEGER_H_ */
