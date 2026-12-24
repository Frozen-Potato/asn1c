/*
 * 2010-components-of-order-tags-OK: the tags which COMPONENTS OF copies from
 * a type defined later are those of the module in which they are written
 * (X.680 31.2.7). The expected DER is worked out from X.690 8.14.
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "Sample.h"
#include "WithChoice.h"
#include "WithDummy.h"
#include "WithEnum.h"
#include "FromImplicit.h"
#include "FromAuto.h"

static void
check(const asn_TYPE_descriptor_t *td, const void *value,
      const unsigned char *want, size_t size) {
    unsigned char buf[64], again[64];
    void *decoded = 0;
    asn_enc_rval_t er;
    asn_dec_rval_t rv;

    er = der_encode_to_buffer(td, value, buf, sizeof(buf));
    assert(er.encoded == (ssize_t)size);
    assert(!memcmp(buf, want, size));

    rv = ber_decode(0, td, &decoded, want, size);
    assert(rv.code == RC_OK && rv.consumed == size);
    er = der_encode_to_buffer(td, decoded, again, sizeof(again));
    assert(er.encoded == (ssize_t)size && !memcmp(again, want, size));
    ASN_STRUCT_FREE(*td, decoded);
}

int
main(void) {
    {
        /* IMPLICIT: x [0] replaces the tag of the INTEGER */
        static const unsigned char want[] = {
            0x30, 0x03, 0x80, 0x01, 0x05
        };
        Sample_t v;
        memset(&v, 0, sizeof(v));
        v.x = 5;
        check(&asn_DEF_Sample, &v, want, sizeof(want));
    }
    {
        /* a CHOICE is tagged explicitly also there (31.2.7 c) */
        static const unsigned char want[] = {
            0x30, 0x08,
            0xa0, 0x03, 0x02, 0x01, 0x07,
            0x81, 0x01, 0x01
        };
        WithChoice_t v;
        memset(&v, 0, sizeof(v));
        v.c.present = Pick_PR_i;
        v.c.choice.i = 7;
        v.n = 1;
        check(&asn_DEF_WithChoice, &v, want, sizeof(want));
    }
    {
        /* so is a dummy reference */
        static const unsigned char want[] = {
            0x30, 0x08,
            0xa0, 0x03, 0x02, 0x01, 0x03,
            0x81, 0x01, 0x04
        };
        WithDummy_t v;
        memset(&v, 0, sizeof(v));
        v.x = 3;
        v.y = 4;
        check(&asn_DEF_WithDummy, &v, want, sizeof(want));
    }
    {
        /* e = a, which is 0 as z has 5 (X.680 20.3) */
        static const unsigned char want[] = {
            0x30, 0x03, 0x80, 0x01, 0x00
        };
        WithEnum_t v;
        memset(&v, 0, sizeof(v));
        v.e = 0;
        check(&asn_DEF_WithEnum, &v, want, sizeof(want));
    }
    {
        /* written IMPLICIT, copied into an EXPLICIT TAGS module */
        static const unsigned char want[] = {
            0x30, 0x07,
            0x81, 0x01, 0xff,
            0xa2, 0x02, 0x05, 0x00
        };
        FromImplicit_t v;
        memset(&v, 0, sizeof(v));
        v.y = 1;
        check(&asn_DEF_FromImplicit, &v, want, sizeof(want));
    }
    {
        /* tagged automatically where it is written (X.680 25.10) */
        static const unsigned char want[] = {
            0x30, 0x08,
            0x80, 0x01, 0x01,
            0xa1, 0x03, 0x80, 0x01, 0x02
        };
        FromAuto_t v;
        memset(&v, 0, sizeof(v));
        v.a = 1;
        v.i.b = 2;
        check(&asn_DEF_FromAuto, &v, want, sizeof(want));
    }
    return 0;
}
