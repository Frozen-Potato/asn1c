/*-
 * The common runtime of the time types of X.680 clause 38: TIME, DATE,
 * TIME-OF-DAY, DATE-TIME and DURATION. A value is held as its notation without the
 * quotes, in an OCTET STRING. Each type has its descriptor in its own file.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	ASN_TIME_H
#define	ASN_TIME_H

#include <OCTET_STRING.h>
#include <asn_time_parse.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The canonical notation of a stored value, NUL terminated, to be released
 * with asn_time_release(). NULL if the value is not one of the type (or there
 * is no memory).
 */
char *asn_time_canonical_value(asn_time_kind_e kind, const OCTET_STRING_t *st);
void asn_time_release(char *canonical);

int asn_time_compare(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                     const void *a, const void *b);
/* 0 if `st` is the value written `defv` (in any notation of it), else 1 */
int asn_time_default_cmp(asn_time_kind_e kind, const OCTET_STRING_t *st,
                         const uint8_t *defv, size_t deflen);
int asn_time_constraint(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                        const void *sptr, asn_app_constraint_failed_f *ctfailcb,
                        void *app_key);

/*
 * The parts of a generated subtype check. `canon` is a canonical notation.
 * asn_time_above() tells whether the value is above the lower end of a
 * range (also at it unless `open`), asn_time_below() the same for the upper
 * end. The values of a DURATION range have the other components and the
 * accuracy of its ends (X.680 51.11.4).
 */
int asn_time_equals(asn_time_kind_e kind, const void *sptr,
                    const char *canon);
int asn_time_above(asn_time_kind_e kind, const void *sptr, const char *canon,
                   int open);
int asn_time_below(asn_time_kind_e kind, const void *sptr, const char *canon,
                   int open);
int asn_time_part(const void *sptr, int part, const char *bound,
                  int side, int open);
/* Is the value in a SETTINGS constraint (X.680 51.10.5)? `set` is its text. */
int asn_time_in_settings(asn_time_kind_e kind, const void *sptr,
                         const char *set);

/*
 * The values that a subtype check was made from, which random filling draws
 * from when a value made at random is outside: asked of the check by calling
 * it with this function as its failure callback and a list as its key.
 */
typedef struct asn_time_seeds_s {
    const char *const *values;  /* Ends with a null pointer */
} asn_time_seeds_t;
/* Identifies a trial value to an extensible subtype check. */
void asn_time_random_probe(void *app_key, const asn_TYPE_descriptor_t *td,
                           const void *sptr, const char *errfmt, ...);
void asn_time_seed_request(void *app_key, const asn_TYPE_descriptor_t *td,
                           const void *sptr, const char *errfmt, ...);

asn_dec_rval_t asn_time_decode_ber(asn_time_kind_e kind,
        const asn_codec_ctx_t *opt_codec_ctx, const asn_TYPE_descriptor_t *td,
        void **sptr, const void *buf_ptr, size_t size, int tag_mode);
asn_enc_rval_t asn_time_encode_der(asn_time_kind_e kind,
        const asn_TYPE_descriptor_t *td, const void *sptr, int tag_mode,
        ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb, void *app_key);
asn_dec_rval_t asn_time_decode_xer(asn_time_kind_e kind,
        const asn_codec_ctx_t *opt_codec_ctx, const asn_TYPE_descriptor_t *td,
        void **sptr, const char *opt_mname, const void *buf_ptr, size_t size);
asn_enc_rval_t asn_time_encode_xer(asn_time_kind_e kind,
        const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
        enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
        void *app_key);
#ifndef ASN_DISABLE_PER_SUPPORT
asn_enc_rval_t asn_time_encode_per(asn_time_kind_e kind, int aligned,
        const asn_TYPE_descriptor_t *td, const void *sptr, asn_per_outp_t *po);
asn_dec_rval_t asn_time_decode_per(asn_time_kind_e kind, int aligned,
        void **sptr, asn_per_data_t *pd);
#endif
#ifndef ASN_DISABLE_OER_SUPPORT
asn_enc_rval_t asn_time_encode_oer(asn_time_kind_e kind,
        const asn_TYPE_descriptor_t *td, const void *sptr,
        asn_app_consume_bytes_f *cb, void *key);
asn_dec_rval_t asn_time_decode_oer(asn_time_kind_e kind, void **sptr,
        const void *buf, size_t size);
#endif
#if !defined(ASN_DISABLE_JER_SUPPORT)
asn_dec_rval_t asn_time_decode_jer(asn_time_kind_e kind,
        const asn_codec_ctx_t *opt_codec_ctx, const asn_TYPE_descriptor_t *td,
        const asn_jer_constraints_t *constraints, void **sptr,
        const void *buf_ptr, size_t size);
asn_enc_rval_t asn_time_encode_jer(asn_time_kind_e kind,
        const asn_TYPE_descriptor_t *td,
        const asn_jer_constraints_t *constraints, const void *sptr, int ilevel,
        enum jer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
        void *app_key);
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
asn_random_fill_result_t asn_time_random_fill(asn_time_kind_e kind,
        const asn_TYPE_descriptor_t *td, void **sptr,
        const asn_encoding_constraints_t *constraints, size_t max_length);


/*
 * PER and OER of the type TIME and of its subtypes. The constraints that the
 * compiler generated for the type say which row of X.691 Table 2 or which
 * form of X.696 29.1 applies (see asn_time_rows_select()); without them the
 * encoding is X.691 32.11 and X.696 29.1.6.
 */
#define ASN_TIME_CT_MAGIC 0x54494d45
#if !defined(ASN_DISABLE_PER_SUPPORT)
asn_enc_rval_t asn_time_any_encode_per(int aligned, const asn_TYPE_descriptor_t *td,
    const asn_per_constraints_t *ct, const void *sptr, asn_per_outp_t *po);
asn_dec_rval_t asn_time_any_decode_per(int aligned,
    const asn_per_constraints_t *ct, void **sptr, asn_per_data_t *pd);
#endif
#if !defined(ASN_DISABLE_OER_SUPPORT)
asn_enc_rval_t asn_time_any_encode_oer(const asn_TYPE_descriptor_t *td,
    const asn_oer_constraints_t *ct, const void *sptr, asn_app_consume_bytes_f *cb, void *key);
asn_dec_rval_t asn_time_any_decode_oer(const asn_oer_constraints_t *ct,
    void **sptr, const void *buf, size_t size);
#endif

#ifdef __cplusplus
}
#endif

#endif	/* ASN_TIME_H */
