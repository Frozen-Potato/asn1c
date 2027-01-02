#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Wide.h>
#include <Open.h>
#include <Below.h>
#include <ByReference.h>
#include <Huge.h>
#include <Holder.h>

static const enum asn_transfer_syntax rules[] = {
    ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
    ATS_CANONICAL_OER, ATS_CANONICAL_XER
};
#define NRULES (sizeof(rules) / sizeof(rules[0]))

static void
same(const asn_TYPE_descriptor_t *td, const void *sv) {
    size_t i;
    assert(asn_check_constraints(td, sv, 0, 0) == 0);
    for(i = 0; i < NRULES; i++) {
        uint8_t buf[256];
        void *st = 0;
        asn_enc_rval_t er =
            asn_encode_to_buffer(0, rules[i], td, sv, buf, sizeof(buf));
        assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
        assert(asn_decode(0, rules[i], td, &st, buf, er.encoded).code
               == RC_OK);
        assert(td->op->compare_struct(td, sv, st) == 0);
        ASN_STRUCT_FREE(*td, st);
    }
}

int
main(void) {
    static const asn_int_t values[] = {-2, -1, 0, 255, 4294967295, 4294967296};
    size_t i;

    for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        Wide_t w = values[i];
        Open_t o = values[i];
        Below_t b = values[i];
        ByReference_t r = values[i];
        Holder_t h;

        assert(w == values[i] && (values[i] >= 0 || w < 0));
        assert(values[i] >= 0 || (o < 0 && b < 0 && r < 0));
        same(&asn_DEF_Wide, &w);
        same(&asn_DEF_Open, &o);
        same(&asn_DEF_Below, &b);
        same(&asn_DEF_ByReference, &r);

        memset(&h, 0, sizeof(h));
        h.a = values[i];
        h.b = &b;
        h.c = 1;
        h.d = &o;
        same(&asn_DEF_Holder, &h);
        /* The root of Wide (0..4294967295) alone */
        h.c = values[i];
        assert(asn_check_constraints(&asn_DEF_Holder, &h, 0, 0)
               == (values[i] >= 0 && values[i] <= 4294967295 ? 0 : -1));
    }

    {
        Huge_t u = UINT64_MAX;
        assert(u > 0);
        same(&asn_DEF_Huge, &u);
    }

    printf("OK\n");
    return 0;
}
