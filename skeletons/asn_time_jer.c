/*-
 * The JER half of asn_time.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_time.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_encoder.h>

asn_dec_rval_t
asn_time_decode_jer(asn_time_kind_e kind,
                    const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td,
                    const asn_jer_constraints_t *constraints, void **sptr,
                    const void *buf_ptr, size_t size) {
    const OCTET_STRING_t *st;
    asn_time_t parsed;
    asn_dec_rval_t rv = OCTET_STRING_decode_jer_utf8(
        opt_codec_ctx, td, constraints, sptr, buf_ptr, size);

    st = (const OCTET_STRING_t *)*sptr;
    if(rv.code == RC_OK
       && (!st || asn_time_parse(kind, (const char *)st->buf, st->size,
                                 &parsed)))
        rv.code = RC_FAIL;
    return rv;
}

asn_enc_rval_t
asn_time_encode_jer(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                    const asn_jer_constraints_t *constraints, const void *sptr,
                    int ilevel, enum jer_encoder_flags_e flags,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    char *text = asn_time_canonical_value(kind, (const OCTET_STRING_t *)sptr);

    /* No canonical JER: the value as it is, when it is one of the type */
    if(!text) ASN__ENCODE_FAILED;
    asn_time_release(text);
    return OCTET_STRING_encode_jer_utf8(td, constraints, sptr, ilevel, flags,
                                        cb, app_key);
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
