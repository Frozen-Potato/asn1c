/*
 * Copyright (c) 2005-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_PER_SUPPORT_H_
#define	_PER_SUPPORT_H_

#include <asn_system.h>		/* Platform-specific types */
#include <asn_bit_data.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Pre-computed PER constraints.
 */
typedef struct asn_per_constraint_s {
	enum asn_per_constraint_flags {
		APC_UNCONSTRAINED	= 0x0,	/* No PER visible constraints */
		APC_SEMI_CONSTRAINED	= 0x1,	/* Constrained at "lb" */
		APC_CONSTRAINED		= 0x2,	/* Fully constrained */
		APC_EXTENSIBLE		= 0x4,	/* May have extension */
		APC_UNSIGNED_BOUNDS	= 0x8,	/* lower_bound and upper_bound hold asn_uint_t
					 * values (cast); set by the compiler for
					 * ranges with lb >= 0 and ub > INT64_MAX */
		APC_BIG_BOUNDS		= 0x10	/* INTEGER_t only: bounds that do not fit 64 bits
					 * (or are not both signed or both unsigned) are
					 * 128-bit numbers: lb = value.upper_bound * 2^64 +
					 * value.lower_bound taken as unsigned, ub likewise
					 * from the same two fields of the size member of
					 * the asn_per_constraints_t (unused by INTEGER);
					 * range_bits is the width of ub - lb */
	} flags;
	int  range_bits;		/* Full number of bits in the range */
	int  effective_bits;		/* Effective bits */
	asn_int_t lower_bound;		/* "lb" value */
	asn_int_t upper_bound;		/* "ub" value */
} asn_per_constraint_t;
typedef struct asn_per_constraints_s {
	asn_per_constraint_t value;
	asn_per_constraint_t size;
	int (*value2code)(unsigned int value);
	int (*code2value)(unsigned int code);
} asn_per_constraints_t;

/* Temporary compatibility layer. Will get removed. */
typedef struct asn_bit_data_s asn_per_data_t;

/*
 * The limit of the memory of elements that take no bit, see asn_internal.h:
 * a message of b bits may take ASN__PER_ZERO_BITS_BASE
 * + ASN__PER_ZERO_BITS_PER_BIT * b units of ASN__ZERO_UNIT bytes.
 */
#define ASN__PER_ZERO_BITS_BASE \
    (ASN_DECODE_ZERO_MEMORY_BASE / ASN__ZERO_UNIT)
#define ASN__PER_ZERO_BITS_PER_BIT \
    (ASN_DECODE_ZERO_MEMORY_PER_OCTET / (8 * ASN__ZERO_UNIT))

/*
 * Count (n) more units of elements that take no bit.
 * RETURN VALUES:
 *  0: within the limit of the message; -1: over it.
 */
int asn__per_zero_bits_take(asn_per_data_t *pd, size_t n);
#define per_get_few_bits(data, bits)   asn_get_few_bits(data, bits)
#define per_get_undo(data, bits)   asn_get_undo(data, bits)
#define per_get_many_bits(data, dst, align, bits) \
    asn_get_many_bits(data, dst, align, bits)

/*
 * The uper_get_*() and aper_get_*() readers of numbers below return -1 when
 * the input ends, and ASN__PER_BAD_NUMBER for octets which are no number
 * whatever follows them (a length of 0, a fragment count outside 1..4), or a
 * number beyond what they can return.
 */
#define ASN__PER_BAD_NUMBER (-2)

/*
 * X.691 (08/2015) #11.9 "General rules for encoding a length determinant"
 * Get the length "n" from the Unaligned PER stream.
 */
ssize_t uper_get_length(asn_per_data_t *pd, int effective_bound_bits,
                        size_t lower_bound, int *repeat);

ssize_t aper_get_length(asn_per_data_t *pd, int range,
                        int effective_bound_bits, int *repeat);

/*
 * Get the normally small length "n".
 */
ssize_t uper_get_nslength(asn_per_data_t *pd);
ssize_t aper_get_nslength(asn_per_data_t *pd);

/*
 * Get the normally small non-negative whole number.
 */
ssize_t uper_get_nsnnwn(asn_per_data_t *pd);
ssize_t aper_get_nsnnwn(asn_per_data_t *pd, int range);

/*
 * X.691 (08/2015) #10.6 "Encoding of a normally small non-negative
 * whole number"
 * Range-independent variant, for use where the value has no
 * associated range (e.g. CHOICE extension-alternative index).
 * Distinct from aper_get_nsnnwn() above, which is range-aware and
 * used for constrained length determinants (#10.9.3).
 */
ssize_t aper_get_nsnnwn_ext(asn_per_data_t *pd);

/* X.691-2008/11, #11.5.6 */
int uper_get_constrained_whole_number(asn_per_data_t *pd, asn_uint_t *v, int nbits);


/* Temporary compatibility layer. Will get removed. */
typedef struct asn_bit_outp_s asn_per_outp_t;
#define per_put_few_bits(out, bits, obits) asn_put_few_bits(out, bits, obits)
#define per_put_many_bits(out, src, nbits) asn_put_many_bits(out, src, nbits)
#define per_put_aligned_flush(out) asn_put_aligned_flush(out)


/*
 * Rebase the given value as an offset into the range specified by the
 * lower bound (lb) and upper bound (ub).
 * RETURN VALUES:
 *  -1: Conversion failed due to range problems.
 *   0: Conversion was successful.
 */
int per_long_range_rebase(asn_int_t v, asn_int_t lb, asn_int_t ub, asn_uint_t *output);
/* The inverse operation: restores the value by the offset and its bounds. */
int per_long_range_unrebase(asn_uint_t inp, asn_int_t lb, asn_int_t ub, asn_int_t *outp);

/* X.691-2008/11, #11.5 */
int uper_put_constrained_whole_number_u(asn_per_outp_t *po, asn_uint_t v, int nbits);

/*
 * X.691 (08/2015) #11.9 "General rules for encoding a length determinant"
 * Put the length "whole_length" to the Unaligned PER stream.
 * If (opt_need_eom) is given, it will be set to 1 if final 0-length is needed.
 * In that case, invoke uper_put_length(po, 0, 0) after encoding the last block.
 * This function returns the number of units which may be flushed
 * in the next units saving iteration.
 */
ssize_t uper_put_length(asn_per_outp_t *po, size_t whole_length,
                        int *opt_need_eom);

ssize_t aper_put_length(asn_per_outp_t *po, int range, size_t length);

/*
 * X.691 #19.3: the preamble of a SEQUENCE or SET, one bit for each of its
 * (n) optional root members. From 64K bits on, it is preceded by a length
 * determinant and written in fragments (#11.9.3.8).
 * per_get_preamble() fills (dst), which holds (n) bits, and returns 0, -1 when
 * the input ends, or ASN__PER_BAD_NUMBER for lengths which do not add up to n.
 * per_put_preamble_bit() writes bit (i); it returns 0 or -1.
 */
int per_get_preamble(asn_per_data_t *pd, int aper, uint8_t *dst, size_t n);
int per_put_preamble_bit(asn_bit_outp_t *po, int aper, int bit, size_t i,
                         size_t n);

/*
 * X.691 #19.8: the presence bit-map of the extension additions, with its
 * length. From 16K bits on, it is written in fragments (#11.9.3.8).
 * per_get_extension_map() allocates (*map), which the caller frees also after
 * a failure, and returns the number of bits, -1 when the input ends,
 * ASN__PER_BAD_NUMBER for a length which is not valid, or ASN__PER_NO_MEMORY.
 * per_put_extension_bit() writes bit (i) of the (n) bits, after
 * uper_put_nslength() or aper_put_nslength(); it returns 0 or -1.
 */
#define ASN__PER_NO_MEMORY (-3)
ssize_t per_get_extension_map(asn_per_data_t *pd, int aper, uint8_t **map);
int per_put_extension_bit(asn_bit_outp_t *po, int aper, int bit, size_t i,
                          size_t n);

/* Align the current bit position to octet bundary */
int aper_put_align(asn_per_outp_t *po);
int32_t aper_get_align(asn_per_data_t *pd);

/*
 * Put the normally small length "n" to the Unaligned PER stream.
 * Returns 0 or -1.
 */
int uper_put_nslength(asn_per_outp_t *po, size_t length);

int aper_put_nslength(asn_per_outp_t *po, size_t length);

/*
 * Put the normally small non-negative whole number.
 */
int uper_put_nsnnwn(asn_per_outp_t *po, int n);

int aper_put_nsnnwn(asn_per_outp_t *po, int range, int number);

/*
 * X.691 (08/2015) #10.6 "Encoding of a normally small non-negative
 * whole number"
 * Range-independent variant, for use where the value has no
 * associated range (e.g. CHOICE extension-alternative index).
 * Distinct from aper_put_nsnnwn() above, which is range-aware and
 * used for constrained length determinants (#10.9.3).
 */
int aper_put_nsnnwn_ext(asn_per_outp_t *po, int number);

#ifdef __cplusplus
}
#endif

#endif	/* _PER_SUPPORT_H_ */
