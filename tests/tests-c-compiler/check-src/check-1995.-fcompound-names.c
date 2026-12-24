/*
 * BER contents which X.690 does not allow are refused
 * (1995-ber-refused-forms-OK): a primitive BIT STRING without the initial
 * octet (8.6.2), unused bits in a segment which is not the last (8.6.4), an
 * INTEGER or ENUMERATED without contents (8.3.1), an OBJECT IDENTIFIER or
 * RELATIVE-OID with an unfinished subidentifier and an OBJECT IDENTIFIER
 * without one (8.19.2, 8.20.2). Each input is fed in one piece, in two pieces
 * at every point and octet by octet.
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "Bits.h"
#include "Wrapped.h"
#include "Num.h"
#include "Color.h"
#include "Oid.h"
#include "Rel.h"
#include "Pair.h"

struct input {
    const asn_TYPE_descriptor_t *td;
    const char *bytes;
    size_t size;
};
#define IN(type, bytes) {&asn_DEF_##type, bytes, sizeof(bytes) - 1}

static const struct input refused[] = {
    IN(Bits, "\x03\x00"),
    IN(Wrapped, "\xa7\x02\x03\x00"),
    IN(Wrapped, "\xa7\x80\x03\x00\x00\x00"),
    IN(Bits, "\x23\x02\x03\x00"),
    IN(Bits, "\x23\x80\x03\x00\x00\x00"),
    IN(Bits, "\x23\x04\x23\x02\x03\x00"),
    IN(Wrapped, "\xa7\x04\x23\x02\x03\x00"),
    /* unused bits before the last segment */
    IN(Bits, "\x23\x08\x03\x02\x03\xf8\x03\x02\x00\xff"),
    IN(Bits, "\x23\x07\x03\x02\x04\xf0\x03\x01\x00"),
    IN(Bits, "\x23\x06\x03\x02\x04\xf0\x23\x00"),
    IN(Bits, "\x23\x80\x03\x02\x04\xf0\x03\x02\x00\xff\x00\x00"),
    IN(Bits, "\x23\x0a\x23\x04\x03\x02\x04\xf0\x03\x02\x00\xff"),
    IN(Bits, "\x23\x80\x23\x80\x03\x02\x04\xf0\x00\x00"
             "\x03\x02\x00\xff\x00\x00"),
    IN(Bits, "\x23\x80\x03\x02\x04\xf0\x23\x00\x00\x00"),
    IN(Wrapped, "\xa7\x0a\x23\x08\x03\x02\x04\xf0\x03\x02\x00\xff"),
    IN(Num, "\x02\x00"),
    IN(Color, "\x0a\x00"),
    IN(Oid, "\x06\x00"),
    IN(Oid, "\x06\x01\x80"),
    IN(Oid, "\x06\x02\x82\x9f"),
    IN(Rel, "\x0d\x01\x81"),
    IN(Rel, "\x0d\x02\x01\x80"),
    IN(Pair, "\x30\x06\x80\x01\x01\x81\x02\x82\x9f"),
    IN(Pair, "\x30\x05\x80\x00\x81\x01\x2b"),
};

static const struct input accepted[] = {
    IN(Bits, "\x23\x00"),
    IN(Bits, "\x23\x80\x00\x00"),
    IN(Bits, "\x23\x02\x23\x00"),
    IN(Bits, "\x03\x01\x00"),
    IN(Wrapped, "\xa7\x03\x03\x01\x00"),
    IN(Bits, "\x23\x08\x03\x02\x00\xff\x03\x02\x03\xf8"),
    IN(Bits, "\x23\x80\x03\x02\x00\xff\x23\x80\x03\x02\x04\xf0"
             "\x00\x00\x00\x00"),
    IN(Bits, "\x23\x07\x03\x01\x00\x03\x02\x04\xf0"),
    IN(Num, "\x02\x01\x00"),
    IN(Color, "\x0a\x01\x01"),
    IN(Oid, "\x06\x02\x82\x1f"),
    IN(Rel, "\x0d\x00"),
    IN(Rel, "\x0d\x02\x81\x00"),
    IN(Pair, "\x30\x06\x80\x01\x01\x81\x01\x2b"),
};

/* Decode with a first piece of "first" octets, then "step" octets more */
static enum asn_dec_rval_code_e
decode(const struct input *in, size_t first, size_t step, void **v) {
    size_t done = 0, have = first;

    for(;;) {
        asn_dec_rval_t rv =
            ber_decode(0, in->td, v, in->bytes + done, have - done);
        done += rv.consumed;
        if(rv.code != RC_WMORE || have == in->size) {
            assert(rv.code != RC_OK || done == in->size);
            return rv.code;
        }
        have = in->size - have < step ? in->size : have + step;
    }
}

static void
check(const struct input *in, int good) {
    size_t cut, der_size = 0;
    unsigned char want[64], got[64];

    for(cut = 0; cut <= in->size; cut++) {
        /* cut 0 stands for "octet by octet" */
        void *v = 0;
        enum asn_dec_rval_code_e code =
            decode(in, cut ? cut : 1, cut ? in->size : 1, &v);

        if(code != (good ? RC_OK : RC_FAIL)) {
            fprintf(stderr, "%s, input %02x %02x.., size %zu, cut %zu: %d\n",
                    in->td->name, (unsigned char)in->bytes[0],
                    (unsigned char)in->bytes[1], in->size, cut, code);
            assert(!"Unexpected result");
        }
        if(good) {
            asn_enc_rval_t er =
                der_encode_to_buffer(in->td, v, got, sizeof(got));
            assert(er.encoded > 0);
            if(!der_size) {
                der_size = er.encoded;
                memcpy(want, got, der_size);
            }
            assert((size_t)er.encoded == der_size
                   && !memcmp(want, got, der_size));
        }
        ASN_STRUCT_FREE(*in->td, v);
    }
}

int
main() {
    size_t i;

    for(i = 0; i < sizeof(refused) / sizeof(refused[0]); i++)
        check(&refused[i], 0);
    for(i = 0; i < sizeof(accepted) / sizeof(accepted[0]); i++)
        check(&accepted[i], 1);
    return 0;
}
