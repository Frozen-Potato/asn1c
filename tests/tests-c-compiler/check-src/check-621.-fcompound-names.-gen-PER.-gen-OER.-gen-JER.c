#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <A.h>
#include <B.h>
#include <D.h>
#include <E.h>
#include <CA.h>
#include <CB.h>
#include <asn_application.h>

static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *sptr,
          void **out, size_t out_sz) {
    static const enum asn_transfer_syntax syns[] = {
        ATS_DER,
        ATS_UNALIGNED_CANONICAL_PER,
        ATS_ALIGNED_CANONICAL_PER,
        ATS_CANONICAL_OER,
        ATS_BASIC_XER,
        ATS_JER
    };
    size_t i;

    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        asn_encode_to_new_buffer_result_t er;
        asn_dec_rval_t dr;
        void *dec = NULL;

        er = asn_encode_to_new_buffer(NULL, syns[i], td, sptr);
        assert(er.result.encoded > 0 && er.buffer != NULL);

        dr = asn_decode(NULL, syns[i], td, &dec,
                        er.buffer, (size_t)er.result.encoded);
        assert(dr.code == RC_OK && dec != NULL);
        assert(td->op->compare_struct(td, sptr, dec) == 0);

        ASN_STRUCT_FREE(*td, dec);
        FREEMEM(er.buffer);
    }
    (void)out;
    (void)out_sz;
}

int
main(void) {
    A_t a;
    B_t b;
    D_t d;
    E_t e;
    CA_t ca;
    CB_t cb;

    memset(&a, 0, sizeof(a));
    a.x.x = 42;
    roundtrip(&asn_DEF_A, &a, NULL, 0);

    memset(&b, 0, sizeof(b));
    b.x = 99;
    roundtrip(&asn_DEF_B, &b, NULL, 0);

    memset(&d, 0, sizeof(d));
    d.x.x.x = 1;
    roundtrip(&asn_DEF_D, &d, NULL, 0);

    memset(&e, 0, sizeof(e));
    e.x = 0;
    roundtrip(&asn_DEF_E, &e, NULL, 0);

    memset(&ca, 0, sizeof(ca));
    ca.present = C_P0_PR_v;
    ca.choice.v.present = C_P1_PR_v;
    ca.choice.v.choice.v = 123;
    roundtrip(&asn_DEF_CA, &ca, NULL, 0);

    memset(&cb, 0, sizeof(cb));
    cb.present = C_P1_PR_v;
    cb.choice.v = 7;
    roundtrip(&asn_DEF_CB, &cb, NULL, 0);

    return 0;
}
