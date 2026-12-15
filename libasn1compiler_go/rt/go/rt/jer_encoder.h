/*-
 * Copyright (c) 2004-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_JER_ENCODER_H_
#define	_JER_ENCODER_H_

#include <asn_application.h>
#include <constr_TYPE.h>	/* enum jer_encoder_flags_e, jer_type_encoder_f */
#include <jer_support.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#ifdef __cplusplus
extern "C" {
#endif

struct asn_TYPE_descriptor_s;	/* Forward declaration */

/*
 * The flags (enum jer_encoder_flags_e: JER_F, JER_F_MINIFIED) and the type of
 * the type-specific JER encoder (jer_type_encoder_f) are declared in
 * constr_TYPE.h (they are part of asn_TYPE_operation_t).
 */

/*
 * The JER encoder of any type. May be invoked by the application.
 * Produces JER output.
 */
asn_enc_rval_t jer_encode(const struct asn_TYPE_descriptor_s *type_descriptor,
                          const void *struct_ptr, /* Structure to be encoded */
                          enum jer_encoder_flags_e jer_flags,
                          asn_app_consume_bytes_f *consume_bytes_cb,
                          void *app_key /* Arbitrary callback argument */
);

/*
 * The variant of the above function which dumps the JER
 * output into the chosen file pointer.
 * RETURN VALUES:
 * 	 0: The structure is printed.
 * 	-1: Problem printing the structure.
 * WARNING: No sensible errno value is returned.
 */
int jer_fprint(FILE *stream, const struct asn_TYPE_descriptor_s *td,
               const void *struct_ptr);

/*
 * A helper function that uses JER encoding/decoding to verify that:
 * - Both structures encode into the same JER.
 * - Both resulting JER byte streams can be decoded back.
 * - Both decoded structures encode into the same JER (round-trip).
 * All of this verifies equivalence between structures and a round-trip.
 * ARGUMENTS:
 *  (opt_debug_stream)  - If specified, prints ongoing details.
 */
enum jer_equivalence_e {
    JEQ_SUCCESS,          /* The only completely positive return value */
    JEQ_FAILURE,          /* General failure */
    JEQ_ENCODE1_FAILED,   /* First structure JER encoding failed */
    JEQ_ENCODE2_FAILED,   /* Second structure JER encoding failed */
    JEQ_DIFFERENT,        /* Structures encoded into different JER */
    JEQ_DECODE_FAILED,    /* Decode of the JER data failed */
    JEQ_ROUND_TRIP_FAILED /* Bad round-trip */
};
enum jer_equivalence_e jer_equivalent(
    const struct asn_TYPE_descriptor_s *type_descriptor, const void *struct1,
    const void *struct2, FILE *opt_debug_stream);


/*
 * Emit one Unicode scalar value as a fragment of a JSON string: the
 * mandatory escapes (\" \\ and control characters, \uXXXX in lower case),
 * everything else as UTF-8. Surrogates and values above U+10FFFF fail.
 * RETURN VALUE: the number of bytes emitted, or -1.
 */
ssize_t jer_write_escaped_codepoint(uint32_t codepoint,
                                    asn_app_consume_bytes_f *cb, void *key);

/* Emit a quoted JSON string from UTF-8 bytes. */
ssize_t jer_write_string(const char *text, size_t size,
                         asn_app_consume_bytes_f *cb, void *key);

const char *jer_member_name(const asn_TYPE_member_t *member);

/*
 * The flags of the JER constraints that apply to a value: those the caller
 * passes (the constraints of a component, which include what the component
 * inherits), else those of the type (X.697 14, 17, 19).
 */
const asn_jer_constraints_t *jer_effective_constraints(
    const asn_TYPE_descriptor_t *td, const asn_jer_constraints_t *constraints);

#ifdef __cplusplus
}
#endif

#endif	/* !defined(ASN_DISABLE_JER_SUPPORT) */

#endif	/* _JER_ENCODER_H_ */
