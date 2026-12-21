#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <Three.h>
#include <Neg.h>
#include <Zero.h>
#include <High.h>
#include <Low.h>
#include <Ext.h>
#include <Mem.h>

/* Every value that the random fill makes satisfies the constraint and is
 * encoded and decoded back in OER, UPER and APER. */
static void
fill(const asn_TYPE_descriptor_t *td) {
    int i;
    for(i = 0; i < 1000; i++) {
        void *st = 0;
        uint8_t buf[512];
        int k;
        int r = asn_random_fill(td, &st, 64);
        assert(r == 0 && st);
        assert(asn_check_constraints(td, st, 0, 0) == 0);
        for(k = 0; k < 3; k++) {
            void *out = 0;
            asn_enc_rval_t er = k == 0 ? oer_encode_to_buffer(td, 0, st, buf, sizeof(buf))
                : k == 1 ? uper_encode_to_buffer(td, 0, st, buf, sizeof(buf))
                         : aper_encode_to_buffer(td, 0, st, buf, sizeof(buf));
            asn_dec_rval_t dr;
            size_t n = k == 0 ? (size_t)er.encoded : ((size_t)er.encoded + 7) / 8;
            assert(er.encoded >= 0);
            dr = k == 0 ? oer_decode(0, td, &out, buf, n)
                : k == 1 ? uper_decode_complete(0, td, &out, buf, n)
                         : aper_decode_complete(0, td, &out, buf, n);
            assert(dr.code == RC_OK);
            assert(asn_check_constraints(td, out, 0, 0) == 0);
            ASN_STRUCT_FREE(*td, out);
        }
        ASN_STRUCT_FREE(*td, st);
    }
}

int
main(void) {
    fill(&asn_DEF_Three);
    fill(&asn_DEF_Neg);
    fill(&asn_DEF_Zero);
    fill(&asn_DEF_High);
    fill(&asn_DEF_Low);
    fill(&asn_DEF_Ext);
    fill(&asn_DEF_Mem);
    return 0;
}
