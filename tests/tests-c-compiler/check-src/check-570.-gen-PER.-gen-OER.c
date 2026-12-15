#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <E2.h>
#include <E2Ref.h>
#include <asn_application.h>

static void
check_e2_ok(const char *s) {
    E2_t e2;
    E2Ref_t ref;
    E2_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er_e2, er_ref;
    asn_dec_rval_t dr;
    enum asn_transfer_syntax syns[] = {
        ATS_UNALIGNED_BASIC_PER,
        ATS_ALIGNED_BASIC_PER,
        ATS_CANONICAL_OER
    };
    size_t i;

    memset(&e2, 0, sizeof(e2));
    memset(&ref, 0, sizeof(ref));
    assert(OCTET_STRING_fromString(&e2, s) == 0);
    assert(OCTET_STRING_fromString(&ref, s) == 0);

    assert(asn_check_constraints(&asn_DEF_E2, &e2, NULL, NULL) == 0);

    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        er_e2 = asn_encode_to_new_buffer(NULL, syns[i], &asn_DEF_E2, &e2);
        er_ref = asn_encode_to_new_buffer(NULL, syns[i], &asn_DEF_E2Ref, &ref);
        assert(er_e2.result.encoded > 0 && er_e2.buffer != NULL);
        assert(er_ref.result.encoded == er_e2.result.encoded);
        assert(memcmp(er_e2.buffer, er_ref.buffer, er_e2.result.encoded) == 0);

        dec = NULL;
        dr = asn_decode(NULL, syns[i], &asn_DEF_E2, (void **)&dec,
                        er_e2.buffer, er_e2.result.encoded);
        assert(dr.code == RC_OK && dec != NULL);
        assert(dec->size == strlen(s));
        assert(memcmp(dec->buf, s, dec->size) == 0);

        ASN_STRUCT_FREE(asn_DEF_E2, dec);
        FREEMEM(er_e2.buffer);
        FREEMEM(er_ref.buffer);
    }

    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_E2, &e2);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_E2Ref, &ref);
}

static void
check_e2_bad(const char *s) {
    E2_t e2;
    asn_encode_to_new_buffer_result_t er;
    enum asn_transfer_syntax syns[] = {
        ATS_UNALIGNED_BASIC_PER,
        ATS_ALIGNED_BASIC_PER,
        ATS_CANONICAL_OER
    };
    size_t i;

    memset(&e2, 0, sizeof(e2));
    assert(OCTET_STRING_fromString(&e2, s) == 0);
    assert(asn_check_constraints(&asn_DEF_E2, &e2, NULL, NULL) != 0);

    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        if(syns[i] == ATS_CANONICAL_OER) continue;
        er = asn_encode_to_new_buffer(NULL, syns[i], &asn_DEF_E2, &e2);
        assert(er.result.encoded == -1);
        FREEMEM(er.buffer);
    }

    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_E2, &e2);
}

int
main(void) {
    check_e2_ok("ab");
    check_e2_ok("abcd");
    check_e2_bad("a");
    check_e2_bad("abcde");
    return 0;
}
