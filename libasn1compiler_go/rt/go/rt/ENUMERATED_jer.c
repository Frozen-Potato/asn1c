/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <ENUMERATED.h>
#include <INTEGER.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

const char *
ENUMERATED_jer_text(const asn_TYPE_descriptor_t *td,
                    const asn_jer_constraints_t *constraints, asn_int_t value) {
    const asn_INTEGER_enum_map_t *el;
    const asn_jer_enum_text_t *entry;
    if(!constraints) constraints = td->encoding_constraints.jer_constraints;
    if(constraints && constraints->enum_text) {
        for(entry = constraints->enum_text; entry->text; entry++)
            if(entry->value == value) return entry->text;
        return NULL;
    }
    el = INTEGER_map_value2enum((const asn_INTEGER_specifics_t *)td->specifics, value);
    return el ? el->enum_name : NULL;
}

/* X.697 22: ENUMERATED is a JSON string holding an identifier or TEXT. */
static enum jer_pbd_rval
ENUMERATED__jer_body_decode(const asn_TYPE_descriptor_t *td, void *sptr,
                            const void *chunk_buf, size_t chunk_size) {
    INTEGER_t *st = (INTEGER_t *)sptr;
    const asn_INTEGER_enum_map_t *el;
    const char *content;
    size_t content_size;
    uint8_t *name;
    size_t name_size;

    if(jer_string_span(chunk_buf, chunk_size, &content, &content_size))
        return JPBD_BROKEN_ENCODING;
    if(td->encoding_constraints.jer_constraints
       && td->encoding_constraints.jer_constraints->enum_text) {
        const asn_jer_enum_text_t *entry = td->encoding_constraints.jer_constraints->enum_text;
        for(; entry->text; entry++) {
            if(jer_key_equals(content, content_size, entry->text))
                return asn_imax2INTEGER(st, entry->value)
                    ? JPBD_SYSTEM_FAILURE : JPBD_BODY_CONSUMED;
        }
        /* X.680 7.2: the TEXT of a newer addition may be any string */
        if(INTEGER_takes_unknown(
               (const asn_INTEGER_specifics_t *)td->specifics))
            return asn_imax2INTEGER(st, INT64_MIN)
                ? JPBD_SYSTEM_FAILURE : JPBD_BODY_CONSUMED;
        return JPBD_BROKEN_ENCODING;
    }
    if(jer_unescape(content, content_size, JER_UNESC_UTF8, &name, &name_size))
        return JPBD_BROKEN_ENCODING;
    el = INTEGER_map_name2enum((const asn_INTEGER_specifics_t *)td->specifics,
                               (const char *)name,
                               (const char *)name + name_size);
    /* X.680 7.2: an enumeration of a newer version */
    if(!el
       && INTEGER_takes_unknown(
           (const asn_INTEGER_specifics_t *)td->specifics)
       && INTEGER_is_identifier((const char *)name, name_size)) {
        FREEMEM(name);
        return asn_imax2INTEGER(st, INT64_MIN)
            ? JPBD_SYSTEM_FAILURE : JPBD_BODY_CONSUMED;
    }
    FREEMEM(name);
    if(!el) {
        ASN_DEBUG("Unknown identifier for ENUMERATED");
        return JPBD_BROKEN_ENCODING;
    }
    if(asn_imax2INTEGER(st, el->nat_value)) return JPBD_SYSTEM_FAILURE;
    return JPBD_BODY_CONSUMED;
}

asn_dec_rval_t
ENUMERATED_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td,
                      const asn_jer_constraints_t *constraints, void **sptr,
                      const void *buf_ptr, size_t size) {
    asn_TYPE_descriptor_t override;
    if(constraints) {
        override = *td;
        override.encoding_constraints.jer_constraints = constraints;
        td = &override;
    }
    return jer_decode_primitive(opt_codec_ctx, td, sptr, sizeof(INTEGER_t),
                                buf_ptr, size, ENUMERATED__jer_body_decode);
}

asn_enc_rval_t
ENUMERATED_encode_jer(const asn_TYPE_descriptor_t *td,
                      const asn_jer_constraints_t *constraints,
                      const void *sptr, int ilevel,
                      enum jer_encoder_flags_e flags,
                      asn_app_consume_bytes_f *cb, void *app_key) {
    const INTEGER_t *st = (const INTEGER_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    asn_int_t value;
    const char *text;

    (void)ilevel;
    (void)flags;

    if(!st || !st->buf) ASN__ENCODE_FAILED;
    if(asn_INTEGER2int64(st, &value)) ASN__ENCODE_FAILED;

    text = ENUMERATED_jer_text(td, constraints, value);
    if(!text) {
        ASN_DEBUG("ASN.1 forbids dealing with unknown value of ENUMERATED type");
        ASN__ENCODE_FAILED;
    }
    er.encoded = jer_write_string(text, strlen(text), cb, app_key);
    if(er.encoded < 0) ASN__ENCODE_FAILED;
    ASN__ENCODED_OK(er);
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
