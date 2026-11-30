/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <NativeEnumerated.h>
#include <ENUMERATED.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

/*
 * Read an INTEGER into an asn_uint_t the way asn_INTEGER2ulong() did: the sign
 * is ignored (a negative INTEGER reads as a large unsigned value), -1/ERANGE
 * if it does not fit. asn_INTEGER2uint64() would reject negative values.
 */
static int
Native__INTEGER2uint_nosign(const INTEGER_t *st, asn_uint_t *out) {
    uintmax_t v;
    if(asn_INTEGER2umax(st, &v) != 0) return -1;
#if UINTMAX_MAX > UINT64_MAX
    if(v > ASN_UINT_MAX) {
        errno = ERANGE;
        return -1;
    }
#endif
    *out = (asn_uint_t)v;
    return 0;
}

#include <jer_decoder.h>
#include <jer_encoder.h>

asn_dec_rval_t
NativeEnumerated_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                            const asn_TYPE_descriptor_t *td,
                            const asn_jer_constraints_t *constraints,
                            void **sptr, const void *buf_ptr, size_t size) {
    const asn_INTEGER_specifics_t *specs =
        (const asn_INTEGER_specifics_t *)td->specifics;
    asn_dec_rval_t rval;
    INTEGER_t st;
    void *st_ptr = (void *)&st;
    asn_int_t *native = (asn_int_t *)*sptr;

    if(!native) {
        native = (asn_int_t *)(*sptr = CALLOC(1, sizeof(*native)));
        if(!native) ASN__DECODE_FAILED;
    }

    memset(&st, 0, sizeof(st));
    rval = ENUMERATED_decode_jer(opt_codec_ctx, td, constraints, &st_ptr,
                                 buf_ptr, size);
    if(rval.code == RC_OK) {
        asn_int_t l;
        if((specs && specs->field_unsigned)
               ? Native__INTEGER2uint_nosign(&st, (asn_uint_t *)&l) /* sic */
               : asn_INTEGER2int64(&st, &l)) {
            rval.code = RC_FAIL;
            rval.consumed = 0;
        } else {
            *native = l;
        }
    } else {
        rval.consumed = 0;
    }
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_INTEGER, &st);
    return rval;
}

asn_enc_rval_t
NativeEnumerated_encode_jer(const asn_TYPE_descriptor_t *td,
                            const asn_jer_constraints_t *constraints,
                            const void *sptr, int ilevel,
                            enum jer_encoder_flags_e flags,
                            asn_app_consume_bytes_f *cb, void *app_key) {
    const asn_INTEGER_specifics_t *specs =
        (const asn_INTEGER_specifics_t *)td->specifics;
    asn_enc_rval_t er = {0, 0, 0};
    const asn_int_t *native = (const asn_int_t *)sptr;
    const asn_INTEGER_enum_map_t *el;

    (void)constraints;
    (void)ilevel;
    (void)flags;

    if(!native) ASN__ENCODE_FAILED;

    el = INTEGER_map_value2enum(specs, *native);
    if(!el) {
        ASN_DEBUG("ASN.1 forbids dealing with unknown value of ENUMERATED type");
        ASN__ENCODE_FAILED;
    }
    er.encoded = asn__format_to_callback(cb, app_key, "\"%s\"", el->enum_name);
    if(er.encoded < 0) ASN__ENCODE_FAILED;
    ASN__ENCODED_OK(er);
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
