/*-
 * Copyright (c) 2004-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
/*
 * This type differs from the standard REAL in that it is modelled using
 * the fixed machine type (double), so it can hold only values of
 * limited precision. There is no explicit type (i.e., NativeReal_t).
 * Use of this type is normally enabled by -fnative-types.
 */
#ifndef	ASN_TYPE_NativeReal_H
#define	ASN_TYPE_NativeReal_H

#include <asn_application.h>

#ifdef __cplusplus
extern "C" {
#endif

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

/* See REAL.h: judge a native value; returns 1 if it is in the set. */
int asn_REAL_wcomps_double(double d, int is_float, const asn_REAL_wcomps_t *);

/*
 * Compare a double with a REAL value of a subtype constraint in the order of
 * X.680 51.4.2 NOTE (MINUS-INFINITY, numbers with minus zero before plus
 * zero, PLUS-INFINITY, NOT-A-NUMBER): kind is 0, 1 (the number c), 2 or 3 for
 * the constant. Returns <0, 0 or >0.
 */
int asn_REAL_cmp_double(double d, int kind, double c);

typedef struct asn_NativeReal_specifics_s {
    unsigned float_size; /* sizeof(float) or sizeof(double) */
} asn_NativeReal_specifics_t;

/*
 * The specifics of a double with base 10 and base 2 values: real.float_size
 * is 0, and base10_values lists the values which are written in base 10
 * (X.690 8.5.4), ended by 0.
 */
typedef struct asn_NativeReal_mixed_specifics_s {
    asn_NativeReal_specifics_t real;
    const double *base10_values;
} asn_NativeReal_mixed_specifics_t;

extern asn_TYPE_descriptor_t asn_DEF_NativeReal;
extern asn_TYPE_operation_t asn_OP_NativeReal;

asn_struct_free_f  NativeReal_free;
asn_struct_print_f NativeReal_print;
asn_struct_compare_f NativeReal_compare;
ber_type_decoder_f NativeReal_decode_ber;
der_type_encoder_f NativeReal_encode_der;
per_type_decoder_f NativeReal_decode_uper;
per_type_encoder_f NativeReal_encode_uper;
per_type_decoder_f NativeReal_decode_aper;
per_type_encoder_f NativeReal_encode_aper;
oer_type_decoder_f NativeReal_decode_oer;
oer_type_encoder_f NativeReal_encode_oer;
xer_type_decoder_f NativeReal_decode_xer;
xer_type_encoder_f NativeReal_encode_xer;
#if !defined(ASN_DISABLE_JER_SUPPORT)
jer_type_decoder_f NativeReal_decode_jer;
jer_type_encoder_f NativeReal_encode_jer;
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
asn_random_fill_f  NativeReal_random_fill;

#define NativeReal_constraint  asn_generic_no_constraint

/*
 * Accessors of the native value (used by the other codecs of this type).
 * NativeReal__set() returns -1 or the size of the native type.
 */
size_t NativeReal__float_size(const asn_TYPE_descriptor_t *td);
double NativeReal__get_double(const asn_TYPE_descriptor_t *td, const void *ptr);
ssize_t NativeReal__set(const asn_TYPE_descriptor_t *td, void **sptr, double d);

#ifdef __cplusplus
}
#endif

#endif	/* ASN_TYPE_NativeReal_H */
