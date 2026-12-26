/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_DISABLE_OER_SUPPORT

#include <asn_internal.h>
#include <BIT_STRING.h>
#include <errno.h>

asn_dec_rval_t
BIT_STRING_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td,
                      const asn_oer_constraints_t *constraints, void **sptr,
                      const void *ptr, size_t size) {
    BIT_STRING_t *st = (BIT_STRING_t *)*sptr;
    const asn_oer_constraints_t *cts =
        constraints ? constraints : td->encoding_constraints.oer_constraints;
    int64_t ct_size = cts ? cts->size : -1;
    asn_dec_rval_t rval = {RC_OK, 0};
    size_t expected_length = 0;
    int unused = 0;     /* stored only together with the octets */

    (void)opt_codec_ctx;

    if(!st) {
        st = (BIT_STRING_t *)asn__struct_new(sptr, sizeof(*st));
        if(!st) ASN__DECODE_FAILED;
    }

    if(ct_size >= 0) {
        uint64_t ct_bytes = (uint64_t)ct_size / 8 + (ct_size % 8 != 0);
        /* a fixed size that no memory holds: no data is ever enough */
        if(ct_bytes > SIZE_MAX - 1) ASN__DECODE_STARVED;
        expected_length = (size_t)ct_bytes;
        unused = (8 - (ct_size & 7)) & 7;
    } else {
        /*
         * X.696 (08/2015) #13.3.1
         * Encode length determinant as _number of octets_, but only
         * if upper bound is not equal to lower bound.
         */
        ssize_t len_len = oer_fetch_length(ptr, size, &expected_length);
        if(len_len > 0) {
            ptr = (const char *)ptr + len_len;
            size -= len_len;
        } else if(len_len == 0) {
            ASN__DECODE_STARVED;
        } else if(len_len < 0) {
            ASN__DECODE_FAILED;
        }

        if(expected_length < 1) {
            ASN__DECODE_FAILED;
        } else if(expected_length > size) {
            ASN__DECODE_STARVED;
        }

        unused = ((const uint8_t *)ptr)[0];
        if(unused & ~7) {
            ASN_DEBUG("%s: unused bits outside of 0..7 range", td->name);
            ASN__DECODE_FAILED;
        }
        ptr = (const char *)ptr + 1;
        size--;
        expected_length--;
        rval.consumed = len_len + 1;

        /* X.696 13.3.4: an empty value has the initial octet 0 */
        if(expected_length == 0 && unused) {
            ASN_DEBUG("%s: unused bits in an empty BIT STRING", td->name);
            ASN__DECODE_FAILED;
        }
    }

    if(size < expected_length) {
        ASN__DECODE_STARVED;
    } else {
        if(asn__buf_assign(&st->buf, ptr, expected_length)) {
            ASN__DECODE_FAILED;
        }
        st->size = expected_length;
        st->bits_unused = unused;
        if(expected_length > 0) {
            uint8_t *last = st->buf + expected_length - 1;
            *last &= (0xff << unused);
        }

        rval.consumed += expected_length;
        return rval;
    }
}

static int
BIT_STRING__is_named(const asn_TYPE_descriptor_t *td) {
    const asn_OCTET_STRING_specifics_t *specs =
        td->specifics ? (const asn_OCTET_STRING_specifics_t *)td->specifics
                      : &asn_SPC_BIT_STRING_specs;
    return specs->has_named_bits;
}

/* Whether a value bit at position "from" or later is 1 */
static int
BIT_STRING__has_one_from(const BIT_STRING_t *st, uint64_t from) {
    size_t bits = 8 * st->size - st->bits_unused;
    uint64_t i;

    for(i = from; i < bits; i++) {
        if(st->buf[i >> 3] & (0x80 >> (i & 7))) return 1;
    }
    return 0;
}

static asn_enc_rval_t BIT_STRING__encode_oer_value(
    const asn_TYPE_descriptor_t *td, int64_t ct_size, const BIT_STRING_t *st,
    asn_app_consume_bytes_f *cb, void *app_key);

/*
 * Encode as Canonical OER.
 */
asn_enc_rval_t
BIT_STRING_encode_oer(const asn_TYPE_descriptor_t *td,
                      const asn_oer_constraints_t *constraints,
                      const void *sptr, asn_app_consume_bytes_f *cb,
                      void *app_key) {
    const BIT_STRING_t *st = (const BIT_STRING_t *)sptr;
    const asn_oer_constraints_t *cts =
        constraints ? constraints : td->encoding_constraints.oer_constraints;
    int64_t ct_size = cts ? cts->size : -1;
    BIT_STRING_t tmp;
    uint8_t *to_free = NULL;
    asn_enc_rval_t er;

    if(!st) ASN__ENCODE_FAILED;

    /*
     * X.696 31.6: CANONICAL-OER of a variable-size BIT STRING with a
     * NamedBitList has no trailing 0 bits (not below a size lower bound).
     * A fixed size is written as is.
     */
    if(ct_size < 0) {
        st = BIT_STRING__named_value(td, NULL, st, &tmp, &to_free, 1);
        if(!st) ASN__ENCODE_FAILED;
    }
    er = BIT_STRING__encode_oer_value(td, ct_size, st, cb, app_key);
    FREEMEM(to_free);
    /* a failure names the caller's structure, not the prepared copy */
    if(er.encoded < 0 && er.structure_ptr == (const void *)st)
        er.structure_ptr = sptr;
    return er;
}

static asn_enc_rval_t
BIT_STRING__encode_oer_value(const asn_TYPE_descriptor_t *td, int64_t ct_size,
                             const BIT_STRING_t *st,
                             asn_app_consume_bytes_f *cb, void *app_key) {
    const void *sptr = st;  /* named by the failure macros */
    asn_enc_rval_t erval = {0, 0, 0};
    size_t trailing_zeros = 0;
    int fix_last_byte = 0;
    BIT_STRING_t cut;

    if(BIT_STRING__MALFORMED(st)) {
        ASN_DEBUG("BIT STRING %s: no buffer or bad unused bits %d", td->name,
                  st->bits_unused);
        ASN__ENCODE_FAILED;
    }

    if(ct_size >= 0) {
        uint64_t ct_bytes = (uint64_t)ct_size / 8 + (ct_size % 8 != 0);
        /* more octets than any result can count */
        if(ct_bytes > SIZE_MAX / 2) ASN__ENCODE_FAILED;
        /*
         * X.696 13.2.2, 13.2.4: a 1 bit beyond the size is not a value of
         * the type, also where it lies in the last octet; it is neither
         * written (the unused bits are 0) nor silently dropped.
         */
        if(BIT_STRING__has_one_from(st, (uint64_t)ct_size)) {
            ASN_DEBUG("BIT STRING %s has a 1 bit beyond its size %" PRId64,
                      td->name, ct_size);
            ASN__ENCODE_FAILED;
        }
        /*
         * X.696 13.2.4: with a NamedBitList, 0 bits are removed to satisfy
         * the size.
         */
        if(st->size > ct_bytes && BIT_STRING__is_named(td)) {
            cut = *st;
            cut.size = (size_t)ct_bytes;
            cut.bits_unused = 0;
            st = &cut;
        }
        if(st->size > ct_bytes) {
            ASN_DEBUG("More bits in BIT STRING %s (%" ASN_PRI_SSIZE ") than constrained %" PRId64 "",
                      td->name, 8 * st->size - st->bits_unused, ct_size);
            ASN__ENCODE_FAILED;
        }
        trailing_zeros = (size_t)ct_bytes - st->size;
        /*
         * X.696 13.2.4: with a NamedBitList, 0 bits are added to satisfy
         * the size. Without one (13.2.2) the series of octets holds the
         * bits of the value, and a value of another number of bits, by
         * octets or by bits, also a longer one with 0 bits only, is not a
         * value of the type (X.680 22.6): fail, do not invent or drop bits.
         */
        if((trailing_zeros
            || st->bits_unused != (int)((8 - (ct_size & 7)) & 7))
           && !BIT_STRING__is_named(td)) {
            ASN_DEBUG("BIT STRING %s does not have its fixed size", td->name);
            ASN__ENCODE_FAILED;
        }
    } else {
        uint8_t ub = st->bits_unused & 7;
        ssize_t len_len = oer_serialize_length(1 + st->size, cb, app_key);
        if(len_len < 0) ASN__ENCODE_FAILED;
        if(cb(&ub, 1, app_key) < 0) {
            ASN__ENCODE_FAILED;
        }
        erval.encoded += len_len + 1;
    }

    /* X.696 13.2.2, 13.3.3: the unused bits are written as 0 */
    if(st->bits_unused) {
        if(st->buf[st->size - 1] & ((1 << st->bits_unused) - 1)) {
            fix_last_byte = 1;
        }
    }

    /* an empty value may have no buffer */
    if(st->size && cb(st->buf, st->size - fix_last_byte, app_key) < 0) {
        ASN__ENCODE_FAILED;
    }

    if(fix_last_byte) {
        uint8_t b = st->buf[st->size - 1] & (0xff << st->bits_unused);
        if(cb(&b, 1, app_key) < 0) {
            ASN__ENCODE_FAILED;
        }
    }

    erval.encoded += st->size;

    if(trailing_zeros) {
        static const uint8_t zeros[16];
        while(trailing_zeros > 0) {
            size_t n = trailing_zeros < sizeof(zeros) ? trailing_zeros
                                                      : sizeof(zeros);
            if(cb(zeros, n, app_key) < 0) ASN__ENCODE_FAILED;
            erval.encoded += n;
            trailing_zeros -= n;
        }
    }

    return erval;
}


#endif  /* ASN_DISABLE_OER_SUPPORT */
