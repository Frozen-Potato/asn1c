/*-
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_DER_ENCODER_H_
#define	_DER_ENCODER_H_

#include <asn_application.h>

#ifdef __cplusplus
extern "C" {
#endif

struct asn_TYPE_descriptor_s;	/* Forward declaration */

/*
 * The DER encoder of any type. May be invoked by the application.
 * Produces DER- and BER-compliant encoding. (DER is a subset of BER).
 *
 * NOTE: Use the ber_decode() function (ber_decoder.h) to decode data
 * produced by der_encode().
 */
asn_enc_rval_t der_encode(const struct asn_TYPE_descriptor_s *type_descriptor,
                          const void *struct_ptr, /* Structure to be encoded */
                          asn_app_consume_bytes_f *consume_bytes_cb,
                          void *app_key /* Arbitrary callback argument */
);

/* A variant of der_encode() which encodes data into the pre-allocated buffer */
asn_enc_rval_t der_encode_to_buffer(
    const struct asn_TYPE_descriptor_s *type_descriptor,
    const void *struct_ptr, /* Structure to be encoded */
    void *buffer,           /* Pre-allocated buffer */
    size_t buffer_size      /* Initial buffer size (maximum) */
);

/*
 * Type of the generic DER encoder.
 */
typedef asn_enc_rval_t(der_type_encoder_f)(
    const struct asn_TYPE_descriptor_s *type_descriptor,
    const void *struct_ptr, /* Structure to be encoded */
    int tag_mode,           /* {-1,0,1}: IMPLICIT, no, EXPLICIT */
    ber_tlv_tag_t tag, asn_app_consume_bytes_f *consume_bytes_cb, /* Callback */
    void *app_key /* Arbitrary callback argument */
);


/*******************************
 * INTERNALLY USEFUL FUNCTIONS *
 *******************************/

/*
 * Write out leading TL[v] sequence according to the type definition.
 */
ssize_t der_write_tags(const struct asn_TYPE_descriptor_s *type_descriptor,
                       size_t struct_length,
                       int tag_mode,      /* {-1,0,1}: IMPLICIT, no, EXPLICIT */
                       int last_tag_form, /* {0,!0}: prim, constructed */
                       ber_tlv_tag_t tag,
                       asn_app_consume_bytes_f *consume_bytes_cb,
                       void *app_key);

/*
 * The length of a constructed value precedes its contents (X.690 8.1.3). The
 * encoder called by the application runs a pass which keeps the length of
 * every constructed value, then a pass which writes and reads them back, in
 * the same order; not to size every value once more at every level. Both
 * passes have asn__der_pass_cb as their callback.
 */
struct asn__der_lengths;
typedef struct asn__der_pass_s {
    struct asn__der_lengths *lengths;
    asn_app_consume_bytes_f *cb; /* 0 in the pass which sizes */
    void *key;
} asn__der_pass_t;

asn_app_consume_bytes_f asn__der_pass_cb;

#define ASN__DER_PASS(cb, key) \
    ((cb) == asn__der_pass_cb ? (asn__der_pass_t *)(key) : 0)

/*
 * Run both passes of encoder into *erval; a failure of the first one is the
 * result. Returns 0 if the caller has to encode without kept lengths instead:
 * nothing is written then.
 */
int asn__der_two_passes(der_type_encoder_f *encoder,
                        const struct asn_TYPE_descriptor_s *td,
                        const void *sptr, int tag_mode, ber_tlv_tag_t tag,
                        asn_app_consume_bytes_f *cb, void *app_key,
                        asn_enc_rval_t *erval);
/*
 * For a constructed value, pass being 0 without kept lengths. Returns 1 with
 * *slot the kept length, or 0: size the contents and give the length to
 * asn__der_keep() with *slot, left as it is. -1: failure.
 */
int asn__der_length(asn__der_pass_t *pass, size_t *slot);
void asn__der_keep(asn__der_pass_t *pass, size_t place, size_t length);
/* The first pass did not visit in the order without kept lengths */
void asn__der_redo(asn__der_pass_t *pass);
/* The callback for the own output: 0 when only sizing */
#define ASN__DER_OUTPUT(pass, cb) ((pass) && !(pass)->cb ? 0 : (cb))
/*
 * An encoder which does not know of the passes is given the callback and the
 * key of the application, or 0 in the pass which sizes: mcb and mkey, set to
 * what the encoder of the member type td gets. Not a function, not to take
 * stack at every level.
 */
#define ASN__DER_FOR_MEMBER(td, mcb, mkey)                                    \
    do {                                                                    \
        if((mcb) == asn__der_pass_cb                                         \
           && (td)->op->der_lengths_encoder != (td)->op->der_encoder) {      \
            const asn__der_pass_t *pass_ = (const asn__der_pass_t *)(mkey);   \
            (mcb) = pass_->cb;                                              \
            (mkey) = pass_->cb ? pass_->key : 0;                            \
        }                                                                   \
    } while(0)

#ifdef __cplusplus
}
#endif

#endif	/* _DER_ENCODER_H_ */
