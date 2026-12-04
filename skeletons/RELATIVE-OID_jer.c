/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <RELATIVE-OID.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

/*
 * X.697 26: RELATIVE-OID is the JSON string of its dotted arcs
 * ("8571.3.2"), X.697 33: the XMLRelativeOIDValue text, so numbers or
 * identifier(number); a bare identifier is refused (no table of names) and
 * so are braces.
 */
static enum jer_pbd_rval
RELATIVE_OID__jer_body_decode(const asn_TYPE_descriptor_t *td, void *sptr,
                                   const void *chunk_buf, size_t chunk_size) {
    RELATIVE_OID_t *st = (RELATIVE_OID_t *)sptr;
    const char *content;
    size_t content_size;
    uint8_t *text = NULL;
    size_t text_size = 0;
    asn_oid_arc_t *arcs;
    size_t num_arcs;
    int ret;

    (void)td;

    if(jer_string_span(chunk_buf, chunk_size, &content, &content_size))
        return JPBD_BROKEN_ENCODING;
    /* The string denoted by the JSON string, so the escapes are undone */
    if(jer_unescape(content, content_size, JER_UNESC_UTF8, &text, &text_size))
        return JPBD_BROKEN_ENCODING;

    ret = OBJECT_IDENTIFIER__text_to_arcs((const char *)text, text_size, 0,
                                          &arcs, &num_arcs);
    FREEMEM(text);
    if(ret == -2) return JPBD_SYSTEM_FAILURE;
    if(ret) return JPBD_BROKEN_ENCODING;

    ret = RELATIVE_OID_set_arcs(st, arcs, num_arcs);
    FREEMEM(arcs);

    /* Fails for a first arc above 2 or a second one above 39 under 0/1. */
    return ret ? JPBD_BROKEN_ENCODING : JPBD_BODY_CONSUMED;
}

asn_dec_rval_t
RELATIVE_OID_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                             const asn_TYPE_descriptor_t *td,
                             const asn_jer_constraints_t *constraints,
                             void **sptr, const void *buf_ptr, size_t size) {
    (void)constraints;
    return jer_decode_primitive(opt_codec_ctx, td, sptr,
                                sizeof(RELATIVE_OID_t), buf_ptr, size,
                                RELATIVE_OID__jer_body_decode);
}

asn_enc_rval_t
RELATIVE_OID_encode_jer(const asn_TYPE_descriptor_t *td,
                             const asn_jer_constraints_t *constraints,
                             const void *sptr, int ilevel,
                             enum jer_encoder_flags_e flags,
                             asn_app_consume_bytes_f *cb, void *app_key) {
    const RELATIVE_OID_t *st = (const RELATIVE_OID_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    ssize_t oid_encoded;

    (void)td;
    (void)constraints;
    (void)ilevel;
    (void)flags;

    /* No arcs has no text form (X.680 33.3), see RELATIVE_OID_constraint(). */
    if(!st || !st->buf || !st->size) ASN__ENCODE_FAILED;

    ASN__CALLBACK("\"", 1);
    oid_encoded = RELATIVE_OID__dump_body(st, cb, app_key);
    if(oid_encoded < 0) goto cb_failed;
    er.encoded += oid_encoded;
    ASN__CALLBACK("\"", 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
