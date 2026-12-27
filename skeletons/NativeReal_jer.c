/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <NativeReal.h>
#include <REAL.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

int NativeReal__listed_base10(const asn_TYPE_descriptor_t *td, double d);

/*
 * Decode the chunk of JSON text encoding REAL.
 */
asn_dec_rval_t
NativeReal_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td,
                      const asn_jer_constraints_t *constraints, void **sptr,
                      const void *buf_ptr, size_t size) {
    asn_dec_rval_t rval;
    REAL_t st = { 0, 0 };
    REAL_t *stp = &st;

    rval = REAL_decode_jer(opt_codec_ctx, td, constraints, (void **)&stp,
                           buf_ptr, size);
    if(rval.code == RC_OK) {
        double d;
        if(asn_REAL2double(&st, &d) || NativeReal__set(td, sptr, d) < 0) {
            rval.code = RC_FAIL;
            rval.consumed = 0;
        }
    } else {
        /* Convert all errors into RC_FAIL */
        rval.consumed = 0;
    }
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_REAL, &st);
    return rval;
}

asn_enc_rval_t
NativeReal_encode_jer(const asn_TYPE_descriptor_t *td,
                      const asn_jer_constraints_t *constraints,
                      const void *sptr, int ilevel,
                      enum jer_encoder_flags_e flags,
                      asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};
    const asn_jer_constraints_t *own = td->encoding_constraints.jer_constraints;
    double d;
    ssize_t len;
    int object;

    if(!sptr) ASN__ENCODE_FAILED;
    d = NativeReal__get_double(td, sptr);
    /*
     * The values of a type marked ASN_JER_REAL_ENCODE_BASE10 are base 10
     * values. Unless the base of the type is constrained to 10 only, a base
     * 10 value that is not zero is the object of X.697 23.4 (23.1.5).
     */
    object = ((own && (own->flags & ASN_JER_REAL_ENCODE_BASE10)
               && !(own->flags & ASN_JER_REAL_BASE10_ONLY))
              || NativeReal__listed_base10(td, d))
             && !(constraints
                  && (constraints->flags & ASN_JER_REAL_BASE10_ONLY))
             && d != 0.0 && d - d == 0.0;
    if(object) {
        ASN__CALLBACK("{", 1);
        if(flags & JER_F_MINIFIED) {
            ASN__CALLBACK("\"base10Value\":", 14);
        } else {
            ASN__TEXT_INDENT(1, ilevel + 1);
            ASN__CALLBACK("\"base10Value\": ", 15);
        }
    }
    /* A float is written as its double, like XER: the decoder refuses a
     * text that is not exactly a float at double precision. */
    len = REAL__jer_dump(d, 0, cb, app_key);
    if(len < 0) ASN__ENCODE_FAILED;
    er.encoded += len;
    if(object) {
        if(!(flags & JER_F_MINIFIED)) ASN__TEXT_INDENT(1, ilevel);
        ASN__CALLBACK("}", 1);
    }

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
