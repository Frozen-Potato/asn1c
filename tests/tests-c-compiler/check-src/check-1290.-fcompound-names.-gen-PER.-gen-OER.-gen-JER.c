#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <asn_application.h>
#include <asn_time.h>
#include <asn_random_fill.h>
#include <Days.h>
#include <Known.h>
#include <Half.h>
#include <Some.h>
#include <Short.h>
#include <Fortnight.h>
#include <Few.h>
#include <Many.h>
#include <Finite.h>
#include <Related.h>

static void
roundtrip(const asn_TYPE_descriptor_t *td, void *src) {
    static const enum asn_transfer_syntax codecs[] = {
        ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
        ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
    };
    size_t i;
    assert(!asn_check_constraints(td, src, NULL, NULL));
    for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
        asn_encode_to_new_buffer_result_t er =
            asn_encode_to_new_buffer(NULL, codecs[i], td, src);
        void *dst = NULL;
        assert(er.result.encoded > 0);
        assert(asn_decode(NULL, codecs[i], td, &dst, er.buffer,
                          er.result.encoded).code == RC_OK);
        assert(!asn_check_constraints(td, dst, NULL, NULL));
        assert(td->op->compare_struct(td, src, dst) == 0);
        ASN_STRUCT_FREE(*td, dst);
        free(er.buffer);
    }
}

static void
check(const asn_TYPE_descriptor_t *td, const char *text, int valid) {
    OCTET_STRING_t v = {0};
    fprintf(stderr, "%s %s\n", td->name, text);
    assert(!OCTET_STRING_fromString(&v, text));
    if(valid) roundtrip(td, &v);
    else assert(asn_check_constraints(td, &v, NULL, NULL));
    ASN_STRUCT_RESET(*td, &v);
}

int
main(void) {
    const asn_TYPE_descriptor_t *types[] = {
        &asn_DEF_Days, &asn_DEF_Half, &asn_DEF_Some, &asn_DEF_Fortnight,
        &asn_DEF_Few, &asn_DEF_Many, &asn_DEF_Known, &asn_DEF_Related
    };
    size_t i;
    check(&asn_DEF_Days, "P100000000000000000000D", 1);
    check(&asn_DEF_Days, "P0Y3D", 1);
    check(&asn_DEF_Days, "P1Y3D", 0);
    check(&asn_DEF_Days, "P2D", 0);
    check(&asn_DEF_Half, "PT0.50S", 1);
    check(&asn_DEF_Half, "PT0.5S", 0);
    check(&asn_DEF_Half, "PT0.05S", 0);
    check(&asn_DEF_Some, "P1M2DT1H", 1);
    check(&asn_DEF_Some, "P1D", 0);
    check(&asn_DEF_Short, "P4D", 0);
    check(&asn_DEF_Short, "P5D", 1);
    check(&asn_DEF_Short, "P1W", 1);
    check(&asn_DEF_Fortnight, "P3W", 0);
    check(&asn_DEF_Few, "R5/P1D", 1);
    check(&asn_DEF_Few, "R15/P1D", 1);
    check(&asn_DEF_Few, "R100/P1D", 0);
    check(&asn_DEF_Few, "R/P1D", 0);
    check(&asn_DEF_Few, "P1D", 0);
    check(&asn_DEF_Many, "R/P1D", 1);
    check(&asn_DEF_Many, "R12/P1D", 0);
    check(&asn_DEF_Finite, "R/P1D", 0);
    for(i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        int n;
        fprintf(stderr, "fill %s\n", types[i]->name);
        for(n = 0; n < 30; n++) {
            void *src = NULL;
            assert(!asn_random_fill(types[i], &src, 128));
            if(types[i] == &asn_DEF_Known)
                assert(asn_time_equals(ASN_TIME_DURATION, src, "P37D")
                       || asn_time_equals(ASN_TIME_DURATION, src, "P8W"));
            roundtrip(types[i], src);
            ASN_STRUCT_FREE(*types[i], src);
        }
    }
    puts("PASS");
    return 0;
}
