//go:build asn1cgo_oer

/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_codecs_prim.h>

/*
 * The OER encoder of any type.
 */
asn_enc_rval_t
oer_encode(const asn_TYPE_descriptor_t *type_descriptor, const void *struct_ptr,
           asn_app_consume_bytes_f *consume_bytes, void *app_key) {
    ASN_DEBUG("OER encoder invoked for %s", type_descriptor->name);

    /*
     * Invoke type-specific encoder.
     */
    if(!type_descriptor->op->oer_encoder) {
        asn_enc_rval_t er = {0, 0, 0};
        ASN_DEBUG("OER encoder is not defined for %s", type_descriptor->name);
        er.encoded = -1;
        er.failed_type = type_descriptor;
        er.structure_ptr = struct_ptr;
        return er;
    }

    return type_descriptor->op->oer_encoder(
        type_descriptor, 0,
        struct_ptr, /* Pointer to the destination structure */
        consume_bytes, app_key);
}

/*
 * Argument type and callback necessary for oer_encode_to_buffer().
 */
typedef struct enc_to_buf_arg {
        void *buffer;
        size_t left;
} enc_to_buf_arg;
static int
encode_to_buffer_cb(const void *buffer, size_t size, void *key) {
    enc_to_buf_arg *arg = (enc_to_buf_arg *)key;

    if(arg->left < size) return -1; /* Data exceeds the available buffer size */

    if(size) memcpy(arg->buffer, buffer, size);
    arg->buffer = ((char *)arg->buffer) + size;
    arg->left -= size;

    return 0;
}

/*
 * A variant of the oer_encode() which encodes the data into the provided buffer
 */
asn_enc_rval_t
oer_encode_to_buffer(const asn_TYPE_descriptor_t *type_descriptor,
                     const asn_oer_constraints_t *constraints,
                     const void *struct_ptr, /* Structure to be encoded */
                     void *buffer,           /* Pre-allocated buffer */
                     size_t buffer_size      /* Initial buffer size (maximum) */
) {
    enc_to_buf_arg arg;
    asn_enc_rval_t ec;

    arg.buffer = buffer;
    arg.left = buffer_size;

    if(type_descriptor->op->oer_encoder == NULL) {
        ec.encoded = -1;
        ec.failed_type = type_descriptor;
        ec.structure_ptr = struct_ptr;
        ASN_DEBUG("OER encoder is not defined for %s",
                type_descriptor->name);
    } else {
        ec = type_descriptor->op->oer_encoder(
            type_descriptor, constraints,
            struct_ptr, /* Pointer to the destination structure */
            encode_to_buffer_cb, &arg);
        if(ec.encoded != -1) {
            assert(ec.encoded == (ssize_t)(buffer_size - arg.left));
            /* Return the encoded contents size */
        }
    }
    return ec;
}

asn_enc_rval_t
oer_encode_primitive(const asn_TYPE_descriptor_t *td,
                     const asn_oer_constraints_t *constraints, const void *sptr,
                     asn_app_consume_bytes_f *cb, void *app_key) {
    const ASN__PRIMITIVE_TYPE_t *st = (const ASN__PRIMITIVE_TYPE_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    ssize_t ret;

    (void)constraints;

    if(!st || (!st->buf && st->size)) ASN__ENCODE_FAILED;

    ASN_DEBUG("Encoding %s (%" ASN_PRI_SIZE " bytes)", td ? td->name : "", st->size);

    /*
     * X.696 (08/2015) #27.2
     */
    ret = oer_serialize_length(st->size, cb, app_key);
    if(ret < 0) {
        ASN__ENCODE_FAILED;
    }
    er.encoded += ret;

    er.encoded += st->size;
    if(cb(st->buf, st->size, app_key) < 0) {
        ASN__ENCODE_FAILED;
    } else {
        ASN__ENCODED_OK(er);
    }
}

/*
 * A growing buffer for the contents of an open type.
 */
struct oer_open_type_buffer {
    uint8_t *buf;
    size_t length;
    size_t allocated;
    int failed; /* Out of memory: the contents are incomplete */
};

static int
oer__append_bytes(const void *buffer, size_t size, void *key) {
    struct oer_open_type_buffer *ob = (struct oer_open_type_buffer *)key;

    if(size > ob->allocated - ob->length) {
        size_t new_size = ob->allocated ? ob->allocated : 16;
        void *p;

        while(size > new_size - ob->length) {
            if(new_size > ((size_t)-1) / 2) {
                ob->failed = 1;
                return -1;
            }
            new_size *= 2;
        }
        p = REALLOC(ob->buf, new_size);
        if(!p) {
            ob->failed = 1;
            return -1;
        }
        ob->buf = (uint8_t *)p;
        ob->allocated = new_size;
    }

    if(size) memcpy(ob->buf + ob->length, buffer, size);
    ob->length += size;
    return 0;
}

/*
 * X.696 #30: a length determinant, then the encoding of the value. The value
 * is encoded once, into a buffer: encoding it first to count the octets and
 * again to write them doubles the work at every level of nesting.
 */
ssize_t
oer_open_type_put(const asn_TYPE_descriptor_t *td,
                  const asn_oer_constraints_t *constraints, const void *sptr,
                  asn_app_consume_bytes_f *cb, void *app_key) {
    struct oer_open_type_buffer ob = {0, 0, 0, 0};
    asn_enc_rval_t er = {0,0,0};
    ssize_t len_len;
    ssize_t result = -1;

    if(!td->op->oer_encoder) return -1;

    er = td->op->oer_encoder(td, constraints, sptr, oer__append_bytes, &ob);
    if(er.encoded >= 0 && !ob.failed) {
        assert(ob.length == (size_t)er.encoded);
        len_len = oer_serialize_length(ob.length, cb, app_key);
        if(len_len >= 0
           && (ob.length == 0 || cb(ob.buf, ob.length, app_key) >= 0)) {
            result = len_len + er.encoded;
        }
    }

    FREEMEM(ob.buf);
    return result;
}
