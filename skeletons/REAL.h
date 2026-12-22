/*-
 * Copyright (c) 2004-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	ASN_TYPE_REAL_H
#define	ASN_TYPE_REAL_H

#include <asn_application.h>
#include <asn_codecs_prim.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef ASN__PRIMITIVE_TYPE_t REAL_t;

extern asn_TYPE_descriptor_t asn_DEF_REAL;
extern asn_TYPE_operation_t asn_OP_REAL;

asn_struct_print_f REAL_print;
asn_struct_compare_f REAL_compare;
oer_type_decoder_f REAL_decode_oer;
oer_type_encoder_f REAL_encode_oer;
per_type_decoder_f REAL_decode_uper;
per_type_encoder_f REAL_encode_uper;
per_type_decoder_f REAL_decode_aper;
per_type_encoder_f REAL_encode_aper;
xer_type_decoder_f REAL_decode_xer;
xer_type_encoder_f REAL_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f REAL_decode_jer;
jer_type_encoder_f REAL_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
asn_random_fill_f  REAL_random_fill;

#define REAL_free          ASN__PRIMITIVE_TYPE_free,
#define REAL_constraint    asn_generic_no_constraint
#define REAL_decode_ber    ber_decode_primitive
der_type_encoder_f REAL_encode_der;

/***********************************
 * Some handy conversion routines. *
 ***********************************/

ssize_t REAL__dump(double d, int canonical, asn_app_consume_bytes_f *cb, void *app_key);

/*
 * Format a finite, non-zero double as the shortest decimal text that reads
 * back as the same double (or as the same float, if is_float), in a fixed form
 * that does not depend on the C library's number formatting. Exponent without
 * "+" and without leading zeros. Styles:
 *   REAL_FMT_XER_BASIC      1.5, 0.0001, 100.0, 2.5E-7, 1.0E100
 *   REAL_FMT_XER_CANONICAL  1.5E0, 1.0E-4, 1.0E2 (always exponent form)
 *   REAL_FMT_JER            1.5, 0.0001, 100.0, 2.5e-7, 1e100
 * out must have room for 48 bytes at least. Returns the length or -1.
 */
#define REAL_FMT_XER_BASIC      0
#define REAL_FMT_XER_CANONICAL  1
#define REAL_FMT_JER            2
ssize_t REAL__format_shortest(char *out, size_t outsize, double d,
                              int is_float, int style);
/*
 * Format a base 10 value (the decimal contents of X.690 8.5.8) with its own
 * digits, in the style given above. out must have room for st->size + 40
 * bytes. Returns the length, or -1 if the value is not a finite non-zero base
 * 10 value.
 */
ssize_t REAL__format_decimal(const REAL_t *st, char *out, size_t outsize,
                             int style);
/*
 * Format a finite non-zero base 2 value (the binary contents of X.690 8.5.7)
 * by its exact decimal digits, also beyond a double, in the style given above.
 * *outp is malloc'ed (free it with FREEMEM). Returns the length, or -1 if
 * the value is not a base 2 value, its text is longer than 2 GB or memory
 * is short. There is no other bound: see REAL.c for the cost.
 */
ssize_t REAL__format_binary(const REAL_t *st, char **outp, int style);
/*
 * The number D x 10^X (D the nd decimal digits dg, no leading and no trailing
 * zero) with the sign neg as a base 2 value in st (the binary contents, an
 * odd mantissa), when it is exact: 0, 1 if it is not (or is out of proportion
 * to its text, see REAL.c), -1 on failure.
 */
int REAL__binary_is_double(const REAL_t *st);
/* Between a float or double of float_size octets and big-endian (OER) */
void REAL__network_swap(size_t float_size, const void *srcp, uint8_t *dst);
int REAL__set_binary_decimal(REAL_t *st, int neg, const char *dg, size_t nd,
                             int64_t X);
#if !defined(ASN_DISABLE_JER_SUPPORT)
/*
 * Write a double as a JER (JSON) value: the shortest number that reads back
 * as the same double (as the same float, if is_float), or one of the
 * strings "INF", "-INF", "NaN", "-0". Returns the bytes written or -1.
 */
ssize_t REAL__jer_dump(double d, int is_float, asn_app_consume_bytes_f *cb,
                       void *app_key);
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */

/*
 * asn_jer_constraints_t.flags of a REAL type whose effective value
 * constraint of the base includes only the value 10 (X.697 23.1.4): a
 * base-10 value is then a JSON number, not {"base10Value": number}
 * (X.697 23.1.5, 23.4). Without it the base is any of 2 and 10 (23.1.3 a).
 * ASN_JER_REAL_BASE2_ONLY: the type is constrained to base 2, where the
 * realnumber of XER (and JER) text is the base 2 value (X.680 21.8, last
 * sentence); the table exists, with the flag, also without JER support.
 */
#define ASN_JER_REAL_BASE10_ONLY 0x01u
#define ASN_JER_REAL_BASE2_ONLY  0x02u
/*
 * The values of a REAL held as a float or double are base 10 values (X.680
 * 21.5): DER, OER and PER write a finite non-zero one in base 10 (X.690 8.5.4,
 * X.691 15.1), in the form of X.690 11.3.2. Read from the constraints of the
 * type descriptor; set with and without JER support.
 */
#define ASN_JER_REAL_ENCODE_BASE10 0x80u

/*
 * Convert between native double type and REAL representation (DER).
 * RETURN VALUES:
 *  0: Value converted successfully
 * -1: An error occured while converting the value: invalid format.
 */
int asn_REAL2double(const REAL_t *real_ptr, double *d);
int asn_double2REAL(REAL_t *real_ptr, double d);

/*
 * The value of the notation realnumber (X.680 12.9, 21.8), with an optional
 * leading minus sign, as a base 10 value (a REAL_t of the decimal NR3 form of
 * X.690 8.5.8 and 11.3.2: 1.5 is the contents octets 03 "15.E-1"). The text
 * is the digits, an optional decimal point and fraction, and an optional
 * exponent, nothing else. A zero is plus zero, or minus zero if it has the
 * minus sign (these are no base 10 values, X.680 21.3 NOTE). Note that
 * asn_double2REAL(&r, 1.5) is the base 2 value 1.5, a different abstract
 * value (X.680 21.5 NOTE 1), which a subtype REAL (1.5) does not contain.
 * RETURN VALUES:
 *  0: Value converted successfully
 * -1: The text is not a number (errno EINVAL), or out of memory.
 */
int asn_REAL_set_decimal(REAL_t *real_ptr, const char *text, size_t len);

/*
 * Tell whether the value is a base 2, 8 or 16 numeric value (X.690 8.5.7),
 * whose abstract value is a base 2 value (X.680 21.3 NOTE): 1 if it is, 0
 * if it is a base 10 value, a special value, plus zero, minus zero or not a
 * valid REAL.
 */
int asn_REAL_is_base2(const REAL_t *real_ptr);

/*
 * 1 if the value is a base 10 value (decimal contents octets) that is equal
 * to the number written by the realnumber text (with an optional leading
 * minus sign), compared by the digits and never through a double: 0.1 is not
 * a value that differs from it below the precision of a double. 0 otherwise,
 * and for a zero text (zero has no base).
 */
int asn_REAL_equals_decimal(const REAL_t *real_ptr, const char *text);

#ifndef ASN_REAL_WCOMPS_DEFINED
#define ASN_REAL_WCOMPS_DEFINED
/*
 * Value sets of REAL types constrained by X.680 21.5 inner subtyping:
 *   REAL (WITH COMPONENTS { mantissa (..), base (..), exponent (..) })
 * A set is a list of boxes plus some special values. A box admits a finite
 * non-zero value that can be written as M x B^E with integers M and E, the
 * base B in (bases), and M and E within the bounds that are given. The real
 * zero, the infinities and NOT-A-NUMBER are not representable that way (X.680
 * 21.5 NOTE 2) and belong to the set only if listed in (special).
 */
#define ASN_REAL_WC_BASE2       1
#define ASN_REAL_WC_BASE10      2
#define ASN_REAL_WC_MANT_MIN    1
#define ASN_REAL_WC_MANT_MAX    2
#define ASN_REAL_WC_EXP_MIN     4
#define ASN_REAL_WC_EXP_MAX     8
#define ASN_REAL_WC_ZERO        1   /* plus zero */
#define ASN_REAL_WC_PINF        2   /* PLUS-INFINITY */
#define ASN_REAL_WC_MINF        4   /* MINUS-INFINITY */
#define ASN_REAL_WC_NAN         8   /* NOT-A-NUMBER */
#define ASN_REAL_WC_NEGZERO     16  /* minus zero */
typedef struct asn_REAL_wcomps_box_s {
    int bases;      /* ASN_REAL_WC_BASE2 | ASN_REAL_WC_BASE10 */
    int bounded;    /* Which bounds below are in force: ASN_REAL_WC_*_M* */
    asn_int_t mant_min, mant_max, exp_min, exp_max;
} asn_REAL_wcomps_box_t;
typedef struct asn_REAL_wcomps_s {
    int special;    /* ASN_REAL_WC_ZERO | ... */
    int n_boxes;
    const asn_REAL_wcomps_box_t *boxes;
} asn_REAL_wcomps_t;
#endif /* ASN_REAL_WCOMPS_DEFINED */

/* See also NativeReal.h, which has the same definitions (either header may be used alone). */
/*
 * Tell whether the value belongs to the set: returns 1 if it does, 0 if not.
 * A native value carries no base, so it belongs to a box if the number has
 * some representation M x B^E with an allowed base B (X.680 21.3, 21.5 NOTE 1)
 * and M, E in range: base 2 is read exactly, base 10 from the shortest
 * decimal that reads back as the same double (the same float, if is_float).
 * A REAL_t is judged by the double that asn_REAL2double() makes of it, and
 * is refused if that conversion fails.
 */
int asn_REAL_wcomps_REAL(const REAL_t *, const asn_REAL_wcomps_t *);

/*
 * Compare a double with a REAL value of a subtype constraint in the order of
 * X.680 51.4.2 NOTE (MINUS-INFINITY, numbers with minus zero before plus
 * zero, PLUS-INFINITY, NOT-A-NUMBER): kind is 0, 1 (the number c), 2 or 3 for
 * the constant. Returns <0, 0 or >0.
 */
int asn_REAL_cmp_double(double d, int kind, double c);

/*
 * Compares a REAL with the finite non-zero number that text writes (a
 * realnumber, optionally with a minus sign): <0, 0, >0. A base 10 value is
 * compared by its digits, so values beyond a double are ordered.
 */
int asn_REAL_cmp_literal(const REAL_t *real_ptr, const char *text);

/*
 * Compares a REAL with the base 2 number whose content octets (X.690 8.5.7)
 * are given: <0, 0, >0. A base 2 and a base 10 value are compared exactly.
 */
int asn_REAL_cmp_base2(const REAL_t *real_ptr, const char *octets, size_t n);

/*
 * The double of a REAL; for a base 10 value beyond the range of a double the
 * largest (or smallest non-zero) double of its sign. 0 if there is none.
 */
int asn_REAL_nearest_double(const REAL_t *real_ptr, double *d);

/*
 * Downcast double to float while checking that no overflow occurs.
 * This allows stricter control of the input data.
 * RETURN VALUES:
 *  0: The conversion was successful (perhaps with a loss of precision)
 * -1: The conversion created overflow into infinities.
 * The (outcome) is ALWAYS set to a value you'd expect from the
 * standard silent float to double conversion behavior.
 */
int asn_double2float(double d, float *outcome);

#ifdef __cplusplus
}
#endif

#endif	/* ASN_TYPE_REAL_H */
