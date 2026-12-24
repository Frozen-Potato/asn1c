/*
 * CANONICAL-OER of a BIT STRING with named bits has 0 bits up to the size
 * lower bound, also without an upper bound (X.696 13.3.4 NOTE, 31.6). The
 * form without them is still read. The octets are worked out by hand.
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "Semi.h"
#include "Semi20.h"
#include "Ranged.h"
#include "Ext.h"
#include "Seq.h"

static void
expect(const asn_TYPE_descriptor_t *td, const void *v,
       enum asn_transfer_syntax syntax, const void *bytes, size_t len) {
    unsigned char out[64];
    asn_enc_rval_t er =
        asn_encode_to_buffer(0, syntax, td, v, out, sizeof(out));
    if(er.encoded != (ssize_t)len || memcmp(out, bytes, len)) {
        ssize_t i;
        fprintf(stderr, "%s: encoded %zd:", td->name, er.encoded);
        for(i = 0; i < er.encoded; i++) fprintf(stderr, " %02x", out[i]);
        fprintf(stderr, "\n");
        assert(!"Unexpected encoding");
    }
}

/* The decoded value is the same abstract value as "value" */
static void
expect_value(const asn_TYPE_descriptor_t *td, const void *bytes, size_t len,
             const void *value) {
    void *v = 0;
    asn_dec_rval_t rv =
        asn_decode(0, ATS_CANONICAL_OER, td, &v, bytes, len);
    assert(rv.code == RC_OK && rv.consumed == len);
    assert(td->op->compare_struct(td, v, value) == 0);
    ASN_STRUCT_FREE(*td, v);
}

static void
check(const asn_TYPE_descriptor_t *td, const void *value,
      const void *bytes, size_t len) {
    expect(td, value, ATS_CANONICAL_OER, bytes, len);
    expect(td, value, ATS_BASIC_OER, bytes, len);
    expect_value(td, bytes, len, value);
}

int
main() {
    uint8_t a[] = {0x80}, e[] = {0x88}, zero[] = {0x00};
    Semi_t v, empty, five;
    Seq_t seq;

    memset(&v, 0, sizeof(v));
    empty = five = v;
    v.buf = a, v.size = 1, v.bits_unused = 7;
    empty.buf = zero;
    five.buf = e, five.size = 1, five.bits_unused = 3;

    check(&asn_DEF_Semi, &v, "\x02\x05\x80", 3);
    check(&asn_DEF_Semi, &empty, "\x02\x05\x00", 3);
    check(&asn_DEF_Semi, &five, "\x02\x03\x88", 3);
    check(&asn_DEF_Semi20, &v, "\x04\x04\x80\x00\x00", 5);
    check(&asn_DEF_Ranged, &v, "\x02\x05\x80", 3);
    check(&asn_DEF_Ext, &v, "\x02\x05\x80", 3);

    /* what was written before: one bit */
    expect_value(&asn_DEF_Semi, "\x02\x07\x80", 3, &v);
    expect_value(&asn_DEF_Semi, "\x01\x00", 2, &empty);

    memset(&seq, 0, sizeof(seq));
    seq.s = v;
    seq.n = 5;
    expect(&asn_DEF_Seq, &seq, ATS_CANONICAL_OER, "\x02\x05\x80\x01\x05", 5);
    return 0;
}
