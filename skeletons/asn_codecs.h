/*
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	ASN_CODECS_H
#define	ASN_CODECS_H

#ifdef __cplusplus
extern "C" {
#endif

struct asn_TYPE_descriptor_s;	/* Forward declaration */
struct asn_dec_diag_s;		/* Forward declaration, see below */

/*
 * This structure defines a set of parameters that may be passed
 * to every ASN.1 encoder or decoder function.
 * WARNING: if max_stack_size member is set, and you are calling the
 *   function pointers of the asn_TYPE_descriptor_t directly,
 *   this structure must be ALLOCATED ON THE STACK!
 *   If you can't always satisfy this requirement, use ber_decode(),
 *   xer_decode() and uper_decode() functions instead.
 */
typedef struct asn_codec_ctx_s {
	/*
	 * Limit the decoder routines to use no (much) more stack than a given
	 * number of bytes. Most of decoders are stack-based, and this
	 * would protect against stack overflows if the number of nested
	 * encodings is high.
	 * The OCTET STRING, BIT STRING and ANY BER decoders are heap-based,
	 * and are safe from this kind of overflow.
	 * A value from getrlimit(RLIMIT_STACK) may be used to initialize
	 * this variable. Be careful in multithreaded environments, as the
	 * stack size is rather limited.
	 */
	size_t  max_stack_size; /* 0 disables stack bounds checking */

	/*
	 * Optional, opt-in diagnostics of a failed PER/APER decode.
	 * NULL (the default for a zeroed ctx or one initialized with {0})
	 * disables it. When set, the PER and APER decoders record why they
	 * failed into the pointed structure; the return values of the
	 * decoders are not affected in any way. See asn_dec_diag_t.
	 * Members that an application sets come before the private one.
	 */
	struct asn_dec_diag_s *diag;

	/* Private: oer_decode() sets it in the copy it passes down. Zero it. */
	struct asn__oer_budget_s *oer_budget;
} asn_codec_ctx_t;

/*
 * Why a PER/APER decoder failed (asn_dec_diag_t::reason).
 */
typedef enum asn_dec_diag_reason_e {
	ASN_DDR_NONE = 0,	/* Nothing recorded (also: success) */
	ASN_DDR_TRUNCATED,	/* Input ended too early (RC_WMORE) */
	ASN_DDR_INT_RANGE,	/* Integer value outside of the allowed range
				 * or not representable in the native type */
	ASN_DDR_LENGTH,		/* Bad length, SIZE or element count */
	ASN_DDR_CHOICE_INDEX,	/* CHOICE alternative index out of range */
	ASN_DDR_ENUM_INDEX,	/* ENUMERATED value or index not defined */
	ASN_DDR_EXTENSION,	/* Bad extension bitmap, open type or
				 * missing mandatory/default member */
	ASN_DDR_UNSUPPORTED,	/* Not supported by this type or build */
	ASN_DDR_ALLOC,		/* Memory allocation failed */
	ASN_DDR_STACK,		/* Stack limit (max_stack_size) exceeded */
	ASN_DDR_OTHER		/* Any other failure (bad argument, bad data) */
} asn_dec_diag_reason_e;

/*
 * Filled by the PER/APER decoders when asn_codec_ctx_t::diag points to it.
 * The caller zeroes it before the call. The FIRST failure recorded wins,
 * which is the innermost one: nested decoders fail before their parents.
 */
typedef struct asn_dec_diag_s {
	asn_dec_diag_reason_e reason;	/* ASN_DDR_NONE until a failure */
	const char *type_name;		/* td->name of the failing type, or NULL;
					 * points to static descriptor data */
	/*
	 * Bit offset of the PER decoder position at the failure, counted
	 * from the start of the data passed to the decoder (for an open type
	 * contents: from the start of the contents). -1 when not known.
	 */
	long bit_offset;
} asn_dec_diag_t;

/*
 * Record a failure (first one wins) if the caller asked for diagnostics.
 * off is the bit offset (long) or -1 when it is not known.
 */
#define	ASN__DIAG_SET_AT(ctx, why, td, off) do {			\
	if((ctx) && (ctx)->diag					\
	   && (ctx)->diag->reason == ASN_DDR_NONE) {		\
		(ctx)->diag->reason = (why);			\
		(ctx)->diag->type_name = (td) ? (td)->name : 0;	\
		(ctx)->diag->bit_offset = (off);		\
	}							\
} while(0)
/* The same, taking the offset from an asn_per_data_t pointer. */
#define	ASN__DIAG_SET(ctx, why, td, pd)					\
	ASN__DIAG_SET_AT(ctx, why, td, (long)((pd)->moved + (pd)->nboff))
/* The same, when there is no usable position. */
#define	ASN__DIAG_SET_NOPOS(ctx, why, td)				\
	ASN__DIAG_SET_AT(ctx, why, td, -1L)

/*
 * Type of the return value of the encoding functions (der_encode, xer_encode).
 */
typedef struct asn_enc_rval_s {
	/*
	 * Number of bytes encoded.
	 * -1 indicates failure to encode the structure.
	 * In this case, the members below this one are meaningful.
	 */
	ssize_t encoded;

	/*
	 * Members meaningful when (encoded == -1), for post mortem analysis.
	 */

	/* Type which cannot be encoded */
	const struct asn_TYPE_descriptor_s *failed_type;

	/* Pointer to the structure of that type */
	const void *structure_ptr;
} asn_enc_rval_t;
#define	ASN__ENCODE_FAILED do {					\
	asn_enc_rval_t tmp_error;				\
	tmp_error.encoded = -1;					\
	tmp_error.failed_type = td;				\
	tmp_error.structure_ptr = sptr;				\
	ASN_DEBUG("Failed to encode element %s", td ? td->name : "");	\
	return tmp_error;					\
} while(0)
#define	ASN__ENCODED_OK(rval) do {				\
	rval.structure_ptr = 0;					\
	rval.failed_type = 0;					\
	return rval;						\
} while(0)

/*
 * Type of the return value of the decoding functions (ber_decode, xer_decode)
 * 
 * Please note that the number of consumed bytes is ALWAYS meaningful,
 * even if code==RC_FAIL. This is to indicate the number of successfully
 * decoded bytes, hence providing a possibility to fail with more diagnostics
 * (i.e., print the offending remainder of the buffer).
 */
enum asn_dec_rval_code_e {
	RC_OK,		/* Decoded successfully */
	RC_WMORE,	/* More data expected, call again */
	RC_FAIL		/* Failure to decode data */
};
typedef struct asn_dec_rval_s {
	enum asn_dec_rval_code_e code;	/* Result code */
	size_t consumed;		/* Number of bytes consumed */
} asn_dec_rval_t;
#define	ASN__DECODE_FAILED do {					\
	asn_dec_rval_t tmp_error;				\
	tmp_error.code = RC_FAIL;				\
	tmp_error.consumed = 0;					\
	ASN_DEBUG("Failed to decode element %s", td ? td->name : "");	\
	return tmp_error;					\
} while(0)
#define	ASN__DECODE_STARVED do {				\
	asn_dec_rval_t tmp_error;				\
	tmp_error.code = RC_WMORE;				\
	tmp_error.consumed = 0;					\
	return tmp_error;					\
} while(0)

/* Record the failure and return RC_FAIL / RC_WMORE (PER and APER only). */
#define	ASN__PER_FAILED(ctx, why, td, pd) do {			\
	ASN__DIAG_SET(ctx, why, td, pd);			\
	ASN__DECODE_FAILED;					\
} while(0)
#define	ASN__PER_FAILED_NOPOS(ctx, why, td) do {		\
	ASN__DIAG_SET_NOPOS(ctx, why, td);			\
	ASN__DECODE_FAILED;					\
} while(0)
#define	ASN__PER_STARVED(ctx, td, pd) do {			\
	ASN__DIAG_SET(ctx, ASN_DDR_TRUNCATED, td, pd);		\
	ASN__DECODE_STARVED;					\
} while(0)

#ifdef __cplusplus
}
#endif

#endif	/* ASN_CODECS_H */
