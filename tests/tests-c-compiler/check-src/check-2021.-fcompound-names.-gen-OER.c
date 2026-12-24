/*
 * A fixed SIZE beyond 2^31-1 (2021-oer-huge-fixed-size-OK) is held whole, also
 * where ssize_t has 32 bits, and no short value passes for it: the number of
 * octets (characters times 2 or 4) does not wrap.
 */
#undef  NDEBUG
#include <assert.h>
#include <string.h>

#include "Octets.h"
#include "Bits.h"
#include "Wide.h"
#include "Wider.h"

#include <oer_support.h>

static void
check(const asn_TYPE_descriptor_t *td, const void *empty, int64_t size) {
    static const unsigned char in[] = {0, 0, 0, 0, 0, 0, 0, 0};
    unsigned char out[16];
    asn_enc_rval_t er;
    size_t len;

    assert(td->encoding_constraints.oer_constraints->size == size);
    er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, td, empty, out,
                              sizeof(out));
    assert(er.encoded == -1);
    assert(er.failed_type == td && er.structure_ptr == empty);

    /* no data is ever enough */
    for(len = 0; len <= sizeof(in); len++) {
        void *st = 0;
        asn_dec_rval_t dr =
            asn_decode(0, ATS_CANONICAL_OER, td, &st, in, len);
        assert(dr.code == RC_WMORE);
        ASN_STRUCT_FREE(*td, st);
    }
}

int
main() {
    static uint8_t one[4];
    OCTET_STRING_t s;
    BIT_STRING_t b;

    memset(&s, 0, sizeof(s));
    memset(&b, 0, sizeof(b));
    check(&asn_DEF_Octets, &s, INT64_C(4294967297));
    check(&asn_DEF_Bits, &b, INT64_C(4294967297));
    check(&asn_DEF_Wide, &s, INT64_MAX);
    check(&asn_DEF_Wider, &s, INT64_C(4611686018427387904));

    /* 2^32+1 is not 1 */
    s.buf = one, s.size = 1;
    b.buf = one, b.size = 1, b.bits_unused = 7;
    check(&asn_DEF_Octets, &s, INT64_C(4294967297));
    check(&asn_DEF_Bits, &b, INT64_C(4294967297));
    return 0;
}
