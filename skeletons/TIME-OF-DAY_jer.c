/*-
 * X.697 40: a time value is a JSON string of its XMLTimeValue.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <TIME-OF-DAY.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

asn_dec_rval_t
TIME_OF_DAY_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td,
               const asn_jer_constraints_t *constraints, void **sptr,
               const void *buf_ptr, size_t size) {
    return asn_time_decode_jer(ASN_TIME_TIME_OF_DAY, opt_codec_ctx, td, constraints, sptr,
                               buf_ptr, size);
}

asn_enc_rval_t
TIME_OF_DAY_encode_jer(const asn_TYPE_descriptor_t *td,
               const asn_jer_constraints_t *constraints, const void *sptr,
               int ilevel, enum jer_encoder_flags_e flags,
               asn_app_consume_bytes_f *cb, void *app_key) {
    return asn_time_encode_jer(ASN_TIME_TIME_OF_DAY, td, constraints, sptr, ilevel, flags,
                               cb, app_key);
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
