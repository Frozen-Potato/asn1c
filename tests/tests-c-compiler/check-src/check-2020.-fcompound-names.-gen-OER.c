/*
 * asn_random_fill() of a REAL held in a double and narrowed to what a float
 * holds (2020-random-narrowed-real-OK) draws values that OER, which sends them
 * as binary32 (X.696 12.2), encodes and reads back.
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>

#include "N.h"
#include "N2.h"
#include "S.h"

#include <asn_random_fill.h>

static void
check(const asn_TYPE_descriptor_t *td) {
    int i;

    for(i = 0; i < 2000; i++) {
        void *st = 0, *back = 0;
        unsigned char out[128];
        asn_enc_rval_t er;
        asn_dec_rval_t dr;

        assert(asn_random_fill(td, &st, 64) == 0);
        er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, td, st, out,
                                  sizeof(out));
        if(er.encoded < 0) {
            fprintf(stderr, "%s: round %d: not encoded\n", td->name, i);
            assert(!"Must be a value of a float");
        }
        dr = asn_decode(0, ATS_CANONICAL_OER, td, &back, out, er.encoded);
        assert(dr.code == RC_OK && dr.consumed == (size_t)er.encoded);
        ASN_STRUCT_FREE(*td, st);
        ASN_STRUCT_FREE(*td, back);
    }
}

int
main() {
    check(&asn_DEF_N);
    check(&asn_DEF_N2);
    check(&asn_DEF_S);
    return 0;
}
