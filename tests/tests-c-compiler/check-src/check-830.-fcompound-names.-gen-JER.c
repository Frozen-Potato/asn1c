#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <ActualExplicit.h>
#include <ChoiceActual.h>
#include <ChoiceInstance.h>
#include <ExplicitInstance.h>
#include <FromOtherModule.h>
#include <Nested.h>
#include <RecordInstance.h>
#include <SetInstance.h>
#include <T5.h>
#include <Tagged.h>
#include <W.h>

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

#define CHECK(Type, ...) do {                         \
    static const uint8_t expected[] = { __VA_ARGS__ }; \
    check_der(&asn_DEF_##Type, expected, sizeof(expected)); \
} while(0)

int
main(void) {
    T5_t value = {0};
    uint8_t buffer[32];
    const uint8_t expected[] = {0x30, 0x08, 0x80, 0x01, 0x01,
                               0xa1, 0x03, 0x02, 0x01, 0x02};
    value.a = 1;
    value.b = 2;
    asn_enc_rval_t er = der_encode_to_buffer(&asn_DEF_T5, &value, buffer,
                                             sizeof(buffer));
    assert(er.encoded == sizeof(expected));
    assert(memcmp(buffer, expected, sizeof(expected)) == 0);
    check_der(&asn_DEF_T5, expected, sizeof(expected));

    CHECK(W, 0x30, 0x05, 0xa5, 0x03, 0x02, 0x01, 0x02);
    CHECK(ChoiceInstance, 0xa1, 0x03, 0x01, 0x01, 0xff);
    CHECK(SetInstance, 0x31, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03, 0x02, 0x01, 0x02);
    CHECK(Nested, 0x30, 0x0a, 0xa0, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03, 0x02, 0x01, 0x02);
    CHECK(Tagged, 0x30, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03, 0x43, 0x01, 0x02);
    CHECK(FromOtherModule, 0x30, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03, 0x45, 0x01, 0x02);
    CHECK(ChoiceActual, 0x30, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03, 0x80, 0x01, 0x02);
    CHECK(RecordInstance, 0x31, 0x05, 0xa2, 0x03, 0x01, 0x01, 0xff);
    CHECK(ActualExplicit, 0x30, 0x05, 0x67, 0x03, 0x02, 0x01, 0x02);
    CHECK(ExplicitInstance, 0xa2, 0x03, 0x01, 0x01, 0xff);
    return 0;
}
