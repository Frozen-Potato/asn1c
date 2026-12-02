/*
 * asn1cgo error model.
 * Shared across all spec packages.
 */
#ifndef ASN1CGO_RT_ERR_H
#define ASN1CGO_RT_ERR_H

#include <stddef.h>

#define ASN1CGO_MAX_DEPTH 64   /* recursion cap */

/* C-side stack budget for one asn_decode call, in bytes. The decode entry
 * hands asn_decode a stack-local asn_codec_ctx_t with max_stack_size set to
 * this, so asn1c's ASN__STACK_OVERFLOW_CHECK bounds how deep the C decoder
 * recurses BEFORE the whole input is materialised (ASN1CGO_MAX_DEPTH is only
 * checked afterwards, in *_from_tree). Measured (gcc -O2, x86-64 only; not
 * re-measured on arm64): 64 depth units of the deepest recursive types cost
 * 15.5-16.7 KB (68 units: 17.7 KB),
 * so 96 KiB is >= 5.5x headroom: no input within ASN1CGO_MAX_DEPTH trips it,
 * and it is far below a cgo thread stack (8 MiB glibc; 128 KiB musl).
 * Override with -DASN1CGO_C_STACK_MAX=<bytes> (must be nonzero: 0 disables
 * the guard). */
#ifndef ASN1CGO_C_STACK_MAX
#define ASN1CGO_C_STACK_MAX 98304
#endif

typedef enum {
    ASN1CGO_OK               =  0,
    ASN1CGO_E_ARG            = -1,   /* NULL argument */
    ASN1CGO_E_ALLOC          = -2,
    ASN1CGO_E_CONSTRAINT     = -3,   /* asn_check_constraints failed */
    ASN1CGO_E_ENCODE         = -4,   /* asn_encode_* failed */
    ASN1CGO_E_DECODE         = -5,   /* asn_decode failed */
    ASN1CGO_E_TRAILING       = -6,   /* bytes left after the PDU */
    ASN1CGO_E_CHOICE_NOTHING = -7,
    ASN1CGO_E_CHOICE_BAD     = -8,
    ASN1CGO_E_IOC_UNKNOWN    = -9,   /* IE id not in the governing IOC object set.
                                      * Encode: checked first. (Decode: asn1c's
                                      * decoder already rejects unknown ids as
                                      * E_DECODE, so it is defensive only.) */
    ASN1CGO_E_IOC_MISMATCH   = -10,  /* known IE id, but the selected value
                                      * alternative is not the one it governs */
    ASN1CGO_E_DEPTH          = -11,  /* recursion depth cap exceeded */
    ASN1CGO_E_INTERNAL       = -12   /* generator invariant violated at runtime */
} asn1cgo_err_code;

typedef struct {
    asn1cgo_err_code code;
    const char *type_name;   /* innermost type; static string from generated code or td->name */
    const char *field;       /* innermost member, or NULL */
    char        msg[256];    /* constraint path / codec message, NUL-terminated */
    int         depth;       /* recursion depth counter, internal */
    /* PER/APER decode diagnostics (E_DECODE only; see asn_dec_diag_t):
     * dec_reason is an asn_dec_diag_reason_e value (0 = none recorded),
     * dec_type the innermost failing type's name (static) or NULL, dec_bit
     * the bit offset of the failure or -1 when unknown. */
    int         dec_reason;
    const char *dec_type;
    long        dec_bit;
} asn1cgo_err;

/*
 * Populate *e with code/type/field (msg truncated from the optional 4th
 * var-arg string). Returns the code passed in, so call sites can write
 * `return asn1cgo_fail(err, C, T, F);`. e may be NULL (used by tests that
 * discard detail).
 */
int asn1cgo_fail(asn1cgo_err *e, asn1cgo_err_code c, const char *type,
                 const char *field, const char *msg_fmt, ...);

/*
 * E_DECODE for a failed asn_decode (rc = the RC_* code), with the PER/APER
 * diagnostics (reason = asn_dec_diag_reason_e value, 0 when none) folded into
 * both the message and the dec_* fields. word is "aper", "uper", ... .
 * Returns ASN1CGO_E_DECODE.
 */
int asn1cgo_fail_decode(asn1cgo_err *e, const char *type, const char *word,
                        int rc, int reason, const char *dtype, long bit);

/* Length of the message currently held in e (excluding NUL). */
size_t asn1cgo_err_msg_len(const asn1cgo_err *e);

#endif /* ASN1CGO_RT_ERR_H */
