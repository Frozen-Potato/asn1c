#define _POSIX_C_SOURCE 200809L
#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <CanonicalGen.h>
#include <CanonicalUtc.h>
#include <ConstrainedGen.h>

static void
check_time(const asn_TYPE_descriptor_t *td, char *input, const char *expected) {
    static const enum asn_transfer_syntax codecs[] = {
        ATS_ALIGNED_BASIC_PER, ATS_UNALIGNED_BASIC_PER, ATS_CANONICAL_OER
    };
    OCTET_STRING_t value = {0};
    size_t i;

    assert(OCTET_STRING_fromBuf(&value, input, -1) == 0);
    for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
        asn_encode_to_new_buffer_result_t wire =
            asn_encode_to_new_buffer(0, codecs[i], td, &value);
        OCTET_STRING_t *decoded;
        void *back = 0;
        size_t size;

        if(!expected) {
            assert(wire.result.encoded == -1);
            free(wire.buffer);
            continue;
        }

        assert(wire.result.encoded > 0);
        size = strlen(expected);
        if(codecs[i] == ATS_UNALIGNED_BASIC_PER) {
            assert((size_t)wire.result.encoded == 1 + (7 * size + 7) / 8);
        } else {
            const uint8_t *bytes = wire.buffer;
            assert((size_t)wire.result.encoded == 1 + size);
            assert(bytes[0] == size);
            assert(memcmp(bytes + 1, expected, size) == 0);
        }
        assert(asn_decode(0, codecs[i], td, &back, wire.buffer,
                          (size_t)wire.result.encoded).code == RC_OK);
        decoded = back;
        assert(decoded && decoded->size == size);
        assert(memcmp(decoded->buf, expected, size) == 0);
        ASN_STRUCT_FREE(*td, decoded);
        free(wire.buffer);
    }
    assert(value.size == strlen(input));
    assert(memcmp(value.buf, input, value.size) == 0);
    ASN_STRUCT_FREE_CONTENTS_ONLY(*td, &value);
}

/* A random time is a valid one, and the canonical encoders take it. */
static void
check_random(const asn_TYPE_descriptor_t *td) {
    static const enum asn_transfer_syntax codecs[] = {
        ATS_DER, ATS_ALIGNED_BASIC_PER, ATS_UNALIGNED_BASIC_PER,
        ATS_CANONICAL_OER
    };
    size_t i;
    int n;

    for(n = 0; n < 200; n++) {
        void *value = 0;
        assert(asn_random_fill(td, &value, 64) == 0);
        assert(asn_check_constraints(td, value, 0, 0) == 0);
        for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
            asn_encode_to_new_buffer_result_t wire =
                asn_encode_to_new_buffer(0, codecs[i], td, value);
            assert(wire.result.encoded > 0);
            free(wire.buffer);
        }
        ASN_STRUCT_FREE(*td, value);
    }
}

static void
set_zone(const char *zone) {
#ifdef _WIN32
    assert(_putenv_s("TZ", zone) == 0);
    _tzset();
#else
    assert(setenv("TZ", zone, 1) == 0);
    tzset();
#endif
}

int
main(void) {
    check_time(&asn_DEF_ConstrainedGen, "20240315123456-0800", "20240315203456Z");
    check_time(&asn_DEF_CanonicalGen, "20240315003000+0100", "20240314233000Z");
    check_time(&asn_DEF_CanonicalGen, "202402291234Z", "20240229123400Z");
    check_time(&asn_DEF_CanonicalGen, "2024031512-08", "20240315200000Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456,1200Z", "20240315123456.12Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456.0Z", "20240315123456Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456,0-0800", "20240315203456Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456,1-0800",
               "20240315203456.1Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456,123456789-0800",
               "20240315203456.123456789Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456,0000000001-0800",
               "20240315203456.0000000001Z");
    check_time(&asn_DEF_CanonicalGen,
               "20240315123456,123456789012345678901234567891-0800",
               "20240315203456.123456789012345678901234567891Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456.1234567891234Z",
               "20240315123456.1234567891234Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456.0000000001Z",
               "20240315123456.0000000001Z");
    check_time(&asn_DEF_CanonicalGen, "20240315123456.12345678912340-0800",
               "20240315203456.1234567891234Z");
    check_time(&asn_DEF_CanonicalGen, "20161231235960Z", "20161231235960Z");
    check_time(&asn_DEF_CanonicalGen, "20161231155960-0800", "20170101000000Z");
    check_time(&asn_DEF_CanonicalGen, "202403151234,5Z", "20240315123430Z");
    check_time(&asn_DEF_CanonicalGen, "2024031512.5Z", "20240315123000Z");
    check_time(&asn_DEF_CanonicalGen, "20240230123456Z", 0);
    check_time(&asn_DEF_CanonicalGen, "20240315123456ZZ", 0);
    check_time(&asn_DEF_CanonicalGen, "20240315240000Z", 0);

    check_time(&asn_DEF_CanonicalUtc, "240315123456-0800", "240315203456Z");
    check_time(&asn_DEF_CanonicalUtc, "2403010030+0100", "240229233000Z");
    check_time(&asn_DEF_CanonicalUtc, "2403151234Z", "240315123400Z");
    check_time(&asn_DEF_CanonicalUtc, "691231235959Z", "691231235959Z");
    check_time(&asn_DEF_CanonicalUtc, "500101003000+0100", 0);
    check_time(&asn_DEF_CanonicalUtc, "491231233000-0100", 0);
    check_time(&asn_DEF_CanonicalUtc, "240315123456.0Z", 0);
    check_time(&asn_DEF_CanonicalUtc, "240315123456", 0);
    check_time(&asn_DEF_CanonicalUtc, "2403151234+01", 0);

    check_random(&asn_DEF_CanonicalGen);
    check_random(&asn_DEF_CanonicalUtc);

    set_zone("UTC");
    check_time(&asn_DEF_CanonicalGen, "20240115123456", "20240115123456Z");
    set_zone("EST5EDT");
    check_time(&asn_DEF_CanonicalGen, "20240115123456", "20240115173456Z");
    return 0;
}
