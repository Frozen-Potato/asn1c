#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <EnumChoice.h>
#include <EnumSequence.h>
#include <EnumSet.h>
#include <EnumList.h>
#include <WideChoice.h>

static void
check_der(asn_TYPE_descriptor_t *type, const uint8_t *expected, size_t size) {
    void *decoded = NULL;
    uint8_t buffer[32];
    asn_dec_rval_t dr = ber_decode(NULL, type, &decoded, expected, size);
    assert(dr.code == RC_OK && dr.consumed == size);
    asn_enc_rval_t er = der_encode_to_buffer(type, decoded, buffer, sizeof(buffer));
    assert(er.encoded == (ssize_t)size);
    assert(memcmp(buffer, expected, size) == 0);
    ASN_STRUCT_FREE(*type, decoded);
}

int
main(void) {
    EnumChoice_t value = {0};
    uint8_t buffer[16];
    const uint8_t single[] = {0xa9, 0x03, 0x0a, 0x01, 0x01};
    const uint8_t doubled[] = {0xa9, 0x05, 0xa9, 0x03, 0x0a, 0x01, 0x01};
    const uint8_t sequence[] = {0x30, 0x05, 0xa9, 0x03, 0x0a, 0x01, 0x01};
    const uint8_t set[] = {0x31, 0x05, 0xa9, 0x03, 0x0a, 0x01, 0x01};
    const uint8_t wide[] = {0xa9, 0x03, 0x02, 0x01, 0x01};
    void *decoded = NULL;
    value.present = EnumChoice_PR_x;
    value.choice.x = EnumChoice__x_b;
    asn_enc_rval_t er = der_encode_to_buffer(&asn_DEF_EnumChoice, &value,
                                             buffer, sizeof(buffer));
    assert(er.encoded == sizeof(single));
    assert(memcmp(buffer, single, sizeof(single)) == 0);
    check_der(&asn_DEF_EnumChoice, single, sizeof(single));
    check_der(&asn_DEF_EnumSequence, sequence, sizeof(sequence));
    check_der(&asn_DEF_EnumSet, set, sizeof(set));
    check_der(&asn_DEF_EnumList, sequence, sizeof(sequence));
    check_der(&asn_DEF_WideChoice, wide, sizeof(wide));
    assert(ber_decode(NULL, &asn_DEF_EnumChoice, &decoded, doubled,
                      sizeof(doubled)).code == RC_FAIL);
    ASN_STRUCT_FREE(asn_DEF_EnumChoice, decoded);
    return 0;
}
