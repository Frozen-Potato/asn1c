/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_DISABLE_OER_SUPPORT

#include <asn_internal.h>
#include <NativeInteger.h>
#include <errno.h>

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

asn_dec_rval_t
NativeInteger_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td,
                         const asn_oer_constraints_t *constraints,
                         void **nint_ptr, const void *ptr, size_t size) {
    const asn_INTEGER_specifics_t *specs =
        (const asn_INTEGER_specifics_t *)td->specifics;
    asn_dec_rval_t rval = {RC_OK, 0};
    asn_int_t *native = (asn_int_t *)*nint_ptr;
    INTEGER_t tmpint;
    INTEGER_t *tmpintptr = &tmpint;

    memset(&tmpint, 0, sizeof(tmpint));

    if(!native) {
        native = (asn_int_t *)asn__struct_new(nint_ptr, sizeof(*native));
        if(!native) ASN__DECODE_FAILED;
    }

    /*
     * OPTIMIZATION: Encode directly rather than passing through INTEGER.
     * Saves a memory allocation.
     */
    rval = INTEGER_decode_oer(opt_codec_ctx, td, constraints,
                              (void **)&tmpintptr, ptr, size);
    if(rval.code != RC_OK) {
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_INTEGER, &tmpint);
        return rval;
    }

    if(specs && specs->field_unsigned) {
        asn_uint_t ul;
        int ok = Native__INTEGER2uint_nosign(&tmpint, &ul) == 0;
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_INTEGER, &tmpint);
        if(ok) {
            *native = ul;
        } else {
            rval.code = RC_FAIL;
            return rval;
        }
    } else {
        asn_int_t l;
        int ok = asn_INTEGER2int64(&tmpint, &l) == 0;
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_INTEGER, &tmpint);
        if(ok) {
            *native = l;
        } else {
            rval.code = RC_FAIL;
            return rval;
        }
    }

    return rval;
}

/*
 * Encode as Canonical OER.
 */
asn_enc_rval_t
NativeInteger_encode_oer(const asn_TYPE_descriptor_t *td,
                         const asn_oer_constraints_t *constraints,
                         const void *sptr, asn_app_consume_bytes_f *cb,
                         void *app_key) {
    const asn_INTEGER_specifics_t *specs =
        (const asn_INTEGER_specifics_t *)td->specifics;
    INTEGER_t tmpint;
    asn_int_t native;

    if(!sptr) ASN__ENCODE_FAILED;

    native = *(const asn_int_t *)sptr;
    memset(&tmpint, 0, sizeof(tmpint));

    ASN_DEBUG("Encoding %s %" ASN_PRId_INT " as NativeInteger", td ? td->name : "", native);

    if((specs && specs->field_unsigned) ? asn_umax2INTEGER(&tmpint, native)
                                        : asn_imax2INTEGER(&tmpint, native)) {
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_INTEGER, &tmpint);
        ASN__ENCODE_FAILED;
    } else {
        asn_enc_rval_t er =
            INTEGER_encode_oer(td, constraints, &tmpint, cb, app_key);
        if(er.structure_ptr == &tmpint) er.structure_ptr = sptr;
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_INTEGER, &tmpint);
        return er;
    }
}

#endif  /* ASN_DISABLE_OER_SUPPORT */
