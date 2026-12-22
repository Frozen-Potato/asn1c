/*-
 * The EXTERNAL type in JER (X.697 37).
 * Redistribution and modifications are permitted subject to BSD license.
 * See EXTERNAL_type.h.
 */
#include <asn_internal.h>
#include <EXTERNAL_type.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

asn_dec_rval_t
EXTERNAL_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td,
                    const asn_jer_constraints_t *constraints, void **sptr,
                    const void *ptr, size_t size) {
    asn_dec_rval_t rval = SEQUENCE_decode_jer(opt_codec_ctx, td, constraints,
                                              sptr, ptr, size);

    if(rval.code == RC_OK && !EXTERNAL__has_reference(*sptr)) {
        rval.code = RC_FAIL;
        rval.consumed = 0;
    }
    return rval;
}

asn_enc_rval_t
EXTERNAL_encode_jer(const asn_TYPE_descriptor_t *td,
                    const asn_jer_constraints_t *constraints, const void *sptr,
                    int ilevel, enum jer_encoder_flags_e flags,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    if(sptr && !EXTERNAL__has_reference(sptr)) ASN__ENCODE_FAILED;
    return SEQUENCE_encode_jer(td, constraints, sptr, ilevel, flags, cb,
                               app_key);
}

/* single-ASN1-type: JER writes the typed value, only the application can */
asn_dec_rval_t
EXTERNAL_single_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td,
                           const asn_jer_constraints_t *constraints,
                           void **sptr, const void *ptr, size_t size) {
    asn_dec_rval_t rval = {RC_FAIL, 0};

    (void)opt_codec_ctx;
    (void)td;
    (void)constraints;
    (void)sptr;
    (void)ptr;
    (void)size;
    return rval;
}

asn_enc_rval_t
EXTERNAL_single_encode_jer(const asn_TYPE_descriptor_t *td,
                           const asn_jer_constraints_t *constraints,
                           const void *sptr, int ilevel,
                           enum jer_encoder_flags_e flags,
                           asn_app_consume_bytes_f *cb, void *app_key) {
    (void)constraints;
    (void)ilevel;
    (void)flags;
    (void)cb;
    (void)app_key;
    ASN__ENCODE_FAILED;
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
