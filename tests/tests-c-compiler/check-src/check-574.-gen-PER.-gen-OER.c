#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <G1.h>
#include <G5.h>
#include <G8.h>
#include <asn_application.h>

int
main(void) {
    G1_t g1;
    G8_t g8;
    G5_t g5;
    asn_int_t *elem;
    uint32_t arcs[] = { 1, 2, 3 };
    asn_encode_to_new_buffer_result_t er1, er8, er5;

    memset(&g1, 0, sizeof(g1));
    memset(&g8, 0, sizeof(g8));
    memset(&g5, 0, sizeof(g5));

    assert(OBJECT_IDENTIFIER_set_arcs(&g1, arcs, 3) == 0);
    assert(OBJECT_IDENTIFIER_set_arcs(&g8, arcs, 3) == 0);

    assert(asn_check_constraints(&asn_DEF_G1, &g1, NULL, NULL) == 0);
    assert(asn_check_constraints(&asn_DEF_G8, &g8, NULL, NULL) == 0);

    er1 = asn_encode_to_new_buffer(NULL, ATS_DER, &asn_DEF_G1, &g1);
    er8 = asn_encode_to_new_buffer(NULL, ATS_DER, &asn_DEF_G8, &g8);
    assert(er1.result.encoded > 0 && er1.buffer != NULL);
    assert(er1.result.encoded == er8.result.encoded);
    assert(memcmp(er1.buffer, er8.buffer, er1.result.encoded) == 0);
    FREEMEM(er1.buffer);
    FREEMEM(er8.buffer);

    elem = CALLOC(1, sizeof(*elem));
    assert(elem != NULL);
    *elem = 1;
    assert(ASN_SET_ADD(&g5.list, elem) == 0);
    assert(asn_check_constraints(&asn_DEF_G5, &g5, NULL, NULL) == 0);
    er5 = asn_encode_to_new_buffer(NULL, ATS_UNALIGNED_BASIC_PER, &asn_DEF_G5, &g5);
    assert(er5.result.encoded > 0 && er5.buffer != NULL);
    FREEMEM(er5.buffer);

    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_G1, &g1);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_G8, &g8);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_G5, &g5);
    return 0;
}
