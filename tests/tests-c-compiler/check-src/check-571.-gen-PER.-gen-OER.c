#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <D3.h>
#include <D3Ref.h>
#include <asn_application.h>

static void
check_d3_ok(asn_int_t v) {
    D3_t d3 = v;
    D3Ref_t ref = v;
    D3_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er_d3, er_ref;
    asn_dec_rval_t dr;
    enum asn_transfer_syntax syns[] = {
        ATS_UNALIGNED_BASIC_PER,
        ATS_ALIGNED_BASIC_PER,
        ATS_CANONICAL_OER
    };
    size_t i;

    assert(asn_check_constraints(&asn_DEF_D3, &d3, NULL, NULL) == 0);

    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        er_d3 = asn_encode_to_new_buffer(NULL, syns[i], &asn_DEF_D3, &d3);
        er_ref = asn_encode_to_new_buffer(NULL, syns[i], &asn_DEF_D3Ref, &ref);
        assert(er_d3.result.encoded > 0 && er_d3.buffer != NULL);
        assert(er_ref.result.encoded == er_d3.result.encoded);
        assert(memcmp(er_d3.buffer, er_ref.buffer, er_d3.result.encoded) == 0);

        dec = NULL;
        dr = asn_decode(NULL, syns[i], &asn_DEF_D3, (void **)&dec,
                        er_d3.buffer, er_d3.result.encoded);
        assert(dr.code == RC_OK && dec != NULL);
        assert(*dec == v);

        ASN_STRUCT_FREE(asn_DEF_D3, dec);
        FREEMEM(er_d3.buffer);
        FREEMEM(er_ref.buffer);
    }
}

static void
check_d3_bad(asn_int_t v) {
    D3_t d3 = v;
    asn_encode_to_new_buffer_result_t er;
    enum asn_transfer_syntax syns[] = {
        ATS_UNALIGNED_BASIC_PER,
        ATS_ALIGNED_BASIC_PER,
        ATS_CANONICAL_OER
    };
    size_t i;

    assert(asn_check_constraints(&asn_DEF_D3, &d3, NULL, NULL) != 0);
    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        if(syns[i] == ATS_CANONICAL_OER) continue;
        er = asn_encode_to_new_buffer(NULL, syns[i], &asn_DEF_D3, &d3);
        assert(er.result.encoded == -1);
        FREEMEM(er.buffer);
    }
}

int
main(void) {
    check_d3_ok(5);
    check_d3_ok(10);
    check_d3_bad(4);
    check_d3_bad(11);
    return 0;
}
